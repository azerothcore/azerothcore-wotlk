#!/usr/bin/env bash

# Cancelling a job leaves make and ccache running in the background. Stop them,
# otherwise the ccache changes while it's being saved.
build_procs='g?make|ccache'

pkill -TERM -x "$build_procs"
for _ in {1..20}; do
  pgrep -x "$build_procs" > /dev/null || exit 0
  sleep 1
done
pkill -KILL -x "$build_procs"
exit 0
