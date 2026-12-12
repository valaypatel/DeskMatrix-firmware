#!/usr/bin/env bash
# PreToolUse hook (Bash): block `git push` that targets main, either
# explicitly (main, HEAD:main, +main, refs/heads/main, origin main) or by a
# bare push while the current branch is main. Reads the hook JSON on stdin.
# POSIX tools only, so it runs unchanged on macOS and Linux.
# Exit 2 = block (message on stderr); exit 0 = allow.
input=$(cat)

cmd=$(printf '%s' "$input" | tr -d '\n' |
  sed -n 's/.*"command"[[:space:]]*:[[:space:]]*"\(\([^"\\]\|\\.\)*\)".*/\1/p' | head -n 1)
[ -z "$cmd" ] && exit 0

# Split on ; & | and literal \n so each simple command is checked on its own.
segments=$(printf '%s' "$cmd" | sed 's/\\n/\
/g; s/[;&|]/\
/g')

block() {
  echo "Blocked: pushing to main is not allowed. Push a feature branch (e.g. auto/issue-N) instead." >&2
  exit 2
}

while IFS= read -r seg; do
  printf '%s' "$seg" | grep -Eq '(^|[[:space:]])git([[:space:]]+-[^[:space:]]+([[:space:]]+[^-[:space:]][^[:space:]]*)?)*[[:space:]]+push([[:space:]]|$)' || continue
  args=$(printf '%s' "$seg" | sed 's/.*[[:space:]]push//')
  explicit_ref=0
  n=0
  for tok in $args; do
    tok=${tok//\\\"/}
    case "$tok" in
      -*) continue ;;
    esac
    n=$((n + 1))
    # token 1 is the remote; later tokens are refspecs
    if [ "$n" -ge 2 ]; then
      explicit_ref=1
      ref=${tok#+}
      ref=${ref##*:}
      ref=${ref#refs/heads/}
      [ "$ref" = "main" ] && block
    fi
  done
  # Bare `git push` / `git push origin`: pushes the current branch (or the
  # upstream's). Block it when we are on main.
  if [ "$explicit_ref" -eq 0 ]; then
    cur=$(git rev-parse --abbrev-ref HEAD 2>/dev/null)
    [ "$cur" = "main" ] && block
  fi
done <<EOT
$segments
EOT
exit 0
