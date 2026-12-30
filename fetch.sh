#!/bin/sh
# Download and patch the pinned CPU SDK.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
. "$here/PINNED"
sdk="$here/sdk"
digest=$( (
  echo "$PHYSX_COMMIT"
  cat "$here"/patches/*.patch 2>/dev/null
) | shasum -a 256 | cut -d' ' -f1)
if [ -f "$sdk/.port-stamp" ] && [ "$(cat "$sdk/.port-stamp")" = "$digest" ]; then exit 0; fi
if [ -e "$sdk" ]; then echo "Move the existing sdk directory aside before fetching." >&2; exit 1; fi
mkdir -p "$sdk"
cd "$sdk"
git init -q
git remote add origin "$PHYSX_REPOSITORY"
git config core.sparseCheckout true
git sparse-checkout set --no-cone /physx/include /physx/source /physx/LICENSE.md /physx/CHANGELOG.md /physx/version.txt
git fetch -q --depth 1 --filter=blob:none origin "$PHYSX_COMMIT"
git checkout -q FETCH_HEAD
test "$(git rev-parse HEAD)" = "$PHYSX_COMMIT"
for p in "$here"/patches/*.patch; do
  [ -f "$p" ] || continue
  git apply --whitespace=nowarn "$p"
done
echo "$digest" >.port-stamp
