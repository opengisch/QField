import os
import subprocess
import tempfile
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path

WORKFLOW = Path(__file__).resolve().parents[2] / ".github/workflows/s3clean.yml"


class S3CleanupTest(unittest.TestCase):
    def test_expired_pr_previews_are_cleaned_but_releases_are_kept(self):
        command = next(
            line.strip()
            for line in WORKFLOW.read_text().splitlines()
            if 'awk -v dys="120"' in line
        )
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            s3cmd = root / "s3cmd"
            s3cmd.write_text(
                '#!/bin/sh\n'
                'if [ "$1" = ls ]; then cat "$LISTING"; '
                'elif [ "$1" = del ]; then printf "%s\\n" "$2" >> "$DELETED"; '
                'else exit 1; fi\n'
            )
            s3cmd.chmod(0o755)
            now = datetime.now(timezone.utc)
            old = (now - timedelta(days=121)).strftime("%Y-%m-%d %H:%M")
            fresh = (now - timedelta(days=119)).strftime("%Y-%m-%d %H:%M")
            keys = [
                (old, "s3://qfieldapks/wasm/pr/123/index.html"),
                (old, "s3://qfieldapks/wasm/pr/123/service-worker.js"),
                (old, "s3://qfieldapks/wasm/pr/123/builds/42/qfield.wasm"),
                (fresh, "s3://qfieldapks/wasm/pr/123/builds/43/qfield.wasm"),
                (old, "s3://qfieldapks/wasm/releases/v4.4.2/index.html"),
                (old, "s3://qfieldapks/wasm/latest/index.html"),
                (old, "s3://qfieldapks/wasm/index.html"),
                (old, "s3://qfieldapks/ci-builds/qfield.apk"),
            ]
            listing = root / "listing"
            listing.write_text("".join(f"{date} 100 {key}\n" for date, key in keys))
            deleted = root / "deleted"
            env = os.environ | {
                "PATH": f"{root}:{os.environ['PATH']}",
                "LISTING": str(listing),
                "DELETED": str(deleted),
                "TZ": "UTC",
            }
            subprocess.run(["bash", "-o", "pipefail", "-c", command], env=env, check=True)
            self.assertEqual(
                deleted.read_text().splitlines(),
                [keys[0][1], keys[1][1], keys[2][1], keys[7][1]],
            )


if __name__ == "__main__":
    unittest.main()
