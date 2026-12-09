"""Compare the GPU repeats with the laptop. Usage: report.py <summary> <id>"""

import json
import sys
from pathlib import Path


def main() -> int:
    data = json.loads(Path(sys.argv[1]).read_text())
    base = json.loads(
        (Path(__file__).parent / "laptop_baseline.json").read_text())
    if data["run_id"] != sys.argv[2]:
        print("Stale output from an earlier run")
        return 1
    lines = [
        "| Machine | Solved | Model hours |",
        "|---|---|---|",
        f"| Laptop (October) | {base['solved']}/{base['tasks_total']} "
        f"| {base['recorded_seconds'] / 3600:.2f} |",
    ]
    for r in data["repeats"]:
        lines.append(f"| T4 GPU, repeat {r['repeat']} | {r['solved']}/"
                     f"{r['tasks_total']} | {r['model_seconds'] / 3600:.2f} |")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
