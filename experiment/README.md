# Same model, bigger computer: smarter, or only faster?

Written on 2026-12-09, **before** any GPU run of this experiment.

## Question

Qwen2.5-Coder 3B (Q4_K_M) was tested on a CPU-only laptop in October 2026. If the same test runs on a Kaggle T4 GPU, does the number of solved tasks change, or only the time?

## Kept the same

- Model file `Qwen2.5-Coder-3B-Instruct-Q4_K_M.gguf`, SHA-256 `3da3afe6cf5c674ac195803ea0dd6fee7e1c228c2105c1ce8c66890d1d4ab460` (the GPU run must verify it), served by llama.cpp
- norminette 3.3.60
- The original harness: 3 attempts per task, up to 3 rounds with error feedback
- Temperature 0.2, at most 1500 tokens per reply, the same conventions file
- Solved: tests pass with sanitizers on and norminette is clean after c_formatter_42, in any attempt
- Tasks: 36 from the original 38 (the two `list_` tasks are left out because they resemble 42 exercises)

## What changes

The computer. llama.cpp is the laptop's commit `67672dc5b`, built with CUDA instead of for CPU only. Tool versions will be recorded with the results.

## Baseline

`laptop_baseline.json`: **11 of 36 tasks solved**, with 4.7 hours of recorded model time for the first 3 attempts per task.

## Rules decided in advance

- Run the whole test **3 times** on the GPU and report every score, not the best one.
- A difference of 1 or 2 tasks is treated as noise.
- Prediction: a similar score, in much less time.

## Limit

The laptop side is a single historical run of the first 3 attempts, not 3 repeats.
