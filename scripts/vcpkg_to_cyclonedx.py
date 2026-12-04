#!/usr/bin/env python3
import argparse
import hashlib
import json
import sys
import uuid
from pathlib import Path
from urllib.parse import quote, unquote, urlsplit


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
        component["licenses"] = [{"expression": license_value}]
        properties.append({"name": "vcpkg:spdx:license-concluded", "value": license_value})
    else:
        print(f"warning: {path}: no concluded license", file=sys.stderr)
    sources = {}
    for resource in resources:
        source = source_component(resource)
        if source:
            sources[source["purl"]] = source
    if resources and not sources:
        print(f"warning: {path}: no supported versioned Git source found", file=sys.stderr)
    return component, list(sources.values())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--name", required=True)
    args = parser.parse_args()
    files = sorted(args.input_dir.rglob("vcpkg.spdx.json"))
    if not files:
        raise ValueError(f"{args.input_dir}: no vcpkg.spdx.json files found")
    ports = [convert(path) for path in files]
    refs = [port["bom-ref"] for port, _ in ports]
    if len(set(refs)) != len(refs):
        raise ValueError("Duplicate vcpkg PURLs in input files")
    sources = {}
    dependencies = []
    for port, port_sources in ports:
        dependencies.append({
            "ref": port["bom-ref"],
            "dependsOn": [source["bom-ref"] for source in port_sources],
        })
        for source in port_sources:
            sources[source["purl"]] = source
    root = "urn:uuid:" + str(uuid.uuid4())
    bom = {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "serialNumber": "urn:uuid:" + str(uuid.uuid4()),
        "version": 1,
        "metadata": {"component": {"type": "application", "name": args.name, "bom-ref": root}},
        "components": [port for port, _ in ports] + list(sources.values()),
        "dependencies": [{"ref": root, "dependsOn": refs}] + dependencies,
    }
    with args.output.open("w", encoding="utf-8") as file:
        json.dump(bom, file, ensure_ascii=False, indent=2)
        file.write("\n")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"vcpkg SBOM conversion failed: {error}", file=sys.stderr)
        sys.exit(1)
