import contextlib
import importlib.util
import io
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]


def load_script(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "scripts" / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


converter = load_script("vcpkg_to_cyclonedx")
capture = load_script("vcpkg_dependency_graph")
TRIPLET = "x64-windows-static"


def package(name, dependencies=(), host_only=False):
    return {
        "name": name, "triplet": TRIPLET, "version": "1.0", "port-version": 0,
        "features": [], "host-only": host_only,
        "dependencies": [{"name": dep, "triplet": TRIPLET, "host": host} for dep, host in dependencies],
    }


def port(name, sources):
    component = {
        "name": name, "version": "1.0", "type": "library", "bom-ref": f"port:{name}",
        "purl": f"pkg:vcpkg/{name}@1.0?triplet={TRIPLET}", "properties": [],
    }
    return component, [
        {"name": source, "version": "v1", "type": "library",
         "bom-ref": f"source:{source}", "purl": f"pkg:github/example/{source}@v1"}
        for source in sources
    ]


def graph(packages, roots):
    return {"roots": [f"{name}:{TRIPLET}" for name in roots],
            "packages": {f"{entry['name']}:{TRIPLET}": entry for entry in packages}}


class ConvertTests(unittest.TestCase):
    def test_spdx_license_encoding(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "vcpkg.spdx.json"
            spdx = {
                "spdxVersion": "SPDX-2.3", "documentNamespace": "https://example.com/doc",
                "name": "a", "packages": [{
                    "SPDXID": "SPDXRef-port", "name": "a", "versionInfo": "1.0",
                    "externalRefs": [{"referenceType": "purl", "referenceLocator": "pkg:vcpkg/a@1.0"}],
                }],
            }
            for value, expected in (
                ("MIT", [{"license": {"id": "MIT"}}]),
                ("MIT OR Apache-2.0", [{"expression": "MIT OR Apache-2.0"}]),
                ("LicenseRef-vcpkg-null", [{"expression": "LicenseRef-vcpkg-null"}]),
                ("NOASSERTION", None),
            ):
                spdx["packages"][0]["licenseConcluded"] = value
                path.write_text(json.dumps(spdx), encoding="utf-8")
                with contextlib.redirect_stderr(io.StringIO()):
                    component, _ = converter.convert(path)
                self.assertEqual(component.get("licenses"), expected)

    def test_source_licenses_only_when_mapping_is_unambiguous(self):
        ports = [
            port("a", ["one"]), port("b", ["shared"]), port("c", ["shared"]),
            port("d", ["conflict"]), port("e", ["conflict"]),
            port("f", ["one-of-many", "other"]),
            port("g", ["unknown"]), port("h", ["unknown"]),
            port("i", ["partial"]),
        ]
        for component, _ in ports:
            component["licenses"] = [{"license": {"id": "MIT"}}]
        ports[4][0]["licenses"] = [{"license": {"id": "Apache-2.0"}}]
        del ports[7][0]["licenses"]
        ports[8][0]["properties"].append({
            "name": "vcpkg:spdx:source-resources", "value": json.dumps([{}, {}]),
        })
        with contextlib.redirect_stderr(io.StringIO()):
            bom = converter.build_bom(
                ports, graph([package(item[0]["name"]) for item in ports],
                             [item[0]["name"] for item in ports]), "qfield")
        components = {component["name"]: component for component in bom["components"]}
        self.assertEqual(components["one"]["licenses"], [{"license": {"id": "MIT"}}])
        self.assertEqual(components["shared"]["licenses"], [{"license": {"id": "MIT"}}])
        for name in ("conflict", "one-of-many", "other", "unknown", "partial"):
            self.assertNotIn("licenses", components[name])

    def test_graph_preserves_direct_and_transitive_edges_without_source_depth(self):
        packages = [package("a", [("b", False)]), package("b"), package("tool", host_only=True)]
        ports = [port("a", ["a"]), port("b", ["b"]), port("tool", [])]
        with contextlib.redirect_stderr(io.StringIO()):
            bom = converter.build_bom(ports, graph(packages, ["a", "b", "tool"]), "pkg:generic/qfield")
        edges = {entry["ref"]: set(entry["dependsOn"]) for entry in bom["dependencies"]}
        self.assertEqual(edges[bom["metadata"]["component"]["bom-ref"]],
                         {"source:a", "source:b", "port:tool"})
        self.assertEqual(edges["source:a"], {"source:b"})
        self.assertEqual(edges["source:b"], set())
        self.assertIn("vcpkg:port", [p["name"] for p in bom["components"][0]["properties"]])

    def test_shared_and_multiple_sources_are_preserved(self):
        packages = [package("a", [("b", False)]), package("b"), package("c")]
        ports = [port("a", ["shared", "extra"]), port("b", ["shared"]), port("c", ["shared"])]
        warnings = io.StringIO()
        with contextlib.redirect_stderr(warnings):
            bom = converter.build_bom(ports, graph(packages, ["a", "c"]), "qfield")
        self.assertEqual({c["bom-ref"] for c in bom["components"]}, {"source:shared", "source:extra"})
        edges = {entry["ref"]: set(entry["dependsOn"]) for entry in bom["dependencies"]}
        self.assertEqual(edges["source:extra"], {"source:shared"})
        self.assertEqual(edges["source:shared"], set())
        self.assertIn("multiple source", warnings.getvalue())
        self.assertIn("share a source", warnings.getvalue())

    def test_missing_and_mismatched_packages_fail(self):
        with self.assertRaisesRegex(ValueError, "missing SPDX"):
            converter.build_bom([], graph([package("a")], ["a"]), "qfield")
        bad = package("a")
        bad["version"] = "2"
        with self.assertRaisesRegex(ValueError, "does not match"):
            converter.build_bom([port("a", [])], graph([bad], ["a"]), "qfield")
        with self.assertRaisesRegex(ValueError, "dependency .* missing"):
            converter.build_bom([port("a", [])], graph([package("a", [("b", False)])], ["a"]), "qfield")
        with self.assertRaisesRegex(ValueError, "unreachable from roots"):
            converter.build_bom([port("a", ["a"]), port("b", ["b"])],
                                graph([package("a"), package("b")], ["a"]), "qfield")

    def test_source_url_filter(self):
        source = converter.source_component({"downloadLocation": "git+https://github.com/acme/foo.git@v1"})
        self.assertEqual(source["purl"], "pkg:github.com/acme/foo@v1")
        self.assertIsNone(converter.source_component({"downloadLocation": "https://example.com/foo.tar.gz"}))
        self.assertIsNone(converter.source_component({"downloadLocation": "git+https://github.com/acme/foo"}))


class CaptureTests(unittest.TestCase):
    def test_probes_use_manifest_declarations_and_resolved_roots(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            manifest = {
                "name": "qfield", "version-string": "dev",
                "vcpkg-configuration": {"overlay-ports": ["vcpkg/ports"]},
                "dependencies": ["a", {"name": "b", "host": True, "platform": "windows"}],
            }
            (root / "vcpkg.json").write_text(json.dumps(manifest), encoding="utf-8")
            original = graph([package("a", [("b", False)]), package("b")], [])["packages"]

            def fake_run(command):
                manifest_dir = Path(next(arg.split("=", 1)[1] for arg in command if arg.startswith("--x-manifest-root=")))
                if manifest_dir == root:
                    return original
                rewritten = json.loads((manifest_dir / "vcpkg.json").read_text())
                overlays = rewritten["vcpkg-configuration"]["overlay-ports"]
                self.assertEqual(overlays[1], str(root / "vcpkg/ports"))
                probe = json.loads((Path(overlays[0]) / "qfield-sbom-probe-1" / "vcpkg.json").read_text())
                self.assertEqual(probe["dependencies"], [manifest["dependencies"][1]])
                return {
                    **original,
                    f"qfield-sbom-probe-0:{TRIPLET}": package("qfield-sbom-probe-0", [("a", False)]),
                    f"qfield-sbom-probe-1:{TRIPLET}": package("qfield-sbom-probe-1", [("b", True)]),
                }

            with patch.object(capture, "run_graph", side_effect=fake_run):
                result = capture.capture(root / "vcpkg", root, TRIPLET, TRIPLET)
            self.assertEqual(result["roots"], [f"a:{TRIPLET}", f"b:{TRIPLET}"])

    @unittest.skipUnless(os.environ.get("VCPKG_TEST_EXECUTABLE"), "vcpkg integration test not configured")
    def test_real_vcpkg_manifest_resolution(self):
        executable = Path(os.environ["VCPKG_TEST_EXECUTABLE"])
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            ports = root / "ports"
            for name, dependencies in (
                ("port-alpha", ["port-beta"]),
                ("port-beta", []),
                ("port-tool", []),
            ):
                port_dir = ports / name
                port_dir.mkdir(parents=True)
                (port_dir / "vcpkg.json").write_text(json.dumps({
                    "name": name, "version-string": "1.0", "dependencies": dependencies,
                }), encoding="utf-8")
                (port_dir / "portfile.cmake").write_text("", encoding="utf-8")
            (root / "vcpkg.json").write_text(json.dumps({
                "name": "sample", "version-string": "1.0",
                "vcpkg-configuration": {"overlay-ports": ["ports"]},
                "dependencies": [
                    "port-alpha", "port-beta",
                    {"name": "port-tool", "host": True, "platform": "linux"},
                    {"name": "port-tool", "platform": "windows"},
                ],
            }), encoding="utf-8")
            result = capture.capture(executable, root, "x64-linux", "x64-linux")
            self.assertEqual(result["roots"], [
                "port-alpha:x64-linux", "port-beta:x64-linux", "port-tool:x64-linux",
            ])
            self.assertTrue(result["packages"]["port-tool:x64-linux"]["host-only"])


if __name__ == "__main__":
    unittest.main()
