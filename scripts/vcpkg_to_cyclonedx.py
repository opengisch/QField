#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
import sys
import uuid
from pathlib import Path
from urllib.parse import parse_qs, quote, unquote, urlsplit


def source_component(resource):
    location = resource.get("downloadLocation", "")
    if not location.startswith("git+"):
        return None
    url = urlsplit(location[4:])
    if (
        url.scheme not in ("http", "https")
        or url.hostname not in ("github.com", "gitlab.com", "bitbucket.org")
        or url.username
        or url.password
        or url.port
        or url.query
        or url.fragment
    ):
        return None
    path, separator, revision = url.path.rpartition("@")
    parts = path.strip("/").split("/")
    if not separator or not revision or len(parts) < 2 or any(not part for part in parts):
        return None
    parts[-1] = parts[-1].removesuffix(".git")
    if not parts[-1]:
        return None
    encoded_path = "/".join(quote(unquote(part), safe="") for part in parts)
    version = unquote(revision)
    purl = f"pkg:{url.hostname}/{encoded_path}@{quote(version, safe='')}"
    return {
        "type": "library",
        "bom-ref": "urn:sha256:" + hashlib.sha256(purl.encode("utf-8")).hexdigest(),
        "name": unquote(parts[-1]),
        "version": version,
        "purl": purl,
    }


def convert(path):
    with path.open(encoding="utf-8") as file:
        spdx = json.load(file)
    if spdx.get("spdxVersion") != "SPDX-2.3":
        raise ValueError(f"{path}: expected SPDX 2.3")
    ports = [p for p in spdx["packages"] if p.get("SPDXID") == "SPDXRef-port"]
    if len(ports) != 1:
        raise ValueError(f"{path}: expected exactly one vcpkg port")
    port = ports[0]
    purls = [
        ref["referenceLocator"]
        for ref in port.get("externalRefs", [])
        if ref.get("referenceType") == "purl"
        and ref.get("referenceLocator", "").startswith("pkg:vcpkg/")
    ]
    if len(purls) != 1:
        raise ValueError(f"{path}: expected exactly one vcpkg PURL")
    purl = purls[0]
    ref = "urn:sha256:" + hashlib.sha256(purl.encode("utf-8")).hexdigest()

    resources = [
        p for p in spdx["packages"]
        if p.get("SPDXID", "").startswith("SPDXRef-resource-")
    ]
    if not resources:
        print(f"warning: {path}: no source resources recorded", file=sys.stderr)
    port_files = {
        rel["relatedSpdxElement"]
        for rel in spdx.get("relationships", [])
        if rel.get("spdxElementId") == "SPDXRef-port"
        and rel.get("relationshipType") == "CONTAINS"
    }
    files = [f for f in spdx.get("files", []) if f.get("SPDXID") in port_files]
    properties = [
        {"name": "vcpkg:spdx:document-namespace", "value": spdx["documentNamespace"]},
        {"name": "vcpkg:spdx:document-name", "value": spdx["name"]},
        {"name": "vcpkg:spdx:source-resources", "value": json.dumps(resources, separators=(",", ":"), ensure_ascii=False)},
        {"name": "vcpkg:spdx:port-files", "value": json.dumps(files, separators=(",", ":"), ensure_ascii=False)},
    ]
    component = {
        "type": "library",
        "bom-ref": ref,
        "name": port["name"],
        "version": port["versionInfo"],
        "purl": purl,
        "properties": properties,
    }
    if port.get("description"):
        component["description"] = port["description"]
    if port.get("homepage"):
        component["externalReferences"] = [{"type": "website", "url": port["homepage"]}]
    license_value = port.get("licenseConcluded", "NOASSERTION")
    if license_value not in ("NOASSERTION", "NONE", ""):
        if re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.-]*", license_value) and not license_value.startswith("LicenseRef-"):
            component["licenses"] = [{"license": {"id": license_value}}]
        else:
            component["licenses"] = [{"expression": license_value}]
        properties.append({"name": "vcpkg:spdx:license-concluded", "value": license_value})
    else:
        print(f"warning: {path}: no concluded license", file=sys.stderr)
    sources = {}
    unsupported = 0
    for resource in resources:
        source = source_component(resource)
        if source:
            sources[source["purl"]] = source
        else:
            unsupported += 1
    if unsupported:
        print(f"warning: {path}: {unsupported} source resources lack a supported versioned Git URL", file=sys.stderr)
    return component, list(sources.values())


