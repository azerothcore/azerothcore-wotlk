#!/usr/bin/env bash
# Puts the CI of azerothcore-wotlk's master first in the runner queue shared by the whole org:
# cancels competing PR and module builds until master's jobs have started, then re-runs them,
# AC members first. Needs only bash and an authenticated gh. See usage() below.

set -uo pipefail

ORG=azerothcore
MAIN=$ORG/azerothcore-wotlk
# Jobs that GitHub creates only after an earlier job of the same run passed: "workflow:job name prefix".
# Until they exist they are in no queue, so re-run PRs get ahead of them unless --wait-e2e is given.
FOLLOW_UP='nopch-build:e2e'
POLL=${POLL:-60}
# How long to wait for cancelled runs to stop. Their cleanup steps still run, so it can take minutes.
SETTLE=${SETTLE:-300}
STATE_ROOT=${XDG_STATE_HOME:-$HOME/.local/state}/ac-master-ci

usage() {
  cat <<'USAGE'
Usage: prioritize-master-ci.sh <command> [options]

  plan               Show what would be cancelled. Changes nothing.
  run                Cancel, wait for master's jobs to start, then re-run what was cancelled.
  requeue <dir>      Only the re-run step, for a "run" that was interrupted.

Options for "run" and "requeue":
  --me-first         Re-run your own PRs before those of the other AC members.
Options for "run":
  --wait-e2e         Also wait for the e2e jobs, which join the queue only after a master build passed.
  --timeout <min>    Re-run the cancelled runs after this long even if master still waits (default 60).

Never cancelled: master of azerothcore-wotlk, labeler and cleanup jobs, deploys, releases, and
scheduled or manually started runs.
USAGE
}

