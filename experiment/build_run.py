"""Write the Kaggle script. Usage: build_run.py <commit> <run_id> <repeats> <model>"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HF = "https://huggingface.co/"
# Each model file is pinned by its SHA-256; the Kaggle script checks it.
MODELS = {
    "3b": {
        "label": "3B",
        "url": HF + "bartowski/Qwen2.5-Coder-3B-Instruct-GGUF/resolve/main/"
                    "Qwen2.5-Coder-3B-Instruct-Q4_K_M.gguf",
        "sha256": "3da3afe6cf5c674ac195803ea0dd6fee"
                  "7e1c228c2105c1ce8c66890d1d4ab460",
    },
    "30b": {
        "label": "30B",
        "url": HF + "unsloth/Qwen3-Coder-30B-A3B-Instruct-GGUF/resolve/"
                    "b7c41a304ab06204aef009e048aa9f6fc6600335/"
                    "Qwen3-Coder-30B-A3B-Instruct-Q4_K_M.gguf",
        "sha256": "7a1ef701027b9b2b5ebdbd030a8a960d"
                  "83fd84a686095a12fc688bd3c7de4dce",
    },
}


def main() -> None:
    commit, run_id, repeats = sys.argv[1], sys.argv[2], int(sys.argv[3])
    model = MODELS[sys.argv[4]]
    job = json.dumps({
        "repo": "https://github.com/drlandi/gpu_eval_pipeline",
        "commit": commit,
        "run_id": run_id,
        "repeats": repeats,
        **model,
        "llama_commit": "67672dc5b",
    })
    template = (ROOT / "experiment" / "gpu_run_template.py").read_text()
    target = ROOT / "kaggle" / "experiment" / "experiment.py"
    target.write_text(template.replace("__JOB__", repr(job)))


if __name__ == "__main__":
    main()
