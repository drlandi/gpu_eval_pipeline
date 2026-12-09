"""Write the Kaggle script. Usage: build_run.py <commit> <run_id> <repeats>"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHA256 = "3da3afe6cf5c674ac195803ea0dd6fee7e1c228c2105c1ce8c66890d1d4ab460"


def main() -> None:
    commit, run_id, repeats = sys.argv[1], sys.argv[2], int(sys.argv[3])
    job = json.dumps({
        "repo": "https://github.com/drlandi/gpu_eval_pipeline",
        "commit": commit,
        "run_id": run_id,
        "repeats": repeats,
        "sha256": SHA256,
        "llama_commit": "67672dc5b",
    })
    template = (ROOT / "experiment" / "gpu_run_template.py").read_text()
    target = ROOT / "kaggle" / "experiment" / "experiment.py"
    target.write_text(template.replace("__JOB__", repr(job)))


if __name__ == "__main__":
    main()
