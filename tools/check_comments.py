"""Fail on a comment or a docstring in our code. The rule is in CODING_STANDARDS.md, "Code style".

uv run tools/check_comments.py [FILE ...]

Without a file, it checks the .py, .cpp and .sh files of solver/, experiments/, tools/ and .claude/hooks/ that git lists.
It prints FILE:LINE for each comment and each docstring, and its exit code is 1 if there is one.
"""
import ast
import io
import os
import re
import subprocess
import sys
import tokenize
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FOLDERS = ["solver", "experiments", "tools", ".claude/hooks"]
CPP = re.compile(
    r"""\b\d(?:'?[\w.])*|R"(?P<raw>[^()\\\s]*)\((?:.|\n)*?\)(?P=raw)"|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'"""
    r"""|(?P<comment>//[^\n]*|/\*(?:.|\n)*?\*/)"""
)
SHELL = re.compile(r"""\\.|'[^']*'|"(?:\\.|[^"\\])*"|(?P<comment>(?<!\S)#[^\n]*)""")


def comments(pattern, source):
    found = [m for m in pattern.finditer(source) if m["comment"]]
    return [m for m in found if not (m.start() == 0 and m["comment"].startswith("#!"))]


def python_lines(source):
    lines, packages = [], False
    for token in tokenize.generate_tokens(io.StringIO(source).readline):
        if token.type != tokenize.COMMENT:
            continue
        opens = token.string == "# /// script"
        if not (packages or opens or (token.start[0] == 1 and token.string.startswith("#!"))):
            lines.append(token.start[0])
        packages = opens or (packages and token.string != "# ///")
    tree = ast.parse(source)
    reads_doc = any(isinstance(node, ast.Name) and node.id == "__doc__" for node in ast.walk(tree))
    printed = tree.body[0] if tree.body and reads_doc else None
    return lines + [
        node.lineno
        for node in ast.walk(tree)
        if isinstance(node, ast.Expr)
        and isinstance(node.value, ast.Constant)
        and isinstance(node.value.value, str)
        and node is not printed
    ]


def lines_of(path):
    source = Path(path).read_text()
    if Path(path).suffix == ".py":
        return sorted(python_lines(source))
    pattern = CPP if Path(path).suffix == ".cpp" else SHELL
    return [source.count("\n", 0, m.start()) + 1 for m in comments(pattern, source)]


def main():
    if sys.argv[1:2] == ["--help"]:
        sys.exit(__doc__)
    listed = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", *FOLDERS],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split()
    files = sys.argv[1:] or [ROOT / name for name in listed if (ROOT / name).is_file()]
    found = [
        f"{os.path.relpath(path)}:{line}"
        for path in files
        if Path(path).suffix in (".py", ".cpp", ".sh")
        for line in lines_of(path)
    ]
    if found:
        print("\n".join(found))
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
