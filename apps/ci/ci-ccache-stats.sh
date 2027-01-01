#!/usr/bin/env bash

# Usage: ci-ccache-stats.sh [extra ccache flags, e.g. -vv]

ccache -s "$@"

if [[ -f "${CCACHE_LOGFILE:-}" ]]; then
  echo
  echo "==== Cache results of this build ===="
  grep -o 'Result: .*' "$CCACHE_LOGFILE" | sort | uniq -c | sort -nr
fi

exit 0
