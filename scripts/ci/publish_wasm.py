#!/usr/bin/env python3
"""Publish trusted workflow artifacts without executing their contents."""

import json
import os
import re
import subprocess
import tempfile
import urllib.parse
import zipfile
from pathlib import Path

REPOSITORY = "opengisch/QField"
BUCKET = "s3://qfieldapks/wasm"
SITE = "https://wasm.qfield.org"
FILES = {
    "qfield.html": "text/html; charset=utf-8",
    "qfield.js": "text/javascript; charset=utf-8",
    "qfield.wasm": "application/wasm",
    "qfield.data": "application/octet-stream",
    "qtloader.js": "text/javascript; charset=utf-8",
    "qtlogo.svg": "image/svg+xml",
}
COMMENT_MARKER = "<!-- qfield-wasm-preview -->"


def command(*args, **kwargs):
    return subprocess.run(args, check=True, **kwargs)


def api(path):
    result = command("gh", "api", path, stdout=subprocess.PIPE)
    return json.loads(result.stdout)


def object_url(key):
    return f"{BUCKET}/{key}"


def upload(path, key, mime, cache_control):
    command(
        "s3cmd", "put", "--acl-public", "--mime-type", mime,
        "--add-header", f"Cache-Control:{cache_control}", str(path), object_url(key),
    )


def redirect(path, destination):
    # The destination is generated from validated identifiers, never artifact data.
    path.write_text(
        "<!doctype html><meta charset=\"utf-8\"><title>QField</title>"
        f"<script>location.replace({json.dumps(destination)}"
        " + location.search + location.hash)</script>"
        f'<a href="{destination}">Open QField</a>\n',
        encoding="utf-8",
    )


def valid_artifact(archive, directory):
    with zipfile.ZipFile(archive) as zipped:
        entries = zipped.infolist()
        if {entry.filename for entry in entries} != set(FILES) or len(entries) != len(FILES):
            raise ValueError("Unexpected WASM release artifact contents")
        for entry in entries:
            if entry.is_dir() or entry.file_size > 250_000_000:
                raise ValueError(f"Invalid artifact entry: {entry.filename}")
            with zipped.open(entry) as source, (directory / entry.filename).open("wb") as target:
                while chunk := source.read(1024 * 1024):
                    target.write(chunk)


def download_artifact(run_id, directory):
    artifacts = api(f"repos/{REPOSITORY}/actions/runs/{run_id}/artifacts?per_page=100")["artifacts"]
    matches = [
        item for item in artifacts
        if item["name"].startswith("qfield-")
        and item["name"].endswith("-wasm-release")
        and not item["expired"]
    ]
    if len(matches) != 1:
        raise ValueError(f"Expected exactly one release artifact, found {len(matches)}")
    archive = directory / "artifact.zip"
    with archive.open("wb") as output:
        command("gh", "api", f"repos/{REPOSITORY}/actions/artifacts/{matches[0]['id']}/zip", stdout=output)
    valid_artifact(archive, directory)


def delete_preview(number):
    prefix = f"{BUCKET}/pr/{number}/"
    result = command("s3cmd", "ls", "--recursive", prefix, stdout=subprocess.PIPE, text=True)
    objects = [line.split()[-1] for line in result.stdout.splitlines() if line.strip()]
    for key in objects:
        if not key.startswith(prefix):
            raise ValueError(f"Unexpected S3 object outside preview prefix: {key}")
        command("s3cmd", "del", key)


def clean_closed_previews():
    prefix = f"{BUCKET}/pr/"
    result = command("s3cmd", "ls", "--recursive", prefix, stdout=subprocess.PIPE, text=True)
    numbers = set()
    for line in result.stdout.splitlines():
        if not line.strip():
            continue
        key = line.split()[-1]
        match = re.fullmatch(re.escape(prefix) + r"([1-9][0-9]*)/.+", key)
        if not match:
            raise ValueError(f"Unexpected S3 object in PR prefix: {key}")
        numbers.add(int(match.group(1)))
    for number in sorted(numbers):
        if api(f"repos/{REPOSITORY}/pulls/{number}")["state"] == "closed":
            delete_preview(number)


def update_comment(number, sha):
    body = f"{COMMENT_MARKER}\nWebAssembly preview for `{sha}`: {SITE}/pr/{number}/index.html"
    response = command(
        "gh", "api", "--paginate", "--slurp",
        f"repos/{REPOSITORY}/issues/{number}/comments?per_page=100", stdout=subprocess.PIPE,
    )
    comments = [comment for page in json.loads(response.stdout) for comment in page]
    existing = next(
        (item for item in comments if item["user"]["login"] == "github-actions[bot]"
         and item["body"].startswith(COMMENT_MARKER)),
        None,
    )
    if existing:
        command("gh", "api", "--method", "PATCH",
                f"repos/{REPOSITORY}/issues/comments/{existing['id']}", "-f", f"body={body}")
    else:
        command("gh", "api", "--method", "POST",
                f"repos/{REPOSITORY}/issues/{number}/comments", "-f", f"body={body}")


