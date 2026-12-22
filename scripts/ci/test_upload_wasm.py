import os
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("upload_wasm.sh")


class UploadWasmTest(unittest.TestCase):
    def run_upload(self, event, pr_state="open", latest="v4.4.2"):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "bin").mkdir()
            (root / "build/output/bin").mkdir(parents=True)
            log = root / "commands"
            for name in ("qfield.html", "qfield.js", "qfield.wasm", "qfield.data", "qtloader.js", "qtlogo.svg"):
                (root / "build/output/bin" / name).write_text(name)
            s3cmd = root / "bin/s3cmd"
            s3cmd.write_text('#!/bin/bash\nprintf "%s\\n" "$*" >> "$LOG"\n')
            s3cmd.chmod(0o755)
            gh = root / "bin/gh"
            gh.write_text("""#!/bin/bash
printf 'gh %s\\n' "$*" >> "$LOG"
case "$*" in
  *pulls/123*) printf '%s\\tabc\\topengisch/QField\\n' "$PR_STATE" ;;
  *releases/latest*) echo "$LATEST" ;;
  *comments*--paginate*) ;;
esac
""")
            gh.chmod(0o755)
            env = os.environ | {
                "HOME": str(root), "PATH": f"{root / 'bin'}:{os.environ['PATH']}",
                "LOG": str(log), "S3CFG": "test config", "GH_TOKEN": "test",
                "GITHUB_EVENT_NAME": event, "GITHUB_REPOSITORY": "opengisch/QField",
                "GITHUB_RUN_ID": "42", "GITHUB_RUN_ATTEMPT": "1",
                "PR_NUMBER": "123", "PR_HEAD_SHA": "abc", "PR_STATE": pr_state,
                "RELEASE_TAG": "v4.4.2", "LATEST": latest,
            }
            subprocess.run(["bash", str(SCRIPT)], cwd=root, env=env, check=True, capture_output=True)
            return log.read_text()

    def test_preview_uploads_build_and_pointer(self):
        log = self.run_upload("pull_request")
        self.assertIn("s3://qfieldapks/wasm/pr/123/builds/42-1/qfield.wasm", log)
        self.assertIn("s3://qfieldapks/wasm/pr/123/index.html", log)
        self.assertIn("issues/123/comments", log)

    def test_closed_preview_is_not_uploaded(self):
        self.assertNotIn("s3://", self.run_upload("pull_request", pr_state="closed"))

    def test_older_release_does_not_update_latest(self):
        log = self.run_upload("release", latest="v4.4.3")
        self.assertIn("s3://qfieldapks/wasm/releases/v4.4.2/index.html", log)
        self.assertNotIn("s3://qfieldapks/wasm/latest/index.html", log)


if __name__ == "__main__":
    unittest.main()
