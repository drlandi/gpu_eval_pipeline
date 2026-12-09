"""Smoke test: confirm the Kaggle session really has two GPUs."""

import subprocess
import sys

QUERY = [
    "nvidia-smi",
    "--query-gpu=index,name,memory.total",
    "--format=csv,noheader",
]


def main() -> int:
    report = subprocess.run(
        QUERY, capture_output=True, text=True, check=True
    ).stdout.strip()
    count = len(report.splitlines())
    print(report)
    print(f"GPUs found: {count}")
    with open("gpu_report.txt", "w", encoding="utf-8") as handle:
        handle.write(f"{report}\nGPUs found: {count}\n")
    return 0 if count == 2 else 1


if __name__ == "__main__":
    sys.exit(main())
