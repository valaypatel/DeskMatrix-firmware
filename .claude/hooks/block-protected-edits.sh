#!/usr/bin/env bash
# PreToolUse hook (Edit|Write|NotebookEdit): block edits to secrets.h,
# .env* files and anything under .github/. Reads the hook JSON on stdin.
# Uses only POSIX tools (sed, grep) so it runs unchanged on macOS and Linux.
# Exit 2 = block (message on stderr); exit 0 = allow.
input=$(cat)

# Pull the first "file_path" (or "notebook_path") string value out of the JSON.
path=$(printf '%s' "$input" | tr -d '\n' |
  sed -n 's/.*"\(file_path\|notebook_path\)"[[:space:]]*:[[:space:]]*"\(\([^"\\]\|\\.\)*\)".*/\2/p' | head -n 1)
path=$(printf '%s' "$path" | sed 's/\\\\/\//g; s/\\\//\//g')

[ -z "$path" ] && exit 0

base=${path##*/}
case "$base" in
  secrets.h|.env|.env.*|*.env)
    echo "Blocked: $path is a secrets file. Never create or edit secrets.h or .env files." >&2
    exit 2 ;;
esac
case "/$path" in
  */.github/*)
    echo "Blocked: $path is under .github/, which must not be edited by Claude." >&2
    exit 2 ;;
esac
exit 0
