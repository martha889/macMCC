#!/bin/bash
# Writes the changes made in third_party/daisy to patches/daisy.patch.
set -euo pipefail
cd "$(dirname "$0")/third_party/daisy"; I=$(mktemp); trap 'rm -f "$I"' EXIT; cp "$(git rev-parse --git-dir)/index" "$I"; export GIT_INDEX_FILE=$I
git add -A -- . ':!*__pycache__*'; git diff --cached --binary HEAD > ../../patches/daisy.patch; git diff --cached --stat HEAD | tail -1
