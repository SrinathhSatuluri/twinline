#!/usr/bin/env python3
"""Fail if a sanitizer suppression entry is not justified by an issue link.

Policy (see etc/*sup.txt): every suppression line must sit directly under a
comment block that contains an issue URL. A blank line ends a block, so a
justification cannot be reused by entries further down the file.
"""
import pathlib
import re
import sys

ISSUE = re.compile(r"https?://\S+/(issues|pull)/\d+")


def check(path: pathlib.Path) -> list[str]:
    errors = []
    justified = False
    for number, raw in enumerate(path.read_text().splitlines(), start=1):
        line = raw.strip()
        if not line:
            justified = False
        elif line.startswith("#"):
            justified = justified or bool(ISSUE.search(line))
        elif not justified:
            errors.append(f"{path}:{number}: suppression without an issue link: {line}")
    return errors


def main(argv: list[str]) -> int:
    root = pathlib.Path(argv[1]) if len(argv) > 1 else pathlib.Path(__file__).resolve().parent.parent / "etc"
    files = sorted(root.glob("*sup.txt"))
    if not files:
        print(f"no suppression files under {root}", file=sys.stderr)
        return 2
    errors = [e for f in files for e in check(f)]
    for e in errors:
        print(e, file=sys.stderr)
    print(f"checked {len(files)} suppression file(s): {len(errors)} problem(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