def build_bom(ports, graph, name):
    """Project resolved port edges onto source identities; keep unmapped ports visible."""
    packages = graph["packages"]
    by_spec = {}
    for port, port_sources in ports:
        purl = port["purl"]
        query = parse_qs(urlsplit(purl).query)
        if len(query.get("triplet", [])) != 1:
            raise ValueError(f"{purl}: expected one triplet qualifier")
        spec = f'{port["name"]}:{query["triplet"][0]}'
        if spec in by_spec:
            raise ValueError(f"{spec}: duplicate SPDX port")
        if spec not in packages:
            raise ValueError(f"{spec}: SPDX port missing from resolved graph")
        package = packages[spec]
        version = package["version"]
        if package["port-version"]:
            version += f'#{package["port-version"]}'
        if port["version"] != version:
            raise ValueError(f'{spec}: SPDX version {port["version"]} does not match graph version {version}')
        by_spec[spec] = (port, port_sources)

    missing = packages.keys() - by_spec.keys()
    if missing:
        raise ValueError(f"resolved packages missing SPDX files: {', '.join(sorted(missing))}")

    components = {}
    identities = {}
    owners = {}
    for spec, (port, sources) in by_spec.items():
        if len(sources) > 1:
            print(f"warning: {spec}: multiple source components; projected edges may be approximate", file=sys.stderr)
        if not sources:
            print(f"warning: {spec}: using vcpkg component; source vulnerability matching may be incomplete", file=sys.stderr)
        identities[spec] = []
        for component in sources or [port]:
            ref = component["bom-ref"]
            identities[spec].append(ref)
            if ref not in components:
                components[ref] = component
                owners[ref] = []
            owners[ref].append(spec)
            if sources:
                components[ref].setdefault("properties", []).append({
                    "name": "vcpkg:port",
                    "value": json.dumps({"component": port, "graph": packages[spec]},
                                        separators=(",", ":"), ensure_ascii=False),
                })
            else:
                component["properties"].append({
                    "name": "vcpkg:dependency-graph",
                    "value": json.dumps(packages[spec], separators=(",", ":"), ensure_ascii=False),
                })
    for ref, specs in owners.items():
        if len(specs) > 1:
            print(f"warning: {', '.join(sorted(specs))}: share a source; projected edges are merged", file=sys.stderr)
        if components[ref]["purl"].startswith("pkg:vcpkg/"):
            continue
        # A port license is a package-level conclusion, not necessarily a
        # license for each bundled source or a source shared by different ports.
        port_licenses = [
            json.dumps(by_spec[spec][0].get("licenses"), sort_keys=True)
            for spec in specs
        ]

        def has_single_source(spec):
            port, sources = by_spec[spec]
            resources = next((json.loads(prop["value"]) for prop in port["properties"]
                              if prop["name"] == "vcpkg:spdx:source-resources"), sources)
            return len(sources) == 1 and len(resources) == 1

        if all(has_single_source(spec) and by_spec[spec][0].get("licenses")
               for spec in specs) and len(set(port_licenses)) == 1:
            components[ref]["licenses"] = by_spec[specs[0]][0]["licenses"]
        elif any(by_spec[spec][0].get("licenses") for spec in specs):
            print(f"warning: {', '.join(sorted(specs))}: cannot unambiguously assign port license to source",
                  file=sys.stderr)

    edges = {ref: set() for ref in components}
    for spec, package in packages.items():
        for dependency in package["dependencies"]:
            target = f'{dependency["name"]}:{dependency["triplet"]}'
            if target not in identities:
                raise ValueError(f"{spec}: dependency {target} missing from resolved graph")
            for ref in identities[spec]:
                edges[ref].update(target_ref for target_ref in identities[target] if target_ref != ref)
    roots = set()
    for spec in graph["roots"]:
        if spec not in identities:
            raise ValueError(f"{spec}: root missing from resolved graph")
        roots.update(identities[spec])

    reachable = set()
    pending = list(graph["roots"])
    while pending:
        spec = pending.pop()
        if spec in reachable:
            continue
        reachable.add(spec)
        pending.extend(f'{dep["name"]}:{dep["triplet"]}' for dep in packages[spec]["dependencies"])
    unreachable = packages.keys() - reachable
    if unreachable:
        raise ValueError(f"resolved packages unreachable from roots: {', '.join(sorted(unreachable))}")

    root = "urn:uuid:" + str(uuid.uuid4())
    root_component = {"type": "application", "name": name, "bom-ref": root}
    if name.startswith("pkg:"):
        root_component["purl"] = name
    return {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "serialNumber": "urn:uuid:" + str(uuid.uuid4()),
        "version": 1,
        "metadata": {"component": root_component},
        "components": list(components.values()),
        "dependencies": [{"ref": root, "dependsOn": sorted(roots)}] + [
            {"ref": ref, "dependsOn": sorted(children)} for ref, children in sorted(edges.items())
        ],
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--name", required=True)
    parser.add_argument("--graph", required=True, type=Path)
    args = parser.parse_args()
    files = sorted(args.input_dir.rglob("vcpkg.spdx.json"))
    if not files:
        raise ValueError(f"{args.input_dir}: no vcpkg.spdx.json files found")
    ports = [convert(path) for path in files]
    with args.graph.open(encoding="utf-8") as file:
        graph = json.load(file)
    bom = build_bom(ports, graph, args.name)
    with args.output.open("w", encoding="utf-8") as file:
        json.dump(bom, file, ensure_ascii=False, indent=2)
        file.write("\n")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"vcpkg SBOM conversion failed: {error}", file=sys.stderr)
        sys.exit(1)
