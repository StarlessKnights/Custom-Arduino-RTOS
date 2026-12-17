#!/bin/sh
# Regenerate compile_commands.json for clangd, merging all PlatformIO envs.
set -eu
cd "$(dirname "$0")/.."

ENVS="uno_r4_wifi"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

for env in $ENVS; do
    pio run -e "$env" -t compiledb >/dev/null
    cp compile_commands.json "$TMP/$env.json"
done

jq -s 'add | unique_by(.file)' "$TMP"/*.json > compile_commands.json
echo "compile_commands.json: $(jq length compile_commands.json) entries from: $ENVS"
