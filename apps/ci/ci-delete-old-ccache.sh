#!/usr/bin/env bash

# Deletes the older caches of a job once its new one is saved.
# CACHE_KEY is the key of the new one and has to end in -RUN_ID.

# the newest cache always has to stay, so only delete ones older than the new one,
# and nothing at all if that isn't listed (saving can fail without an error)
old_ids="$(gh cache list -R "$GITHUB_REPOSITORY" --ref "$GITHUB_REF" --key "${CACHE_KEY%-*}-" \
  --limit 100 --json id,key,createdAt --jq '
    (map(select(.key == $ENV.CACHE_KEY)) | first) as $new
    | if $new then .[] | select(.createdAt < $new.createdAt) | .id else empty end')" \
  || echo "::warning::Could not list the old caches"

for id in $old_ids; do
  gh cache delete "$id" -R "$GITHUB_REPOSITORY" || echo "::warning::Could not delete cache $id"
done
exit 0
