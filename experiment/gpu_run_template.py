"""Runs on Kaggle: the October laptop test on a GPU, with a chosen model.

JOB is filled in by experiment/build_run.py. The model file is checked first,
so a wrong file stops the session before any long work. Unlike the evaluate
workflow, the original harness compiles and runs model code here, with the
internet on. The session is disposable and holds no secrets of ours.
"""

import hashlib
import json
import shutil
import subprocess
import time
import urllib.request
from pathlib import Path

JOB = json.loads(__JOB__)
WORK = Path("/tmp/work")
OUT = Path("/kaggle/working")
MODEL = WORK / JOB["url"].rsplit("/", 1)[1]
SERVER = "http://127.0.0.1:8080"


def sh(*command, **options):
    print("$", " ".join(map(str, command)), flush=True)
    subprocess.run(command, check=True, **options)


def check_model():
    free = shutil.disk_usage(WORK).free / 1e9
    print(f"Free disk: {free:.0f} GB, downloading {MODEL.name}", flush=True)
    urllib.request.urlretrieve(JOB["url"], MODEL)
    digest = hashlib.sha256()
    with MODEL.open("rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    if digest.hexdigest() != JOB["sha256"]:
        raise SystemExit(f"Different model file: {digest.hexdigest()}")


def cuda_driver():
    """Path of libcuda, which CMake does not find by itself on Kaggle."""
    found = subprocess.run(
        ["find", "/usr", "/opt", "-name", "libcuda.so*"],
        capture_output=True, text=True).stdout.split()
    found = [path for path in found if "i386" not in path]
    if not found:
        raise SystemExit("libcuda.so not found")
    best = sorted(found, key=len)[0]
    print("CUDA driver library:", best, flush=True)
    return best


def build_server():
    source = WORK / "llama.cpp"
    sh("git", "clone", "-q", "--filter=blob:none",
       "https://github.com/ggml-org/llama.cpp", source)
    sh("git", "-C", source, "checkout", "-q", JOB["llama_commit"])
    sh("cmake", "-S", source, "-B", source / "build", "-DGGML_CUDA=ON",
       "-DCMAKE_BUILD_TYPE=Release", "-DLLAMA_CURL=OFF",
       "-DLLAMA_BUILD_UI=OFF", "-DLLAMA_USE_PREBUILT_UI=OFF",
       f"-DCUDA_cuda_driver_LIBRARY={cuda_driver()}",
       stdout=subprocess.DEVNULL)
    sh("cmake", "--build", source / "build", "--target", "llama-server",
       "-j", "4", stdout=subprocess.DEVNULL)
    return source / "build" / "bin" / "llama-server"


def wait_for_server(process):
    for _ in range(120):
        if process.poll() is not None:
            raise SystemExit("llama-server stopped, see server.log")
        try:
            urllib.request.urlopen(SERVER + "/health", timeout=5)
            return
        except OSError:
            time.sleep(5)
    raise SystemExit("llama-server did not become ready")


def main():
    WORK.mkdir(exist_ok=True)
    check_model()
    sh("pip", "install", "-q", "norminette==3.3.60", "c-formatter-42==0.2.8")
    repo = WORK / "repo"
    sh("git", "clone", "-q", JOB["repo"], repo)
    sh("git", "-C", repo, "checkout", "-q", JOB["commit"])
    server = build_server()
    c42 = repo / "experiment" / "c42"
    baseline = json.loads(
        (repo / "experiment" / "laptop_baseline.json").read_text())
    summary = {"run_id": JOB["run_id"], "commit": JOB["commit"],
               "model": MODEL.name, "label": JOB["label"], "repeats": []}
    with (OUT / "server.log").open("w") as log:
        process = subprocess.Popen(
            [server, "-m", MODEL, "-ngl", "99", "--port", "8080"],
            stdout=log, stderr=log)
        try:
            wait_for_server(process)
            for repeat in range(1, JOB["repeats"] + 1):
                before = set((c42 / "runs").glob("*"))
                began = time.time()
                time.sleep(1)
                sh("python3", "harness.py", "--tasks", *baseline["tasks"],
                   "--attempts", "3", "--rounds", "3",
                   "--temperature", "0.2",
                   "--conventions", "CONVENTIONS.md", cwd=c42)
                (run,) = set((c42 / "runs").glob("*")) - before
                rows = [json.loads(line) for line in
                        (run / "results.jsonl").read_text().splitlines()]
                solved = sorted({r["task"] for r in rows if r["verified"]})
                summary["repeats"].append({
                    "repeat": repeat,
                    "solved": len(solved),
                    "tasks_total": len(baseline["tasks"]),
                    "solved_tasks": solved,
                    "model_seconds": round(sum(r["seconds"] for r in rows), 1),
                    "wall_seconds": round(time.time() - began, 1),
                })
                shutil.copy(run / "results.jsonl",
                            OUT / f"results_{repeat}.jsonl")
                # Keep every answer the model wrote, so scores can be rechecked.
                shutil.make_archive(str(OUT / f"answers_{repeat}"), "gztar", run)
                (OUT / "summary.json").write_text(
                    json.dumps(summary, indent=1))
        finally:
            process.terminate()


if __name__ == "__main__":
    main()