say() { printf '%s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
count() { awk 'END { print NR }' "$1"; }

# GET with retries: one network error must not read as "nothing is waiting"
get() {
  local try out
  for try in 1 2 3; do
    if out=$(gh api "$@" 2>/dev/null); then
      [ -z "$out" ] || printf '%s\n' "$out"
      return 0
    fi
    sleep "$try"
  done
  return 1
}

# Run a function in parallel, once per line of a file. xargs exits non-zero if any call failed.
each() {
  local jobs=$1 fn=$2 file=$3
  [ -s "$file" ] || return 0
  xargs -P "$jobs" -L 1 bash -c "$fn"' "$@"' _ < "$file"
}

# Columns: 1 repo, 2 id, 3 status, 4 event, 5 branch, 6 sha, 7 head owner, 8 actor, 9 created, 10 attempt, 11 name.
# Re-runs are refused 30 days after a run was created, so older runs are left out.
RUN_COLUMNS='[.repository.full_name, .id, .status, .event, (.head_branch // "-"), .head_sha,
  (.head_repository.owner.login // "-"), (.actor.login // "-"), .created_at, .run_attempt, .name] | @tsv'
# A jq filter, always passed quoted: the quotes inside it are meant literally
# shellcheck disable=SC2089
ACTIVE_RUNS=".workflow_runs[] | select(.status != \"completed\")
  | select((.created_at | fromdateiso8601) > now - 2505600) | $RUN_COLUMNS"

list_repo() {
  local status page
  if [ "$1" != "$MAIN" ]; then
    # One request shows all recent runs of most repos. Only a repo with more of them is asked per status:
    # GitHub returns at most 1000 results for a search, and those must not be all finished runs.
    page=$(get "repos/$1/actions/runs?created=%3E%3D$SINCE&per_page=100" --jq ".total_count, ($ACTIVE_RUNS)") || return 1
    if [ "${page%%$'\n'*}" -le 100 ]; then
      tail -n +2 <<< "$page"
      return 0
    fi
  fi
  for status in queued in_progress pending; do
    get --paginate "repos/$1/actions/runs?status=$status&per_page=100" --jq "$ACTIVE_RUNS" || return 1
  done
}

# Competing runs: PR builds of every repo, and the builds of the modules
competing() {
  awk -F'\t' -v main="$MAIN" -v mod="$ORG/mod-" \
    '$4 == "pull_request" || ($4 == "push" && $1 != main && index($1, mod) == 1)' "$1"
}

job_states() {
  get --paginate "repos/$1/actions/runs/$2/jobs?per_page=100" \
    --jq ".jobs[] | [\"$2\", .status, .started_at, .name] | @tsv"
}

# Prints "<jobs waiting> <runs whose follow-up jobs do not exist yet>"
master_state() {
  local status
  for status in queued in_progress pending; do
    get --paginate "repos/$MAIN/actions/runs?status=$status&branch=master&event=push&per_page=100" \
      --jq "$ACTIVE_RUNS" || return 1
  done | sort -u | awk -F'\t' '!seen[$1, $2]++' > "$DIR/master.tsv" || return 1
  awk -F'\t' '{ print $1, $2 }' "$DIR/master.tsv" > "$DIR/master.ids"
  each 8 job_states "$DIR/master.ids" > "$DIR/master.jobs" || return 1
  awk -F'\t' -v follow="$FOLLOW_UP" '
    BEGIN { split(follow, f, ":") }
    FILENAME == ARGV[1] {
      seen[$1] = 1
      if ($2 != "in_progress" && $2 != "completed") waiting++
      if (index($4, f[2]) == 1) has[$1] = 1
      next
    }
    !($2 in seen) { waiting++ }
    $11 == f[1] && !($2 in has) { missing++ }
    END { print waiting + 0, missing + 0 }' "$DIR/master.jobs" "$DIR/master.tsv"
}

# Remember a run and its attempt before it is cancelled: GitHub may cancel it even if its answer never
# arrives. Only a clear refusal (HTTP 4xx) of the first try means that the attempt was left alone.
cancel_one() {
  local err kind=refused run="$1"$'\t'"$2"$'\t'"$3"
  if grep -qxF "$run" "$DIR/cancelled.ids"; then kind=repeated; fi
  printf '%s\n' "$run" >> "$DIR/cancelled.ids"
  if err=$(gh api -X POST "repos/$1/actions/runs/$2/cancel" 2>&1 >/dev/null); then
    printf '%s\n' "$run" >> "$DIR/accepted.ids"
  elif [[ $err == *"HTTP 4"* ]]; then
    printf '%s\t%s\t%s\n' "$run" "$kind" "${err//[$'\t\r\n']/ }" >> "$DIR/cancel-failed.tsv"
  fi
}

# Prints "<newest job start> <repo> <id> <jobs running> <attempt>"
running_jobs() {
  job_states "$1" "$2" | awk -F'\t' -v repo="$1" -v id="$2" -v attempt="$3" '
    $2 == "in_progress" { n++; if ($3 > newest) newest = $3 }
    END { if (n) print newest, repo, id, n, attempt }'
}

# Prints "<repo> <id> <state>". GitHub calls a run queued while any of its jobs waits, also when others
# are already running. A run without jobs takes no place in the queue.
queued_state() {
  local jobs
  jobs=$(job_states "$1" "$2") || return 1
  awk -F'\t' -v run="$1 $2" '
    NF { n++; if ($2 == "in_progress") running++ }
    END { print run, (running ? "in_progress" : n ? "queued" : "empty") }' <<< "$jobs"
}

# Runs, not requests: the cancel of a run that does not stop is sent again and accepted again
count_accepted() { sort -u "$DIR/accepted.ids" | awk 'END { print NR }'; }

cancel_file() {
  local before after
  touch "$DIR/cancelled.ids" "$DIR/accepted.ids" "$DIR/cancel-failed.tsv"
  before=$(count_accepted)
  each 6 cancel_one "$1"
  after=$(count_accepted)
  CANCELLED=$((after - before))
}

refresh_active() {
  each 16 list_repo "$1" > "$DIR/active.new"
  local rc=$?
  # A run that starts during the scan is listed as queued and as running: keep the running one, it sorts first
  sort -u "$DIR/active.new" | awk -F'\t' '!seen[$1, $2]++' > "$DIR/active.tsv"
  competing "$DIR/active.tsv" > "$DIR/competing.tsv"
  # Skip what GitHub refused before
  touch "$DIR/cancel-failed.tsv"
  awk -F'\t' 'FILENAME == ARGV[1] { bad[$1, $2, $3] = 1; next } !(($1, $2, $10) in bad)' \
    "$DIR/cancel-failed.tsv" "$DIR/competing.tsv" > "$DIR/candidates.tsv"
  # Look into the queued ones. If that fails, treat the run as running: those are stopped last.
  awk -F'\t' '$3 != "in_progress" { print $1, $2 }' "$DIR/candidates.tsv" > "$DIR/queued"
  each 12 queued_state "$DIR/queued" > "$DIR/queued.state" || true
  awk -F'\t' -v OFS='\t' '
    FILENAME == ARGV[1] { split($0, f, " "); state[f[1], f[2]] = f[3]; next }
    $3 != "in_progress" { $3 = (($1, $2) in state) ? state[$1, $2] : "in_progress" }
    $3 != "empty"' "$DIR/queued.state" "$DIR/candidates.tsv" > "$DIR/todo.tsv"
  return $rc
}

preflight() {
  command -v gh > /dev/null || die "gh is not installed: https://cli.github.com"
  ME=$(get user --jq .login) || die "gh is not logged in, run: gh auth login"
  SINCE=$(get rate_limit --jq 'now - 2505600 | strftime("%Y-%m-%d")') || die "GitHub did not answer"
  export SINCE
  [ "$(get "user/memberships/orgs/$ORG" --jq .state)" = active ] \
    || die "$ME is no active member of $ORG, or the token misses a scope, run: gh auth refresh -s read:org"
  [ "$(get "repos/$MAIN" --jq .permissions.push)" = true ] || die "$ME has no write access to $MAIN"
  get --paginate "orgs/$ORG/members?per_page=100" --jq '.[].login' > "$DIR/members" \
    && [ -s "$DIR/members" ] || die "cannot read the member list of $ORG"
}

scan() {
  say "Looking for active runs in all repos of $ORG..."
  get --paginate "orgs/$ORG/repos?per_page=100" --jq '.[] | select(.archived == false) | .full_name' > "$DIR/repos" \
    || die "cannot list the repos of $ORG"
  refresh_active "$DIR/repos" || say "WARNING: some repos could not be read, their runs stay as they are"
  # Later passes only look at the main repo and the repos that had something active
  { say "$MAIN"; awk -F'\t' '{ print $1 }' "$DIR/active.tsv"; } | sort -u > "$DIR/busy"
}

show_plan() {
  say "master: $WAITING job(s) waiting, $MISSING build(s) whose e2e jobs do not exist yet"
  say "Competing runs:"
  awk -F'\t' -v main="$MAIN" '{ print "  " ($1 == main ? "azerothcore-wotlk" : "other repos") ", " $3 }' \
    "$DIR/todo.tsv" | sort | uniq -c
  say "Left alone:"
  awk -F'\t' 'FILENAME == ARGV[1] { c[$1, $2] = 1; next } !(($1, $2) in c) { print "  " $1 ", " $4 ", " $11 }' \
    "$DIR/todo.tsv" "$DIR/active.tsv" | sort | uniq -c
}

# Cancel in two steps. Queued runs lose no work, so all of them go at once. If master still waits a
# while later, stop running builds too, newest first and only as many as there are jobs waiting.
free_runners() {
  awk -F'\t' '$3 != "in_progress" { print $1, $2, $10 }' "$DIR/todo.tsv" > "$DIR/batch"
  if [ -s "$DIR/batch" ]; then
    cancel_file "$DIR/batch"
    if [ "$CANCELLED" -gt 0 ]; then
      say "  cancelled $CANCELLED queued run(s)"
      return 0
    fi
  fi
  # Runners need some time to stop, so do not cancel more before the last batch had an effect
  [ $((SECONDS - LAST_STOP)) -ge 60 ] || return 0
  awk -F'\t' '$3 == "in_progress" { print $1, $2, $10 }' "$DIR/todo.tsv" > "$DIR/running"
  each 8 running_jobs "$DIR/running" | sort -r \
    | awk -v need="$WAITING" 'got < need { print $2, $3, $5; got += $4 }' > "$DIR/batch"
  if [ -s "$DIR/batch" ]; then
    cancel_file "$DIR/batch"
    LAST_STOP=$SECONDS
    say "  stopped $CANCELLED running build(s), the ones that started last"
  fi
}

wait_for_master() {
  local state
  LAST_STOP=-60
  while :; do
    if state=$(master_state); then
      read -r WAITING MISSING <<< "$state"
      say "$(date +%H:%M:%S) master: $WAITING job(s) waiting, $MISSING build(s) whose e2e jobs do not exist yet"
      if [ "$WAITING" -eq 0 ]; then
        [ "$MISSING" -eq 0 ] || [ "$FOLLOW" = 0 ] && return 0
      else
        refresh_active "$DIR/busy"
        free_runners
      fi
    else
      say "$(date +%H:%M:%S) GitHub did not answer, trying again"
    fi
    if [ "$SECONDS" -ge "$LIMIT" ]; then
      say "WARNING: master still waits after the time limit, re-running the cancelled runs anyway"
      return 0
    fi
    sleep "$POLL"
  done
}

# Prints the run as it is now, once the cancelled attempt stopped or the time for that is up. The last
# column counts newer runs of the same workflow and commit: a re-run would cancel those.
settled() {
  local line newer
  while :; do
    line=$(get "repos/$1/actions/runs/$2" --jq "[.status, (.conclusion // \"-\"), $RUN_COLUMNS_ARRAY] | flatten | @tsv") || return 1
    case $line in completed*) break ;; esac
    [ "$(cut -f 12 <<< "$line")" = "$3" ] || break
    [ "$(date +%s)" -lt "$SETTLE_UNTIL" ] || break
    sleep 5
  done
  newer=$(get "repos/$1/actions/runs?head_sha=$(cut -f 8 <<< "$line")&per_page=100" --jq "
    (.workflow_runs | map(select(.id == $2))[0]) as \$run | [.workflow_runs[] | select(.id > $2
      and .workflow_id == \$run.workflow_id and .event == \$run.event and .head_branch == \$run.head_branch
      and .head_repository.id == \$run.head_repository.id and .conclusion != \"skipped\")] | length") || return 1
  printf '%s\t%s\n' "$line" "$newer"
}
RUN_COLUMNS_ARRAY=${RUN_COLUMNS% | @tsv}

open_prs() {
  get --paginate "repos/$1/pulls?state=open&per_page=100" \
    --jq '.[] | [.base.repo.full_name, .head.ref, (.head.repo.owner.login // "-"), .head.sha, .user.login] | @tsv'
}

rerun_one() {
  local err
  # Only the cancelled and failed jobs: those that passed are kept
  if err=$(gh api -X POST "repos/$1/actions/runs/$2/rerun-failed-jobs" 2>&1 >/dev/null); then
    printf '%s\t%s\n' "$1" "$2" >> "$DIR/requeued.ids"
  else
    printf '%s\t%s\t%s\n' "$1" "$2" "$err" >> "$DIR/requeue-failed.tsv"
  fi
}

requeue() {
  local group before after
  [ -s "$DIR/cancelled.ids" ] || { say "Nothing was cancelled, so there is nothing to re-run."; DONE=1; return 0; }
  touch "$DIR/requeued.ids" "$DIR/cancel-failed.tsv"; : > "$DIR/requeue-failed.tsv"
  awk -F'\t' '
    FILENAME == ARGV[1] { done[$1, $2] = 1; next }
    FILENAME == ARGV[2] { if ($4 == "refused") left[$1, $2, $3] = 1; next }
    !(($1, $2) in done) && !(($1, $2, $3) in left) && $3 > last[$1, $2] { last[$1, $2] = $3 }
    END { for (k in last) if (last[k]) { split(k, f, SUBSEP); print f[1], f[2], last[k] } }' \
    "$DIR/requeued.ids" "$DIR/cancel-failed.tsv" "$DIR/cancelled.ids" > "$DIR/open.ids"
  say "Checking $(count "$DIR/open.ids") cancelled run(s)..."
  export SETTLE_UNTIL=$(($(date +%s) + SETTLE))
  each 12 settled "$DIR/open.ids" > "$DIR/settled.tsv" \
    || say "WARNING: some runs could not be read, use \"requeue\" again for those"
  awk '{ print $1 }' "$DIR/open.ids" | sort -u > "$DIR/pr.repos"
  each 12 open_prs "$DIR/pr.repos" > "$DIR/prs.tsv" || die "cannot read the open PRs"

  # settled.tsv is the run columns shifted by 2: status and conclusion come first.
  # Output: group, created, repo, id, author / or "skip" or "active", reason, repo, id
  awk -F'\t' -v OFS='\t' -v me="$ME" -v mefirst="$ME_FIRST" '
    FILENAME == ARGV[1] { member[tolower($1)] = 1; next }
    FILENAME == ARGV[2] { k = $1 SUBSEP $2 SUBSEP $3; sha[k] = $4; author[k] = $5; next }
    FILENAME == ARGV[3] { split($0, f, " "); attempt[f[1], f[2]] = f[3]; next }
    {
      k = $3 SUBSEP $7 SUBSEP $9; who = $10
      if ($12 != attempt[$3, $4])           { print "skip", "restarted by someone since", $3, $4; next }
      if ($1 != "completed")                { print "active", $1, $3, $4; next }
      if ($2 != "cancelled")                { print "skip", "it ended as " $2, $3, $4; next }
      if ($14 > 0)                          { print "skip", "a newer run of the same commit exists", $3, $4; next }
      if ($6 == "pull_request") {
        if (!(k in sha))                  { print "skip", "PR is closed", $3, $4; next }
        if (sha[k] != $8)                 { print "skip", "PR has newer commits", $3, $4; next }
        who = author[k]
      }
      if (mefirst && who == me) g = 1; else g = (tolower(who) in member) ? 2 : 3
      print g, $11, $3, $4, who
    }' "$DIR/members" "$DIR/prs.tsv" "$DIR/open.ids" "$DIR/settled.tsv" | sort > "$DIR/order.tsv"

  for group in 1 2 3; do
    awk -F'\t' -v g="$group" '$1 == g { print $3, $4 }' "$DIR/order.tsv" > "$DIR/batch"
    [ -s "$DIR/batch" ] || continue
    before=$(count "$DIR/requeued.ids")
    each 4 rerun_one "$DIR/batch"
    after=$(count "$DIR/requeued.ids")
    case $group in 1) say "Your PRs: $((after - before)) re-run" ;; 2) say "AC members: $((after - before)) re-run" ;;
      3) say "Everyone else: $((after - before)) re-run" ;; esac
    awk -F'\t' -v g="$group" '$1 == g { print "  " $5 }' "$DIR/order.tsv" | sort | uniq -c
  done
  # Without an answer to the cancel, nobody can tell whether this script or someone else cancelled the run
  awk 'FILENAME == ARGV[1] { sure[$1, $2, $3] = 1; next }
    FILENAME == ARGV[2] { rerun[$1, $2] = 1; next }
    (($1, $2) in rerun) && !(($1, $2, $3) in sure) {
      print "Re-run, but GitHub never confirmed the cancel, so check it: https://github.com/" $1 "/actions/runs/" $2 }' \
    "$DIR/accepted.ids" "$DIR/requeued.ids" "$DIR/open.ids"
  awk -F'\t' '$1 == "skip" { print "Not re-run, " $2 ": https://github.com/" $3 "/actions/runs/" $4 }' "$DIR/order.tsv"
  awk -F'\t' '$4 == "refused" { print "Not cancelled, GitHub refused: https://github.com/" $1 "/actions/runs/" $2 " " $5 }' \
    "$DIR/cancel-failed.tsv"
  awk -F'\t' '$1 == "active" { print "NOT RE-RUN YET, still " $2 ": https://github.com/" $3 "/actions/runs/" $4 }' "$DIR/order.tsv"
  awk 'FILENAME == ARGV[1] { split($0, f, "\t"); read[f[3], f[4]] = 1; next }
    !(($1, $2) in read) { print "NOT RE-RUN YET, could not be read: https://github.com/" $1 "/actions/runs/" $2 }' \
    "$DIR/settled.tsv" "$DIR/open.ids"
  if [ -s "$DIR/requeue-failed.tsv" ]; then
    say "FAILED to re-run:"; cat "$DIR/requeue-failed.tsv"
    return 1
  fi
  [ "$(count "$DIR/settled.tsv")" -eq "$(count "$DIR/open.ids")" ] || return 1
  ! grep -q '^active' "$DIR/order.tsv" || return 1
  DONE=1
}

