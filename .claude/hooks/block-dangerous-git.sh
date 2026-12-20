#!/bin/bash

INPUT=$(cat)
COMMAND=$(echo "$INPUT" | jq -r '.tool_input.command')
CWD=$(echo "$INPUT" | jq -r '.cwd // empty')

GIT='git +(-[cC] +[^ ]+ +)*'

DANGEROUS_PATTERNS=(
  "git push"
  "git reset --hard"
  "git clean -fd"
  "git clean -f"
  "git branch -D"
  "git checkout \."
  "git restore \."
  "push --force"
  "reset --hard"
  "${GIT}push( |$)"
  "${GIT}merge( |$)"
  "${GIT}rebase( |$)"
)

for pattern in "${DANGEROUS_PATTERNS[@]}"; do
  if echo "$COMMAND" | grep -qE "$pattern"; then
    echo "BLOCKED: '$COMMAND' matches dangerous pattern '$pattern'. The user has prevented you from doing this." >&2
    exit 2
  fi
done

if echo "$COMMAND" | grep -qE '(^|[;&|(]) *python3?( |$)'; then
  echo "BLOCKED: '$COMMAND' runs Python without 'uv run'. CLAUDE.md: run Python through 'uv run'." >&2
  exit 2
fi

if echo "$COMMAND" | grep -qE "${GIT}commit( |$)"; then
  if echo "$COMMAND" | grep -qE "${GIT}(switch|checkout)( |$)"; then
    echo "BLOCKED: '$COMMAND' switches a branch and commits in one command. Run the switch first, then commit in a separate command." >&2
    exit 2
  fi
  BRANCH=$(git -C "${CWD:-${CLAUDE_PROJECT_DIR:-.}}" branch --show-current 2>/dev/null)
  if [ "$BRANCH" != "autoresearch" ]; then
    echo "BLOCKED: '$COMMAND' commits on the branch '$BRANCH'. The user allows commits only on the branch 'autoresearch'." >&2
    exit 2
  fi
  if ! FOUND=$(cd "$(dirname "$0")/../.." && uv run tools/check_comments.py 2>&1); then
    echo "BLOCKED: CODING_STANDARDS.md allows no comment and no docstring. Remove these: $(echo "$FOUND" | tr '\n' ' ')" >&2
    exit 2
  fi
fi

exit 0
