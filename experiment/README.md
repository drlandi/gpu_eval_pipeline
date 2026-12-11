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

## Results

Added on 2026-12-10, after the three GPU runs. The text above is unchanged.

| Run | Solved | Model hours |
|---|---|---|
| Laptop (October) | 11/36 | 4.69 |
| T4 GPU, run 1 | 12/36 | 0.29 |
| T4 GPU, run 2 | 12/36 | 0.30 |
| T4 GPU, run 3 | 10/36 | 0.30 |

**The bigger computer made the model faster, not better.** Generation was 15 to 16 times faster. The GPU scores (10 to 12) include the laptop's 11, as predicted.

- Solved in all three GPU runs: 10 tasks. The laptop solved the same 10, plus `is_palindrome`.
- Solved in only some GPU runs: `is_palindrome` (2 of 3), `slist` (1) and `uint_to_binary` (1).

Model hours are time spent waiting for replies. They exclude downloading the model and building llama.cpp, so a whole GitHub run took longer.

### What this does not show

- The laptop side is a single historical run.
- The judging compiler also differs between the two machines, and its version was not recorded (the plan said tool versions would be). norminette, c-formatter-42 and llama.cpp were pinned.
- The saved GPU results hold the judges' verdicts, not the code the model wrote, so these scores cannot be rejudged. Later runs also keep the code.

Raw verdicts and summaries are in [`results/`](results/). Run 1 is GitHub Actions run #3; runs 2 and 3 are the two repeats of run #4.

## Part 2: same computer, bigger model

Written on 2026-12-10, **before** any 30B run.

**Question.** On the same GPU, does a bigger model solve more of the same 36 tasks?

**Kept the same:** the GPU type, llama.cpp commit and server options, harness, tasks, attempts, rounds, temperature, token limit, conventions, norminette and the meaning of "solved".

**What changes:** the model, from Qwen2.5-Coder 3B to Qwen3-Coder 30B-A3B, both Q4_K_M. The 30B file is unsloth's (revision `b7c41a3`), SHA-256 `7a1ef701027b9b2b5ebdbd030a8a960d83fd84a686095a12fc688bd3c7de4dce`. It is also a newer model generation, so a difference cannot be put down to size alone.

**Prediction:** more tasks solved than the 3B's 10 to 12, with more time per run.

**Rules:** 3 runs, every score reported; a difference of 1 or 2 tasks is noise.

### Part 2 results

Added on 2026-12-11, after three 30B runs. The plan above is unchanged.

| Model, same GPU type | Solved, 3 runs | Model time per run |
|---|---|---|
| Qwen2.5-Coder 3B | 12, 12, 10 of 36 | about 18 min |
| Qwen3-Coder 30B-A3B | 20, 19, 19 of 36 | about 23 min |

**The bigger, newer model solved clearly more, taking somewhat longer**, as predicted. The gap (7 to 10 tasks) is well beyond the 1 or 2 treated as noise.

- 19 tasks were solved in all three 30B runs; `abs_diff` in one. 16 were never solved.
- `str_reverse_copy` was solved by the 3B but never by the 30B.
- The saved code of every solved attempt was re-judged on another machine (tests with sanitizers, norminette). All were confirmed. Some `vec` answers needed more than 10 seconds there to finish, then passed every test.

**Limit:** model size and model generation changed together, so the gain cannot be put down to size alone.

Verdicts are in [`results/`](results/) as `gpu30b_run_*.jsonl`. Run 1 is GitHub Actions run #5; runs 2 and 3 are the repeats of run #6.
