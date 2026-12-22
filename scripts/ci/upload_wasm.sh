#!/bin/bash
set -euo pipefail

bucket=s3://qfieldapks/wasm
site=https://wasm.qfield.org
output=build/output/bin

current_pr() {
  gh api "repos/$GITHUB_REPOSITORY/pulls/$PR_NUMBER" \
    --jq '[.state, .head.sha, .head.repo.full_name] | @tsv'
}

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
  [[ "$PR_NUMBER" =~ ^[0-9]+$ ]]
  expected=$(printf 'open\t%s\t%s' "$PR_HEAD_SHA" "$GITHUB_REPOSITORY")
  if [[ "$(current_pr)" != "$expected" ]]; then
    echo "PR has closed or changed; skipping preview"
    exit 0
  fi
fi

[[ -n "${S3CFG:-}" ]] || { echo "S3CMD_CFG is required" >&2; exit 1; }
umask 077
printf '%s\n' "$S3CFG" > ~/.s3cfg
trap 'rm -f ~/.s3cfg' EXIT

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
  prefix="pr/$PR_NUMBER"
else
  [[ "$RELEASE_TAG" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]
  prefix="releases/$RELEASE_TAG"
fi

build="$prefix/builds/$GITHUB_RUN_ID-$GITHUB_RUN_ATTEMPT"
for file in qfield.html qfield.js qfield.wasm qfield.data qtloader.js qtlogo.svg; do
  case "$file" in
    *.html) mime='text/html; charset=utf-8' ;;
    *.js) mime='text/javascript; charset=utf-8' ;;
    *.wasm) mime='application/wasm' ;;
    *.svg) mime='image/svg+xml' ;;
    *) mime='application/octet-stream' ;;
  esac
  s3cmd put --acl-public -m "$mime" \
    --add-header 'Cache-Control:public, max-age=31536000, immutable' \
    "$output/$file" "$bucket/$build/$file"
done

if [[ "$GITHUB_EVENT_NAME" == pull_request ]] && [[ "$(current_pr)" != "$expected" ]]; then
  echo "PR has closed or changed during upload; not updating preview"
  exit 0
fi

pointer=$(mktemp)
trap 'rm -f ~/.s3cfg "$pointer"' EXIT
printf '<!doctype html><meta charset="utf-8"><script>location.replace("/%s/qfield.html" + location.search + location.hash)</script>\n' "$build" > "$pointer"
s3cmd put --acl-public -m 'text/html; charset=utf-8' \
  --add-header 'Cache-Control:no-cache' "$pointer" "$bucket/$prefix/index.html"

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
  body="<!-- qfield-wasm-preview -->
WebAssembly preview for \`$PR_HEAD_SHA\`: $site/$prefix/index.html"
  comment=$(gh api --paginate --slurp "repos/$GITHUB_REPOSITORY/issues/$PR_NUMBER/comments?per_page=100" \
    --jq '[.[][] | select(.user.login == "github-actions[bot]" and (.body | startswith("<!-- qfield-wasm-preview -->")))] | first | .id // empty')
  if [[ -n "$comment" ]]; then
    gh api --method PATCH "repos/$GITHUB_REPOSITORY/issues/comments/$comment" -f "body=$body" > /dev/null
  else
    gh api --method POST "repos/$GITHUB_REPOSITORY/issues/$PR_NUMBER/comments" -f "body=$body" > /dev/null
  fi
elif [[ "$(gh api "repos/$GITHUB_REPOSITORY/releases/latest" --jq .tag_name)" == "$RELEASE_TAG" ]]; then
  s3cmd put --acl-public -m 'text/html; charset=utf-8' \
    --add-header 'Cache-Control:no-cache' "$pointer" "$bucket/latest/index.html"
  printf '<!doctype html><meta charset="utf-8"><script>location.replace("/latest/index.html" + location.search + location.hash)</script>\n' > "$pointer"
  s3cmd put --acl-public -m 'text/html; charset=utf-8' \
    --add-header 'Cache-Control:no-cache' "$pointer" "$bucket/index.html"
fi
