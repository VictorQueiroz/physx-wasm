#!/bin/sh
set -eu
consumer=$(mktemp -d)
trap 'rm -rf "$consumer"' EXIT
archive=$(npm pack --silent --pack-destination "$consumer")
cp test.mjs "$consumer/"
cd "$consumer"
npm install --ignore-scripts --no-audit --no-fund --offline "./$archive"
node test.mjs
