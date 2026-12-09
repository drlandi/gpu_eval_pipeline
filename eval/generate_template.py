"""Runs on Kaggle: ask one model for one C file per task. Never runs the C.

JOB is filled in by eval/build_kernel.py. Replies are saved after every task,
so a session that dies keeps what it already produced.
"""

import json
import time

import torch
from transformers import AutoModelForCausalLM, AutoTokenizer

JOB = json.loads(__JOB__)


def main() -> None:
    start = time.time()
    tokenizer = AutoTokenizer.from_pretrained(JOB["model"])
    model = AutoModelForCausalLM.from_pretrained(
        JOB["model"], torch_dtype=torch.float16, device_map="auto"
    )
    result = {
        "run_id": JOB["run_id"],
        "model": JOB["model"],
        "load_seconds": round(time.time() - start, 1),
        "replies": {},
    }
    for task, prompt in JOB["prompts"].items():
        began = time.time()
        inputs = tokenizer.apply_chat_template(
            [{"role": "user", "content": prompt}],
            add_generation_prompt=True,
            return_dict=True,
            return_tensors="pt",
        ).to(model.device)
        output = model.generate(**inputs, max_new_tokens=1500,
                                do_sample=False)
        new_tokens = output[0][inputs["input_ids"].shape[1]:]
        result["replies"][task] = {
            "text": tokenizer.decode(new_tokens, skip_special_tokens=True),
            "tokens": len(new_tokens),
            "seconds": round(time.time() - began, 1),
        }
        result["total_seconds"] = round(time.time() - start, 1)
        with open("replies.json", "w", encoding="utf-8") as handle:
            json.dump(result, handle, indent=1)
        print(task, result["replies"][task]["seconds"], "s", flush=True)


if __name__ == "__main__":
    main()
