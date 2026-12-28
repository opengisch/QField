#!/bin/bash
set -euo pipefail

bucket=s3://qfieldapks/wasm
output=build/output/bin

current_pr() {
	gh api "repos/$GITHUB_REPOSITORY/pulls/$PR_NUMBER" \
		--jq '[.state, .head.sha, .head.repo.full_name] | @tsv'
}

[[ -n "${S3CFG:-}" ]] || {
	echo "Not uploading artifacts ..."
	exit 0
}

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
	[[ "$PR_NUMBER" =~ ^[0-9]+$ ]]
	expected=$(printf 'open\t%s\t%s' "$PR_HEAD_SHA" "$GITHUB_REPOSITORY")
	if [[ "$(current_pr)" != "$expected" ]]; then
		echo "PR has closed or changed; skipping preview"
		exit 0
	fi
fi

umask 077
printf '%s\n' "$S3CFG" >~/.s3cfg
trap 'rm -f ~/.s3cfg' EXIT

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
	prefix="pr/$PR_NUMBER"
else
	[[ "${CI_TAG:-}" =~ ^[a-zA-Z0-9][a-zA-Z0-9._-]*$ ]] || {
		echo "CI_TAG must be a nonempty safe path component" >&2
		exit 1
	}
	prefix="releases/$CI_TAG"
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

s3cmd put --acl-public -m 'text/javascript; charset=utf-8' \
	--add-header 'Cache-Control:no-cache' \
	"$output/service-worker.js" "$bucket/$prefix/service-worker.js"

pointer=$(mktemp)
trap 'rm -f ~/.s3cfg "$pointer"' EXIT
printf '<!doctype html><meta charset="utf-8"><script>location.replace("/%s/qfield.html" + location.search + location.hash)</script>\n' "$build" >"$pointer"
s3cmd put --acl-public -m 'text/html; charset=utf-8' \
	--add-header 'Cache-Control:no-cache' "$pointer" "$bucket/$prefix/index.html"

if [[ "$GITHUB_EVENT_NAME" == pull_request ]]; then
	echo "published=true" >>"$GITHUB_OUTPUT"
elif [[ "${RELEASE_PRERELEASE:-false}" != true ]]; then
	latest=$(gh api "repos/$GITHUB_REPOSITORY/releases/latest" --jq .tag_name)
	if [[ "$latest" == "$CI_TAG" ]]; then
		s3cmd put --acl-public -m 'text/html; charset=utf-8' \
			--add-header 'Cache-Control:no-cache' "$pointer" "$bucket/latest/index.html"
		printf '<!doctype html><meta charset="utf-8"><script>location.replace("/latest/index.html" + location.search + location.hash)</script>\n' >"$pointer"
		s3cmd put --acl-public -m 'text/html; charset=utf-8' \
			--add-header 'Cache-Control:no-cache' "$pointer" "$bucket/index.html"
	fi
fi
