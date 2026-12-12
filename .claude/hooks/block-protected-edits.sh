#!/usr/bin/env bash
# PreToolUse hook (Edit|Write|NotebookEdit): block edits to secrets.h,
# .env* files and anything under .github/. Reads the hook JSON on stdin.
# Uses only POSIX tools (sed, grep) so it runs unchanged on macOS and Linux.
# Exit 2 = block (message on stderr); exit 0 = allow.
input=$(cat)

# Take the FIRST "file_path"/"notebook_path" value (later ones may sit inside
# file content). sed -E / grep -E work on both macOS (BSD) and GNU.
path=$(printf '%s' "$input" | tr -d '\n' |
  grep -Eo '"(file_path|notebook_path)"[[:space:]]*:[[:space:]]*"([^"\\]|\\.)*"' | head -n 1 |
  sed -E 's/^"[a-z_]+"[[:space:]]*:[[:space:]]*"//; s/"$//')
path=$(printf '%s' "$path" | sed 's/\\\\/\//g; s/\\\//\//g')

[ -z "$path" ] && exit 0

# Compare in lower case: macOS file systems usually ignore case.
lower=$(printf '%s' "$path" | tr '[:upper:]' '[:lower:]')
base=${lower##*/}
case "$base" in
  *.example) ;; # templates such as .env.example hold no secrets
  secrets.h|.env|.env.*|*.env)
    echo "Blocked: $path is a secrets file. Never create or edit secrets.h or .env files." >&2
    exit 2 ;;
esac
case "/$lower" in
  */.github/*)
    echo "Blocked: $path is under .github/, which must not be edited by Claude." >&2
    exit 2 ;;
esac
exit 0
