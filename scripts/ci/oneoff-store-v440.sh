#!/usr/bin/env bash
set -euo pipefail

: "${STORE_PRODUCT_ID:?Store product ID is required}"

status() {
  local result
  if ! result=$(msstore submission status "$STORE_PRODUCT_ID" --verbose); then
    echo "::error::Could not retrieve Store submission status."
    return 1
  fi
  echo "$result"
}

wait_until_ready() {
  local result normalized attempt allow_empty=${1:-false}
  skip_initial_polling=false
  for attempt in {1..20}; do
    echo "Store readiness check $attempt/20 at $(date -u +%FT%TZ)"
    if ! result=$(status); then
      echo "$result"
      return 1
    fi
    # The CLI renders JSON through Spectre.Console, which can wrap inside strings.
    if ! normalized=$(printf '%s' "$result" | python -c 'import json, sys; print(json.dumps(json.load(sys.stdin, strict=False)))'); then
      printf '%s\n' "$result"
      echo "::error::Could not parse Store status output; not changing the submission."
      return 1
    fi
    printf '%s\n' "$normalized" | jq .
    if printf '%s\n' "$normalized" | jq -e '
      .IsSuccess == true and .ResponseData.IsReady == true and
      (.ResponseData.OngoingSubmissionId == null or .ResponseData.OngoingSubmissionId == "") and
      ((.Errors // []) | length == 0)
    ' >/dev/null; then
      return 0
    fi
    if [[ "$allow_empty" == true ]] && printf '%s\n' "$normalized" | jq -e '
      .IsSuccess == true and .ResponseData.IsReady == false and
      (.ResponseData.OngoingSubmissionId == null or .ResponseData.OngoingSubmissionId == "") and
      ((.Errors // []) | any((.Code // "" | ascii_downcase) == "nodatafound" and
                              (.Target // "" | ascii_downcase) == "packages")) and
      ((.Errors // []) | all(
        (.Target // "" | ascii_downcase) == "packages" and
        ((.Code // "" | ascii_downcase) == "nodatafound" or
         (.Code // "" | ascii_downcase) == "modulenotready")
      ))
    ' >/dev/null; then
      echo "Package draft is empty; the update must bypass initial readiness polling."
      skip_initial_polling=true
      return 0
    fi
    if ! printf '%s\n' "$normalized" | jq -e '
      (.Errors // []) | all(
        ((.Code // "" | ascii_downcase) == "modulenotready" and
         (.Target // "" | ascii_downcase) == "packages") or
        ((.Message // "") | test("One Active Submission In-Progress"; "i"))
      )
    ' >/dev/null; then
      echo "::error::Store returned an unexpected error; not retrying."
      return 1
    fi
    if (( attempt < 20 )); then sleep 30; fi
  done
  echo "::error::Store did not become ready within the bounded wait."
  return 1
}

echo "Checking Store state before touching the 4.4.0 submission."
wait_until_ready true

temp_dir=$(mktemp -d)
cleanup() {
  rm -f "$temp_dir/store.msi" "$temp_dir/release.msi"
  rmdir "$temp_dir"
}
trap cleanup EXIT

for arch in x64 arm64; do
  store_url="https://sos-ch-dk-2.exo.io/qfieldapks/releases/files/QField-$arch.msi"
  release_url="https://github.com/opengisch/QField/releases/download/v4.4.0/qfield-v4.4.0-windows-$arch.msi"
  echo "Verifying $arch Store package matches the 4.4.0 release asset."
  curl --fail --location --retry 2 --max-time 240 --output "$temp_dir/store.msi" "$store_url"
  curl --fail --location --retry 2 --max-time 240 --output "$temp_dir/release.msi" "$release_url"
  store_hash=$(sha256sum "$temp_dir/store.msi" | cut -d ' ' -f 1)
  release_hash=$(sha256sum "$temp_dir/release.msi" | cut -d ' ' -f 1)
  echo "$arch Store SHA-256: $store_hash; release SHA-256: $release_hash"
  if [[ "$store_hash" != "$release_hash" ]]; then
    echo "::error::$arch Store package does not match the 4.4.0 release asset."
    exit 1
  fi
done

echo "Rechecking Store state after package verification."
wait_until_ready true

product_update='{"packages":[{"packageUrl":"https://sos-ch-dk-2.exo.io/qfieldapks/releases/files/QField-x64.msi","languages":["en"],"architectures":["X64"],"isSilentInstall":false,"installerParameters":"/quiet /norestart","packageType":"msi"},{"packageUrl":"https://sos-ch-dk-2.exo.io/qfieldapks/releases/files/QField-arm64.msi","languages":["en"],"architectures":["Arm64"],"isSilentInstall":false,"installerParameters":"/quiet /norestart","packageType":"msi"}]}'

echo "Updating the submission once, with verbose diagnostics."
update_options=(--verbose)
if [[ "$skip_initial_polling" == true ]]; then
  update_options+=(--skipInitialPolling)
fi
if ! msstore submission update "$STORE_PRODUCT_ID" "$product_update" "${update_options[@]}"; then
  echo "::error::Update failed; it may already have committed changes. Not retrying or publishing."
  status || echo "::warning::Could not retrieve status after update failure."
  exit 1
fi

echo "Checking Store readiness before publishing."
wait_until_ready
echo "Publishing the submission once, with verbose diagnostics."
if ! msstore submission publish "$STORE_PRODUCT_ID" --verbose; then
  echo "::error::Publish failed; its outcome may be ambiguous. Not retrying."
  status || echo "::warning::Could not retrieve status after publish failure."
  exit 1
fi

echo "Store submission was accepted. Final status:"
status