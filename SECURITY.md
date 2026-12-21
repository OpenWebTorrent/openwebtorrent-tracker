# Security policy

## Reporting a vulnerability

Please report vulnerabilities privately, not in a public issue or pull request.

Use GitHub's private vulnerability reporting: open the repository's
**Security** tab and click **Report a vulnerability**, or go directly to
<https://github.com/OpenWebTorrent/openwebtorrent-tracker/security/advisories/new>.
Only the maintainers can see the report.

Please include:

- the commit or release you tested,
- the request or message sequence that triggers the problem (a replay script
  is ideal),
- what happens (crash, hang, memory growth, wrong routing, data exposure) and
  how you observed it,
- any suggested fix.

We'll acknowledge the report, keep you updated in the advisory, and credit
you in the fix and the advisory unless you'd rather stay anonymous. Please
give us a chance to fix and deploy before you disclose publicly.

## Scope

- This repository's code: the tracker, its HTTP endpoints (`/stats.json`,
  `/status`, `/stats/*`, `/debug/*`) and the build and Docker files.
- The hosted instance at `tracker.openwebtorrent.com`. Please don't run load
  or denial-of-service tests against it; a local build reproduces the same
  code paths.

Out of scope: problems in WebTorrent clients, and attacks that need more
traffic than one host can send (those are handled at the network level).

## Supported versions

Only the latest
[release](https://github.com/OpenWebTorrent/openwebtorrent-tracker/releases)
and `master` get fixes; older releases are not patched. Fixes go to `master`
first and are deployed to the hosted instance from there, then ship in the
next release, so please test against the latest `master`
(`openwebtorrent-tracker --version` prints the release or commit a binary
was built from).
