#!/usr/bin/env bash

# Copies the ccache between a folder and the cache mount apps/docker/Dockerfile compiles with,
# or prints its stats.
# BuildKit keeps cache mounts inside the builder, where only a build can reach them.
# Don't add --no-cache to these builds, it gives them an empty cache mount.
#
# Usage: ci-docker-ccache.sh <inject|extract> <folder>
#        ci-docker-ccache.sh stats

set -euo pipefail

action="$1"
dir="${2:-}"

# has to be the same mount as in apps/docker/Dockerfile, the id defaults to the target
mount="type=cache,id=/ccache,target=/ccache,sharing=locked"

case "$action" in
  inject)
    mkdir -p "$dir"
    docker buildx build --progress plain -f - "$dir" <<EOF
FROM ubuntu:24.04
RUN --mount=type=bind,target=/from --mount=$mount cp -a /from/. /ccache/
EOF
    ;;
  extract)
    # Cancelling a job can leave buildx compiling in the background, and the
    # locked mount is only free once that build has stopped.
    pkill -TERM -x docker-buildx || true

    # exporting only adds files, so ones ccache has evicted would stay forever
    rm -rf "$dir"
    docker buildx build --progress plain --output "type=local,dest=$dir" - <<EOF
FROM ubuntu:24.04 AS extract
RUN --mount=$mount cp -a /ccache /out

FROM scratch
COPY --from=extract /out /
EOF
    ;;
  stats)
    out="$(mktemp -d)"
    docker buildx build --progress quiet --output "type=local,dest=$out" - <<EOF
FROM ubuntu:24.04 AS stats
RUN apt-get update && apt-get install -y --no-install-recommends ccache
RUN --mount=$mount CCACHE_DIR=/ccache ccache --show-stats > /stats.txt

FROM scratch
COPY --from=stats /stats.txt /
EOF
    cat "$out/stats.txt"
    ;;
  *)
    echo "Unknown action: $action" >&2
    exit 1
    ;;
esac
