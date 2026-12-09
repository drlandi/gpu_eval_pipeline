"""Runs on GitHub: judge the model's replies and write a Markdown report.

Usage: report.py <replies.json> <expected_run_id> <report.md>
"""

import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.append(str(Path(__file__).resolve().parent.parent / "judge"))

from judge import judge  # noqa: E402


def extract_code(reply: str) -> str:
    blocks = re.findall(r"```[A-Za-z]*[ \t]*\n(.*?)```", reply, re.DOTALL)
    return max(blocks, key=len) if blocks else reply


def norm_errors(source: Path) -> int:
    out = subprocess.run(["norminette", str(source)], capture_output=True,
                         text=True).stdout
    return sum(line.startswith("Error: ") and "INVALID_HEADER" not in line
               for line in out.splitlines())


def main() -> int:
    data = json.loads(Path(sys.argv[1]).read_text())
    if data["run_id"] != sys.argv[2]:
        print(f"Stale output: run {data['run_id']}, expected {sys.argv[2]}")
        return 1
    rows, passed, clean = [], 0, 0
    with tempfile.TemporaryDirectory() as tmp:
        for task, reply in data["replies"].items():
            source = Path(tmp) / f"{task}.c"
            source.write_text(extract_code(reply["text"]))
            status = judge(task, source)[0]
            errors = norm_errors(source)
            passed += status == "pass"
            clean += status == "pass" and errors == 0
            rows.append(f"| {task} | {status} | {errors} "
                        f"| {reply['seconds']} | {reply['tokens']} |")
    total = len(data["replies"])
    minutes = data["total_seconds"] / 60
    report = "\n".join([
        f"# {data['model']}",
        "",
        f"- Passed tests: **{passed}/{total}**",
        f"- Passed tests and Norm clean: **{clean}/{total}**",
        f"- Model load: {data['load_seconds']} s",
        f"- Script time on GPU session: {minutes:.1f} min",
        "- One attempt per task, greedy decoding",
        "",
        "| Task | Result | Norm errors | Seconds | Tokens |",
        "|---|---|---|---|---|",
        *rows,
        "",
    ])
    Path(sys.argv[3]).write_text(report)
    print(report)
    return 0


if __name__ == "__main__":
    sys.exit(main())
