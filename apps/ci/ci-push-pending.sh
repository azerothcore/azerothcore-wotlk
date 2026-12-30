#!/usr/bin/env bash

# Pushes the import commit made by the import-pending workflow.
#
# Usage: BRANCH=master PUSH_TOKEN=... ci-push-pending.sh
#
# When the branch moves in the meantime, the commit is put on top of it and
# pushed again. That is only done while the newer commits leave the imported
# files alone; otherwise the run for those newer commits has to import them.

set -euo pipefail

ATTEMPTS=5

function push() {
    # git asks the helper for the login, so it is never part of the URL or the config
    # shellcheck disable=SC2016
    GIT_TERMINAL_PROMPT=0 git \
        -c credential.helper= \
        -c credential.helper='!f() { echo username=x-access-token; echo "password=$PUSH_TOKEN"; }; f' \
        push origin "HEAD:refs/heads/$BRANCH"
}

function is_pushed() {
    [[ "$(git rev-list --count "origin/$BRANCH..HEAD")" -eq 0 ]]
}

if is_pushed; then
    echo "Nothing to push"
    exit 0
fi

# Without renames, so that both the old and the new path of a file are listed
mapfile -d '' -t FILES < <(git diff -z --name-only --no-renames "origin/$BRANCH" HEAD)

for ((attempt = 1; attempt <= ATTEMPTS; attempt++)); do
    if push; then
        exit 0
    fi

    echo "Push $attempt of $ATTEMPTS failed"
    sleep "${RETRY_DELAY:-5}"

    BASE="$(git merge-base "origin/$BRANCH" HEAD)"
    git fetch origin "$BRANCH"

    # The push can arrive although its answer got lost
    if is_pushed; then
        exit 0
    fi

    if ! git --literal-pathspecs diff --quiet --no-renames "$BASE" "origin/$BRANCH" -- "${FILES[@]}"; then
        echo "Newer commits change the same files, the run they start imports what is left"
        exit 1
    fi

    git -c merge.renames=false rebase "origin/$BRANCH"
done

echo "Could not push the import commit"
exit 1
