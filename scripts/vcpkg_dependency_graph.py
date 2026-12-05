#!/usr/bin/env python3
import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path


def graph_command(executable, manifest_dir, triplet, host_triplet):
    return [
        str(executable), "depend-info", "--format=json",
        f"--x-manifest-root={manifest_dir}", f"--triplet={triplet}",
        f"--host-triplet={host_triplet}",
    ]


def run_graph(command):
    result = subprocess.run(command, check=True, stdout=subprocess.PIPE, text=True, encoding="utf-8")
    return json.loads(result.stdout)


def capture(executable, manifest_dir, triplet, host_triplet):
    """Resolve the manifest and use probe ports to identify its direct dependencies."""
    manifest_dir = manifest_dir.resolve()
    manifest = json.loads((manifest_dir / "vcpkg.json").read_text(encoding="utf-8"))
    if "features" in manifest or "default-features" in manifest:
        raise ValueError("manifest features are not supported by the graph capture")
    if (manifest_dir / "vcpkg-configuration.json").exists():
        raise ValueError("external vcpkg-configuration.json is not supported by the graph capture")

    original = run_graph(graph_command(executable, manifest_dir, triplet, host_triplet))
    with tempfile.TemporaryDirectory(prefix="qfield-vcpkg-graph-") as temp:
        temp = Path(temp)
        overlays = temp / "ports"
        overlays.mkdir()
        config = manifest.setdefault("vcpkg-configuration", {})
        for key in ("overlay-ports", "overlay-triplets"):
            config[key] = [str((manifest_dir / path).resolve()) for path in config.get(key, [])]
        config["overlay-ports"].insert(0, str(overlays))

        probes = []
        for index, dependency in enumerate(manifest["dependencies"]):
            name = f"qfield-sbom-probe-{index}"
            directory = overlays / name
            directory.mkdir()
            (directory / "vcpkg.json").write_text(json.dumps({
                "name": name, "version-string": "0", "dependencies": [dependency],
            }), encoding="utf-8")
            (directory / "portfile.cmake").write_text("", encoding="utf-8")
            probes.append(name)
        manifest["dependencies"] = probes
        (temp / "vcpkg.json").write_text(json.dumps(manifest), encoding="utf-8")

        probed = run_graph(graph_command(executable, temp, triplet, host_triplet))
        roots = set()
        for probe in probes:
            spec = f"{probe}:{triplet}"
            entry = probed.pop(spec)
            for dependency in entry["dependencies"]:
                roots.add(f'{dependency["name"]}:{dependency["triplet"]}')

        # Wrapping manifest dependencies can change default-feature resolution.
        # Only the probe edges are used; all package data comes from the original plan.
        missing = roots - original.keys()
        if missing:
            raise ValueError(f"probe roots missing from the build manifest graph: {sorted(missing)}")
        return {"triplet": triplet, "host-triplet": host_triplet,
                "roots": sorted(roots), "packages": original}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--vcpkg", required=True, type=Path)
    parser.add_argument("--manifest-dir", required=True, type=Path)
    parser.add_argument("--triplet", required=True)
    parser.add_argument("--host-triplet", required=True)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    graph = capture(args.vcpkg.resolve(), args.manifest_dir, args.triplet, args.host_triplet)
    args.output.write_text(json.dumps(graph, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError, subprocess.CalledProcessError) as error:
        print(f"vcpkg dependency graph capture failed: {error}", file=sys.stderr)
        sys.exit(1)
