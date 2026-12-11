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
  "${GIT}merge( |$)"
  "${GIT}rebase( |$)"
)

for pattern in "${DANGEROUS_PATTERNS[@]}"; do
  if echo "$COMMAND" | grep -qE "$pattern"; then
    echo "BLOCKED: '$COMMAND' matches dangerous pattern '$pattern'. The user has prevented you from doing this." >&2
    exit 2
  fi
done

if echo "$COMMAND" | grep -qE "${GIT}commit( |$)"; then
  # The branch is read before the command runs, so a switch in the same command does not count.
  if echo "$COMMAND" | grep -qE "${GIT}(switch|checkout)( |$)"; then
    echo "BLOCKED: '$COMMAND' switches a branch and commits in one command. Run the switch first, then commit in a separate command." >&2
    exit 2
  fi
  BRANCH=$(git -C "${CWD:-${CLAUDE_PROJECT_DIR:-.}}" branch --show-current 2>/dev/null)
  if [ "$BRANCH" != "autoresearch" ]; then
    echo "BLOCKED: '$COMMAND' commits on the branch '$BRANCH'. The user allows commits only on the branch 'autoresearch'." >&2
    exit 2
  fi
fi

exit 0