def is_current_run(run):
    current = api(f"repos/{REPOSITORY}/actions/runs/{int(run['id'])}")
    if current["run_attempt"] != run["run_attempt"]:
        return False
    query = urllib.parse.urlencode({
        "branch": run["head_branch"], "event": run["event"], "per_page": 100,
    })
    runs = api(f"repos/{REPOSITORY}/actions/workflows/wasm.yml/runs?{query}")["workflow_runs"]
    return not any(item["id"] > run["id"] for item in runs)


def current_pr(run):
    if run["head_repository"]["full_name"] != REPOSITORY:
        print("Skipping fork PR")
        return None
    associated = run["pull_requests"]
    if len(associated) != 1:
        raise ValueError("Expected exactly one PR associated with the build")
    number = int(associated[0]["number"])
    pr = api(f"repos/{REPOSITORY}/pulls/{number}")
    if pr["head"]["repo"] is None or pr["head"]["repo"]["full_name"] != REPOSITORY:
        print("Skipping fork PR")
        return None
    if pr["state"] != "open" or pr["head"]["sha"] != run["head_sha"]:
        print("Skipping closed or superseded PR build")
        return None
    if not is_current_run(run):
        print("Skipping older PR build")
        return None
    return number


def release_tag(run):
    tag = run["head_branch"]
    if not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+", tag):
        raise ValueError(f"Unexpected release tag: {tag}")
    release = api(f"repos/{REPOSITORY}/releases/tags/{tag}")
    commit = api(f"repos/{REPOSITORY}/commits/{tag}")
    if release["draft"] or release["prerelease"] or commit["sha"] != run["head_sha"]:
        raise ValueError("Release is not a published stable release at the built commit")
    return tag


def publish(event, directory):
    run = event["workflow_run"]
    run_id = int(run["id"])
    attempt = int(run["run_attempt"])
    if run["event"] == "pull_request":
        number = current_pr(run)
        if number is None:
            return
        prefix = f"pr/{number}"
    elif run["event"] == "release":
        tag = release_tag(run)
        if not is_current_run(run):
            print("Skipping older release build")
            return
        prefix = f"releases/{tag}"
    else:
        raise ValueError("Unexpected build event")

    build = f"{prefix}/builds/{run_id}-{attempt}"
    download_artifact(run_id, directory)
    for name, mime in FILES.items():
        upload(directory / name, f"{build}/{name}", mime, "public, max-age=31536000, immutable")

    if run["event"] == "pull_request" and current_pr(run) != number:
        print("PR changed while uploading; not updating preview")
        return
    pointer = directory / "index.html"
    redirect(pointer, f"/{build}/qfield.html")
    upload(pointer, f"{prefix}/index.html", "text/html; charset=utf-8", "no-cache")
    if run["event"] == "pull_request":
        update_comment(number, run["head_sha"])
    elif api(f"repos/{REPOSITORY}/releases/latest")["tag_name"] == tag:
        upload(pointer, "latest/index.html", "text/html; charset=utf-8", "no-cache")
        redirect(pointer, "/latest/index.html")
        upload(pointer, "index.html", "text/html; charset=utf-8", "no-cache")


def main():
    if os.environ.get("GITHUB_REPOSITORY") != REPOSITORY:
        raise ValueError("Refusing to publish from another repository")
    config = os.environ.get("WASM_S3CMD_CFG")
    if not config:
        raise ValueError("WASM_S3CMD_CFG must contain the restricted S3 client configuration")
    event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    with tempfile.TemporaryDirectory() as temporary:
        directory = Path(temporary)
        config_path = directory / ".s3cfg"
        config_path.write_text(config, encoding="utf-8")
        config_path.chmod(0o600)
        os.environ["HOME"] = str(directory)
        if os.environ["GITHUB_EVENT_NAME"] == "pull_request_target":
            number = int(event["pull_request"]["number"])
            if api(f"repos/{REPOSITORY}/pulls/{number}")["state"] == "closed":
                delete_preview(number)
        elif os.environ["GITHUB_EVENT_NAME"] == "schedule":
            clean_closed_previews()
        else:
            publish(event, directory)


if __name__ == "__main__":
    main()
