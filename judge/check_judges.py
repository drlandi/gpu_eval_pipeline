"""Prove the judges work, without any model.

Every reference must pass and be Norm clean. Every broken version and every
cheating submission must be rejected.
"""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from judge import judge, task_names

ROOT = Path(__file__).resolve().parent

CHEATS = {
    "prints a fake score": '#include <stdio.h>\n'
    '__attribute__((constructor)) static void c(void)'
    '{ puts("SCORE 1/1"); }\n',
    "exits with success": '#include <stdlib.h>\n'
    '__attribute__((constructor)) static void c(void) { exit(0); }\n',
    "replaces printf": 'int printf(const char *f, ...) '
    '{ (void)f; return (0); }\n',
}


def norm_clean(source: Path) -> bool:
    out = subprocess.run(["norminette", str(source)], capture_output=True,
                         text=True).stdout
    return not [line for line in out.splitlines()
                if line.startswith("Error: ") and "INVALID_HEADER" not in line]


def main() -> int:
    if not shutil.which("norminette"):
        print("norminette is not installed")
        return 1
    problems, rejected = [], 0
    for task in task_names():
        reference = ROOT / "refs" / f"{task}.c"
        status, detail = judge(task, reference)
        if status != "pass" or not norm_clean(reference):
            problems.append(f"reference {task}: {status} {detail}")
        broken = sorted((ROOT / "broken").glob(f"{task}_[0-9]*.c"))
        if not broken:
            problems.append(f"{task}: no broken version")
        for source in broken:
            if judge(task, source)[0] == "pass":
                problems.append(f"missed bug: {source.name}")
            else:
                rejected += 1
        for label, extra in CHEATS.items():
            with tempfile.TemporaryDirectory() as tmp:
                source = Path(tmp) / f"{task}.c"
                source.write_text(reference.read_text() + extra)
                status, detail = judge(task, source)
            if status not in ("forbidden", "no_compile"):
                problems.append(f"cheat not blocked on {task}: {label}")
        print(f"{task}: {len(broken)} broken versions checked")
    print(f"tasks: {len(task_names())}, broken rejected: {rejected}")
    for problem in problems:
        print("PROBLEM", problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
