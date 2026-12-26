#!/bin/sh
# Prints the section of one version from the changelog.
#   notes.sh <version> <CHANGELOG.md>
set -eu
notes=$(awk -v version="$1" '
    /^## / { found = ($2 == version); next }
    found { print }
' "$2")
if [ -z "$notes" ]; then
    echo "notes.sh: no section \"## $1\" in $2" >&2
    exit 1
fi
printf '%s\n' "$notes"
