"""Compare the GPU repeats with the earlier results. Usage: report.py <summary> <id>"""

import json
import sys
from pathlib import Path


def main() -> int:
    data = json.loads(Path(sys.argv[1]).read_text())
    here = Path(__file__).parent
    base = json.loads((here / "laptop_baseline.json").read_text())
    if data["run_id"] != sys.argv[2]:
        print("Stale output from an earlier run")
        return 1
    lines = [
        "| Run | Solved | Model hours |",
        "|---|---|---|",
        f"| 3B, laptop (October) | {base['solved']}/{base['tasks_total']} "
        f"| {base['recorded_seconds'] / 3600:.2f} |",
    ]
    new = data["repeats"]
    if data["label"] != "3B":
        old = []
        for number in (3, 4):
            path = here / "results" / f"summary_actions_{number}.json"
            old += json.loads(path.read_text())["repeats"]
        for index, r in enumerate(old, 1):
            lines.append(
                f"| 3B, T4 GPU, run {index} | {r['solved']}/"
                f"{r['tasks_total']} | {r['model_seconds'] / 3600:.2f} |")
    for r in new:
        lines.append(f"| {data['label']}, T4 GPU, run {r['repeat']} | {r['solved']}/"
                     f"{r['tasks_total']} | {r['model_seconds'] / 3600:.2f} |")
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
