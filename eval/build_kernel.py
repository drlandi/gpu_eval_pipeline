"""Write the Kaggle script for one model: template plus prompts.

Usage: build_kernel.py <model_id> <run_id>
"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROMPT = """Follow these conventions when you write C:

{conventions}

Create {name}.c implementing the functions declared in {name}.h, following \
the comment in {name}.h. Follow the 42 Norm. Include "{name}.h". At most 25 \
lines per function and at most 5 functions in the file.

Reply with the complete file in a single ```c code block and nothing else.

{name}.h:
```c
{spec}
```
"""


def main() -> None:
    model, run_id = sys.argv[1], sys.argv[2]
    conventions = (ROOT / "judge" / "CONVENTIONS.md").read_text().strip()
    prompts = {}
    for folder in sorted((ROOT / "judge" / "tasks").iterdir()):
        if folder.name == "_common":
            continue
        spec = (folder / f"{folder.name}.h").read_text().rstrip()
        prompts[folder.name] = PROMPT.format(
            conventions=conventions, name=folder.name, spec=spec)
    job = json.dumps({"model": model, "run_id": run_id, "prompts": prompts})
    template = (ROOT / "eval" / "generate_template.py").read_text()
    script = template.replace("__JOB__", repr(job))
    (ROOT / "kaggle" / "generate" / "generate.py").write_text(script)


if __name__ == "__main__":
    main()