on_exit() {
  [ "$DONE" = 1 ] || [ ! -s "$DIR/cancelled.ids" ] && return
  say ""
  say "NOT FINISHED: cancelled runs still have to be re-run. Do that with:"
  if [ "$ME_FIRST" = 1 ]; then say "  bash \"$0\" requeue \"$DIR\" --me-first"; else say "  bash \"$0\" requeue \"$DIR\""; fi
}

COMMAND=${1:-}
[ $# -eq 0 ] || shift
case $COMMAND in
  plan | run) DIR=$STATE_ROOT/$(date +%Y%m%d-%H%M%S)-$$ ;;
  requeue)
    [ $# -gt 0 ] && [ -f "$1/todo.tsv" ] || die "requeue needs the folder that \"run\" printed"
    DIR=$1; shift ;;
  -h | --help | help) usage; exit 0 ;;
  *) usage >&2; exit 2 ;;
esac
ME_FIRST=0 FOLLOW=0 LIMIT=3600 DONE=0
while [ $# -gt 0 ]; do
  case $1 in
    --me-first) ME_FIRST=1 ;;
    --wait-e2e) FOLLOW=1 ;;
    --timeout)
      case ${2:-} in '' | *[!0-9]*) die "--timeout needs a number of minutes" ;; esac
      LIMIT=$((10#$2 * 60)); shift ;;
    *) die "unknown option: $1" ;;
  esac
  shift
done

mkdir -p "$DIR" || die "cannot create $DIR"
# shellcheck disable=SC2090
export DIR MAIN ACTIVE_RUNS RUN_COLUMNS_ARRAY
export -f get list_repo job_states queued_state cancel_one running_jobs settled open_prs rerun_one
preflight

case $COMMAND in
  requeue)
    trap on_exit EXIT
    trap 'exit 130' INT TERM
    requeue || exit 1 ;;
  *)
    STATE=$(master_state) || die "cannot read the runs of master"
    read -r WAITING MISSING <<< "$STATE"
    scan
    show_plan
    if [ "$COMMAND" = plan ]; then rm -rf "$DIR"; exit 0; fi
    if [ "$WAITING" -eq 0 ] && { [ "$MISSING" -eq 0 ] || [ "$FOLLOW" = 0 ]; }; then
      say "No job of master is waiting, so nothing was cancelled."
      rm -rf "$DIR"; exit 0
    fi
    say "Record of this run: $DIR"
    trap on_exit EXIT
    trap 'exit 130' INT TERM
    wait_for_master
    requeue || exit 1 ;;
esac
