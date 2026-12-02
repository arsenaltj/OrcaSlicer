#!/bin/sh
# Installed locally with the OrcaSlicer ai-commit-report skill.
repo=$(git rev-parse --show-toplevel) || exit 0
script="$repo/.agents/skills/ai-commit-report/scripts/commit_report.py"
[ -f "$script" ] || exit 0
commit=$(git rev-parse --verify HEAD) || exit 0
marker=$(git show -s --format='%(trailers:key=AI-Assisted,valueonly)' "$commit" --) || exit 0
printf '%s\n' "$marker" | grep -iqx 'yes' || exit 0

if [ "$OS" = "Windows_NT" ]; then
    python "$script" post-commit --commit "$commit"
else
    python3 "$script" post-commit --commit "$commit"
fi
if [ "$?" -ne 0 ]; then
    printf '%s\n' "AI commit report: use Python to run $script render --commit $commit" >&2
fi
exit 0
