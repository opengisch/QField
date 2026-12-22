# WebAssembly publishing

The WebAssembly build uploads release and profiling artifacts as before. A separate
workflow on the default branch publishes only the release artifact to
`s3://qfieldapks/wasm/`. It does not check out or execute PR code.

Configure these before enabling publication:

1. Create a GitHub Actions environment named `wasm-publish`. Restrict its
   deployment branches to `master` only and protect changes to that branch.
   Store `WASM_S3CMD_CFG` **only as an environment secret**, not a repository
   or organization secret. Otherwise same-repository PR workflows could access
   the S3 credentials. The s3cmd configuration must use Exoscale SOS
   `sos-ch-dk-2.exo.io` and an account restricted to listing, reading, writing,
   deleting and setting public ACLs only under `qfieldapks/wasm/`. Verify that
   the provider can enforce these restrictions before creating the credentials.
2. Configure DNS, HTTPS and the external proxy separately. Map
   `https://wasm.qfield.org/<path>` to
   `https://sos-ch-dk-2.exo.io/qfieldapks/wasm/<path>`, forwarding the upstream
   host expected by SOS. Return `Cross-Origin-Opener-Policy: same-origin` and
   `Cross-Origin-Embedder-Policy: require-corp`, including on HTML and worker
   responses. Rewrite directory URLs to their `index.html` objects if those
   URLs are desired. Traefik is not configured by this repository.
3. Verify in a browser that `crossOriginIsolated` is true and QField starts.
   COEP may block external resources that do not permit cross-origin loading.

`/index.html` redirects to the latest stable GitHub release;
`/releases/vX.Y.Z/index.html` points to a specific release; and
`/pr/<number>/index.html` points to a same-repository PR preview. The
corresponding files live in immutable run-specific `builds/` directories.
Redirects preserve query strings and fragments. Publish HTML pointers with
`no-cache`; versioned build files are cacheable for one year.

All paths share one browser origin and can access each other's storage and
service workers. Only publish builds trusted with that access, and do not host
other security-sensitive applications on the same origin. The public SOS URLs
do not have the proxy's isolation headers and are not the application URLs.

Only successful PR and published-release builds are published. PR head and run
freshness are checked before promotion. The PR prefix is removed on close for
PRs targeting `master`; a daily sweep also removes closed previews targeting
other branches. The `pull_request_target` trigger is restricted to `master` so
that a PR cannot run a modified publisher workflow from an untrusted base.
The deployment queue serializes publication and cleanup. A failed publishing
workflow must be investigated and rerun; an old preview can remain visible
until its replacement succeeds. Versioned releases are excluded from the
general 120-day S3 cleanup; establish a separate storage retention policy if
needed. Release events that occurred before this workflow was installed are not
backfilled automatically.
