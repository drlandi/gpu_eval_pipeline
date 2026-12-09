"""Compile one C submission against a task's tests and score it.

The submission runs in the same process as the tests, so it could try to
print a fake SCORE line or exit early with success. To block that, it is
compiled on its own first and its symbols are checked: it may only call
the library functions in ALLOWED_CALLS and may only export the functions
declared in the task header. This is an anti-cheating check, not a sandbox.
"""

import re
import subprocess
import tempfile
from pathlib import Path

TASKS = Path(__file__).resolve().parent / "tasks"
FLAGS = ["-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined"]
ALLOWED_CALLS = {
    "malloc", "calloc", "realloc", "free",
    "memcpy", "memmove", "memset", "memcmp", "memchr",
    "strlen", "strcmp", "strncmp", "strchr", "strrchr", "strstr",
    "strcpy", "strncpy", "strdup", "snprintf", "sprintf",
    "strtol", "strtoul", "atoi",
    "isspace", "isdigit", "isalpha", "isalnum", "tolower", "toupper",
    "__ctype_b_loc", "__ctype_tolower_loc", "__ctype_toupper_loc",
    "__errno_location", "__stack_chk_fail", "_GLOBAL_OFFSET_TABLE_",
}
SANITIZER_PREFIXES = ("__asan_", "__ubsan_")
SANITIZER_MARKS = ("ERROR: AddressSanitizer", "ERROR: LeakSanitizer",
                   "runtime error:")


def task_names() -> list[str]:
    return sorted(p.name for p in TASKS.iterdir() if p.name != "_common")


def run(command: list[str], timeout: int) -> tuple[int, str]:
    done = subprocess.run(command, capture_output=True, text=True,
                          errors="replace", timeout=timeout)
    return done.returncode, done.stdout + done.stderr


def forbidden_symbols(obj: Path, header: str) -> list[str]:
    declared = set(re.findall(r"\b(\w+)\s*\(", header))
    bad = []
    for line in run(["nm", "-g", str(obj)], 30)[1].splitlines():
        kind, name = line.split()[-2:]
        if name.startswith(SANITIZER_PREFIXES):
            continue
        if kind == "U" and name not in ALLOWED_CALLS | declared:
            bad.append(f"calls {name}")
        elif kind != "U" and name not in declared:
            bad.append(f"exports {name}")
    return bad


def judge(task: str, source: Path, timeout: int = 5) -> tuple[str, str]:
    """Return (status, detail). Only the status "pass" counts as solved."""
    folder = TASKS / task
    include = [f"-I{folder}", f"-I{TASKS / '_common'}"]
    flags_file = folder / "judge_flags.txt"
    link = flags_file.read_text().split() if flags_file.exists() else []
    if re.search(r"\b(asm|__asm|__asm__)\b", source.read_text()):
        return "forbidden", "inline assembly"
    with tempfile.TemporaryDirectory() as tmp:
        obj, binary = Path(tmp) / "submission.o", Path(tmp) / "judge_bin"
        code, out = run(["cc", *FLAGS, *include, "-c", str(source),
                         "-o", str(obj)], 120)
        if code != 0:
            return "no_compile", out[:500]
        bad = forbidden_symbols(obj, (folder / f"{task}.h").read_text())
        if bad:
            return "forbidden", ", ".join(bad)
        code, out = run(["cc", *FLAGS, *include, str(obj),
                         str(folder / f"test_{task}.c"), "-o", str(binary),
                         *link], 120)
        if code != 0:
            return "no_compile", out[:500]
        try:
            code, out = run([str(binary)], timeout)
        except subprocess.TimeoutExpired:
            return "timeout", f"no answer after {timeout}s"
    if any(mark in out for mark in SANITIZER_MARKS):
        return "sanitizer", out[-500:]
    score = re.search(r"^SCORE (\d+)/(\d+)$", out, re.MULTILINE)
    if code == 0 and score and score[1] == score[2]:
        return "pass", score[0]
    return "fail", out[-500:]
