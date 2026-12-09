# gpu_eval_pipeline

> **Work in progress.** Only the smoke test exists so far.

Batch evaluation of open LLMs on C programming tasks using free Kaggle T4 GPUs, triggered by GitHub Actions. Scored by tests, sanitizers and norminette, with resumable runs and reports on pass rate, time and GPU hours.

## Question

Can a bigger open model write correct C where a small one fails?

## Design choices

- **Batch jobs only.** No server and no tunnel: Kaggle's free GPUs are for personal, non-commercial use.
- **Manual trigger.** GPU time has a weekly quota, so nothing runs on its own.
- **Token as a secret.** `KAGGLE_API_TOKEN` lives in GitHub Actions secrets, never in the code.

## Smoke test

In the **Actions** tab, choose `smoke_test` and click **Run workflow**. It starts a private Kaggle script, checks that two GPUs are present and saves the report as a build artifact.
