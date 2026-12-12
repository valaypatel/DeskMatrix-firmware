#!/usr/bin/env bash
# PreToolUse hook (Bash): block `git push` that targets main, either
# explicitly (main, HEAD:main, +main, refs/heads/main, origin main) or by a
# bare push while the current branch is main. Reads the hook JSON on stdin.
# POSIX tools only, so it runs unchanged on macOS and Linux.
# Exit 2 = block (message on stderr); exit 0 = allow.
input=$(cat)

cmd=$(printf '%s' "$input" | tr -d '\n' |
  grep -Eo '"command"[[:space:]]*:[[:space:]]*"([^"\\]|\\.)*"' | head -n 1 |
  sed -E 's/^"command"[[:space:]]*:[[:space:]]*"//; s/"$//')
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
  named_other=0
  n=0
  cur=$(git rev-parse --abbrev-ref HEAD 2>/dev/null)
  for tok in $args; do
    # Strip backslashes and both quote characters.
    tok=$(printf '%s' "$tok" | tr -d '\\"'"'")
    case "$tok" in
      --all|--mirror) block ;;
      -*) continue ;;
    esac
    n=$((n + 1))
    # token 1 is the remote; later tokens are refspecs
    if [ "$n" -ge 2 ]; then
      ref=${tok#+}
      ref=${ref##*:}
      ref=${ref#refs/heads/}
      [ "$ref" = "HEAD" ] && ref=$cur
      [ "$ref" = "main" ] && block
      [ -n "$ref" ] && named_other=1
    fi
  done
  # Bare `git push` / `git push origin` pushes the current branch.
  if [ "$named_other" -eq 0 ] && [ "$cur" = "main" ]; then block; fi
done <<EOT
$segments
EOT
exit 0
