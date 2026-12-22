import importlib.util
import tempfile
import unittest
import warnings
import zipfile
from pathlib import Path
from unittest.mock import patch

spec = importlib.util.spec_from_file_location("publish_wasm", Path(__file__).with_name("publish_wasm.py"))
publisher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(publisher)


class PublishWasmTests(unittest.TestCase):
    def test_artifact_rejects_unexpected_or_duplicate_files(self):
        for extra in ("../escape", "qfield.js"):
            with self.subTest(extra=extra), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                archive = root / "artifact.zip"
                with zipfile.ZipFile(archive, "w") as zipped:
                    for name in publisher.FILES:
                        zipped.writestr(name, b"content")
                    with warnings.catch_warnings():
                        warnings.simplefilter("ignore", UserWarning)
                        zipped.writestr(extra, b"bad")
                with self.assertRaises(ValueError):
                    publisher.valid_artifact(archive, root)
                self.assertFalse((root.parent / "escape").exists())

    def test_closed_or_superseded_pr_is_not_published(self):
        run = {
            "id": 20, "run_attempt": 1, "event": "pull_request",
            "head_branch": "feature", "head_sha": "abc",
            "head_repository": {"full_name": publisher.REPOSITORY},
            "pull_requests": [{"number": 123}],
        }
        for state, sha in (("closed", "abc"), ("open", "new")):
            pr = {"state": state, "head": {"sha": sha, "repo": {"full_name": publisher.REPOSITORY}}}
            with self.subTest(state=state, sha=sha), patch.object(publisher, "api", return_value=pr):
                self.assertIsNone(publisher.current_pr(run))

    def test_fork_pr_is_not_published(self):
        run = {"head_repository": {"full_name": "someone/fork"}}
        with patch.object(publisher, "api") as api:
            self.assertIsNone(publisher.current_pr(run))
            api.assert_not_called()

    def test_older_run_or_attempt_is_not_current(self):
        run = {"id": 20, "run_attempt": 1, "event": "pull_request", "head_branch": "feature"}
        with patch.object(publisher, "api", return_value={"run_attempt": 2}):
            self.assertFalse(publisher.is_current_run(run))
        with patch.object(publisher, "api", side_effect=[{"run_attempt": 1}, {"workflow_runs": [{"id": 21}]}]):
            self.assertFalse(publisher.is_current_run(run))

    def test_pr_pointer_is_not_updated_if_head_changes_during_upload(self):
        run = {"id": 20, "run_attempt": 1, "event": "pull_request", "head_sha": "abc"}
        with tempfile.TemporaryDirectory() as tmp, \
             patch.object(publisher, "current_pr", side_effect=[123, None]), \
             patch.object(publisher, "download_artifact"), \
             patch.object(publisher, "upload") as upload, \
             patch.object(publisher, "update_comment") as comment:
            publisher.publish({"workflow_run": run}, Path(tmp))
            self.assertEqual(len(publisher.FILES), upload.call_count)
            comment.assert_not_called()

    def test_redirect_preserves_query_and_fragment(self):
        with tempfile.TemporaryDirectory() as tmp:
            pointer = Path(tmp) / "index.html"
            publisher.redirect(pointer, "/releases/v4.4.2/builds/42-1/qfield.html")
            self.assertIn("location.search + location.hash", pointer.read_text())

    def test_sweep_deletes_only_closed_preview_prefixes(self):
        class Listing:
            stdout = (
                "2026-01-01 00:00 10 s3://qfieldapks/wasm/pr/12/index.html\n"
                "2026-01-01 00:00 10 s3://qfieldapks/wasm/pr/13/index.html\n"
            )

        with patch.object(publisher, "command", return_value=Listing()), \
             patch.object(publisher, "api", side_effect=[{"state": "closed"}, {"state": "open"}]), \
             patch.object(publisher, "delete_preview") as delete:
            publisher.clean_closed_previews()
            delete.assert_called_once_with(12)

    def test_release_updates_latest_only_for_current_latest(self):
        run = {"id": 20, "run_attempt": 1, "event": "release", "head_sha": "abc"}
        with tempfile.TemporaryDirectory() as tmp, \
             patch.object(publisher, "release_tag", return_value="v4.4.1"), \
             patch.object(publisher, "is_current_run", return_value=True), \
             patch.object(publisher, "download_artifact"), \
             patch.object(publisher, "upload") as upload, \
             patch.object(publisher, "api", return_value={"tag_name": "v4.4.2"}):
            publisher.publish({"workflow_run": run}, Path(tmp))
            keys = [call.args[1] for call in upload.call_args_list]
            self.assertIn("releases/v4.4.1/index.html", keys)
            self.assertNotIn("latest/index.html", keys)
            self.assertNotIn("index.html", keys)


if __name__ == "__main__":
    unittest.main()
