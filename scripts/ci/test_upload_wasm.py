import os
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("upload_wasm.sh")


class UploadWasmTest(unittest.TestCase):
    def run_upload(
        self,
        event,
        pr_state="open",
        latest="v4.4.2",
        fail_upload=False,
        tag="v4.4.2",
        prerelease=False,
        fail_latest=False,
        expect_failure=False,
    ):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "bin").mkdir()
            (root / "build/output/bin").mkdir(parents=True)
            log = root / "commands"
            for name in (
                "qfield.html",
                "qfield.js",
                "qfield.wasm",
                "qfield.data",
                "qtloader.js",
                "qtlogo.svg",
                "service-worker.js",
            ):
                (root / "build/output/bin" / name).write_text(name)
            s3cmd = root / "bin/s3cmd"
            s3cmd.write_text(
                '#!/bin/bash\nprintf "%s\\n" "$*" >> "$LOG"\n[[ "$FAIL_UPLOAD" != true ]]\n'
            )
            s3cmd.chmod(0o755)
            gh = root / "bin/gh"
            gh.write_text("""#!/bin/bash
printf 'gh %s\\n' "$*" >> "$LOG"
case "$*" in
  *pulls/123*) printf '%s\\tabc\\topengisch/QField\\n' "$PR_STATE" ;;
  *releases/latest*) [[ "$FAIL_LATEST" != true ]] || exit 1; echo "$LATEST" ;;
esac
""")
            gh.chmod(0o755)
            env = os.environ | {
                "HOME": str(root),
                "PATH": f"{root / 'bin'}:{os.environ['PATH']}",
                "LOG": str(log),
                "S3CFG": "test config",
                "GH_TOKEN": "test",
                "GITHUB_EVENT_NAME": event,
                "GITHUB_REPOSITORY": "opengisch/QField",
                "GITHUB_RUN_ID": "42",
                "GITHUB_RUN_ATTEMPT": "1",
                "PR_NUMBER": "123",
                "PR_HEAD_SHA": "abc",
                "PR_STATE": pr_state,
                "CI_TAG": tag,
                "RELEASE_PRERELEASE": str(prerelease).lower(),
                "LATEST": latest,
                "GITHUB_OUTPUT": str(root / "output"),
                "FAIL_UPLOAD": str(fail_upload).lower(),
                "FAIL_LATEST": str(fail_latest).lower(),
            }
            result = subprocess.run(
                ["bash", str(SCRIPT)], cwd=root, env=env, capture_output=True
            )
            self.assertEqual(
                fail_upload or fail_latest or expect_failure,
                result.returncode != 0,
                result.stderr.decode(),
            )
            return (log.read_text() if log.exists() else ""), (
                (root / "output").read_text() if (root / "output").exists() else ""
            )

    def test_preview_uploads_build_and_pointer(self):
        log, output = self.run_upload("pull_request")
        self.assertIn("s3://qfieldapks/wasm/pr/123/builds/42-1/qfield.wasm", log)
        self.assertIn(
            "Cache-Control:no-cache build/output/bin/service-worker.js "
            "s3://qfieldapks/wasm/pr/123/service-worker.js",
            log,
        )
        self.assertIn("s3://qfieldapks/wasm/pr/123/index.html", log)
        self.assertEqual("published=true\n", output)
        self.assertNotIn("issues/123/comments", log)

    def test_closed_preview_is_not_uploaded(self):
        log, output = self.run_upload("pull_request", pr_state="closed")
        self.assertNotIn("s3://", log)
        self.assertEqual("", output)

    def test_failed_upload_does_not_schedule_comment(self):
        _, output = self.run_upload("pull_request", fail_upload=True)
        self.assertEqual("", output)

    def test_older_release_does_not_update_latest(self):
        log, _ = self.run_upload("release", latest="v4.4.3")
        self.assertIn("s3://qfieldapks/wasm/releases/v4.4.2/index.html", log)
        self.assertNotIn("s3://qfieldapks/wasm/latest/index.html", log)

    def test_latest_release_updates_latest(self):
        log, _ = self.run_upload("release")
        self.assertIn("s3://qfieldapks/wasm/releases/v4.4.2/index.html", log)
        self.assertIn("s3://qfieldapks/wasm/latest/index.html", log)

    def test_prerelease_uploads_without_updating_latest(self):
        log, _ = self.run_upload("release", tag="v4.5.0-rc1", prerelease=True)
        self.assertIn("s3://qfieldapks/wasm/releases/v4.5.0-rc1/index.html", log)
        self.assertNotIn("releases/latest", log)
        self.assertNotIn("s3://qfieldapks/wasm/latest/index.html", log)

    def test_invalid_release_tag_is_rejected(self):
        log, _ = self.run_upload("release", tag="../other", expect_failure=True)
        self.assertNotIn("s3://", log)

    def test_latest_lookup_failure_is_reported(self):
        log, _ = self.run_upload("release", fail_latest=True)
        self.assertNotIn("s3://qfieldapks/wasm/latest/index.html", log)


if __name__ == "__main__":
    unittest.main()
