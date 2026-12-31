---
name: prioritize-master-ci
description: Put azerothcore-wotlk's master CI first in the org's runner queue, then re-run the cancelled runs, AC members first. Invoke manually only.
disable-model-invocation: true
type: flow
metadata:
  version: "1.0"
---

# Prioritize master CI

All AzerothCore repos share one runner pool. The bundled script cancels competing PR and module
builds org-wide until master's jobs have started, then re-runs them.

Needs `bash` (Git Bash on Windows) and `gh`, logged in as an active AC member with write access; the
script checks this.

## Steps

`<script>` is `bash scripts/prioritize-master-ci.sh`, relative to this file.

1. `<script> plan` changes nothing. No master job waiting → say so and stop, unless the user asked for
   `--wait-e2e` and it lists builds whose e2e jobs do not exist yet.
2. Show the user the counts and ask for a yes: this stops other people's CI.
3. `<script> run` in the background: it can take an hour. Options, only when the user asks:
   - `--me-first`: the user's own PRs before other members'.
   - `--wait-e2e`: also wait for master's e2e jobs. They queue only after a master build passes, so
     by default they land behind the re-run PRs.
   - `--timeout <minutes>`: re-run after this long even if master still waits.
4. On `NOT FINISHED`, `FAILED to re-run` or a killed script: `<script> requeue <dir>`, with the folder
   printed as "Record of this run"; safe to repeat, with `--me-first` if the user asked for it. A run
   still listed as `NOT RE-RUN YET` after a second `requeue` is stuck: stop and give the user its link.
   Done when every cancelled run is re-run or listed with the reason it was not; never leave runs
   cancelled without telling the user which.
5. Report the counts per group, every run the script lists by link and why, and that merging to master
   before its builds finish cancels them again.

Never cancel or re-run anything by hand: the script re-runs only what it recorded, and leaves alone
what others cancelled or restarted.
