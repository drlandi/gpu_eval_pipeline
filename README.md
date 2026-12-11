# gpu_eval_pipeline

> **Work in progress.** Two experiments are done ([details](experiment/README.md)): the same 3B model on a free GPU ran about 16 times faster than on a laptop and solved about as many tasks; a 30B model on that GPU solved 19 to 20 of 36, against 10 to 12.

Batch evaluation of open LLMs on C programming tasks using free Kaggle T4 GPUs, triggered by GitHub Actions. Scored by tests, sanitizers and norminette, with resumable runs and reports on pass rate, time and GPU hours.

## Question

Can a bigger open model write correct C where a small one fails?

## Design choices

- **Batch jobs only.** No server and no tunnel: Kaggle's free GPUs are for personal, non-commercial use.
- **Manual trigger.** GPU time has a weekly quota, so nothing runs on its own.
- **Token as a secret.** `KAGGLE_API_TOKEN` lives in GitHub Actions secrets, never in the code.

## Smoke test

In the **Actions** tab, choose `smoke_test` and click **Run workflow**. It starts a private Kaggle script, checks that two GPUs are present and saves the report as a build artifact.

## Judges

`judge/` holds 10 C tasks reused from an earlier project. Each submission is compiled with `-Wall -Wextra -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer, then run against the task's tests. Norm checks use norminette.

A judge that cannot catch a bug is worse than no judge, so `python judge/check_judges.py` (run in CI) requires that:

- all 10 reference solutions pass and are Norm clean;
- all 52 deliberately broken versions are rejected;
- three cheating submissions are blocked on every task.

### Anti-cheating, and its limit

A submission shares a process with its tests, so it could print a fake score or exit early with success. It is therefore compiled separately and may only call an allowlist of library functions and export the functions in the task header. This stops those tricks, but **it is not a sandbox**: model-written code must only run in a disposable session with no internet and no secrets.

## Evaluating a model

In the **Actions** tab, run `evaluate` and choose a model. Kaggle only writes the C code; a separate GitHub job with no secrets compiles and judges it. The report appears in the run summary.
