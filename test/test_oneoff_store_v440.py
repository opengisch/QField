import os
from pathlib import Path
import subprocess
import tempfile
import unittest


SCRIPT = Path(__file__).resolve().parents[1] / "scripts/ci/oneoff-store-v440.sh"


class StoreSubmissionTest(unittest.TestCase):
    def run_submission(self, scenario):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            commands = {
                "msstore": """#!/usr/bin/env bash
echo "$2" >> "$CALLS"
if [[ "$2" == update ]]; then printf '%s\\n' "$@" > "$UPDATE_ARGS"; fi
case "$2" in
  status)
    if [[ "$SCENARIO" == "empty" && ! -f "$UPDATED" ]]; then
      echo '{"ResponseData":{"IsReady":false,"OngoingSubmissionId":null},"IsSuccess":true,"Errors":[{"Code":"modulenotready","Target":"packages"},{"Code":"nodatafound","Target":"packages"}]}'
    elif [[ "$SCENARIO" == "empty_with_error" ]]; then
      echo '{"ResponseData":{"IsReady":false,"OngoingSubmissionId":null},"IsSuccess":true,"Errors":[{"Code":"nodatafound","Target":"packages"},{"Code":"packageuploaderror","Target":"packages"}]}'
    elif [[ "$SCENARIO" == "empty_active" ]]; then
      echo '{"ResponseData":{"IsReady":false,"OngoingSubmissionId":"123"},"IsSuccess":true,"Errors":[{"Code":"nodatafound","Target":"packages"}]}'
    elif [[ "$SCENARIO" == "not_ready" && ! -f "$SEEN" ]]; then
      touch "$SEEN"
      printf '{"ResponseData":{"IsReady":false,"OngoingSubmissionId":null},"IsSuccess":true,"Errors":[{"Code":"modulenotready","Message":"Package Module is not in Ready\\nStatus.","Target":"packages"}]}\\n'
    elif [[ "$SCENARIO" == "other_error" ]]; then
      echo '{"IsSuccess":true,"ResponseData":{"IsReady":false},"Errors":[{"Code":"packageuploaderror","Target":"packages","Message":"Upload failed"}]}'
    elif [[ "$SCENARIO" == "invalid" ]]; then
      echo '{"IsSuccess":true,"ResponseData":broken}'
    else
      echo '{"IsSuccess":true,"ResponseData":{"IsReady":true,"OngoingSubmissionId":null},"Errors":[]}'
    fi ;;
  update) touch "$UPDATED" ;;
  publish) exit 0 ;;
esac
""",
                "curl": """#!/usr/bin/env bash
while [[ "$1" != "--output" ]]; do shift; done
printf same > "$2"
""",
                "sleep": "#!/usr/bin/env bash\nexit 0\n",
            }
            for name, contents in commands.items():
                command = root / name
                command.write_text(contents)
                command.chmod(0o755)
            env = os.environ | {
                "PATH": f"{root}:{os.environ['PATH']}",
                "STORE_PRODUCT_ID": "test-product",
                "SCENARIO": scenario,
                "CALLS": str(root / "calls"),
                "SEEN": str(root / "seen"),
                "UPDATED": str(root / "updated"),
                "UPDATE_ARGS": str(root / "update_args"),
            }
            result = subprocess.run(
                ["bash", str(SCRIPT)], env=env, text=True, capture_output=True
            )
            args = root / "update_args"
            return result, (root / "calls").read_text().splitlines(), args.read_text() if args.exists() else ""

    def test_waits_for_package_module_to_be_ready(self):
        result, calls, args = self.run_submission("not_ready")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(calls[:3], ["status", "status", "status"])
        self.assertEqual(calls.count("update"), 1)
        self.assertEqual(calls.count("publish"), 1)
        self.assertNotIn("--skipInitialPolling", args)

    def test_empty_draft_is_restored_via_api(self):
        result, calls, args = self.run_submission("empty")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("--skipInitialPolling", args)
        self.assertEqual(calls.count("update"), 1)
        self.assertEqual(calls.count("publish"), 1)

    def test_empty_draft_with_other_error_is_not_updated(self):
        for scenario in ("empty_with_error", "empty_active"):
            with self.subTest(scenario=scenario):
                result, calls, _ = self.run_submission(scenario)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(calls, ["status"])

    def test_package_upload_error_is_not_retried(self):
        result, calls, _ = self.run_submission("other_error")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(calls, ["status"])

    def test_invalid_output_is_reported_without_updating(self):
        result, calls, _ = self.run_submission("invalid")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('"ResponseData":broken', result.stdout)
        self.assertEqual(calls, ["status"])


if __name__ == "__main__":
    unittest.main()
