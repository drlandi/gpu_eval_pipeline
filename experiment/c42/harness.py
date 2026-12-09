#!/usr/bin/env python3
"""
harness.py - send each task to a local model, judge the answer, log everything.

For every task and every attempt it does these steps:
  1. build the prompt from the task's spec header (tasks/<name>/<name>.h)
  2. ask the model (local llama-server, or with --provider anthropic the cloud API)
  3. pull the C code out of the reply
  4. compile it with the task's judge (with sanitizers) and run the judge
  5. count norminette errors on the raw code, then again after c_formatter_42
  6. if the code is not "verified" yet, tell the model what went wrong
     (compiler errors, failed tests, norminette errors) and go back to step 2,
     up to --rounds rounds (the repair loop; --rounds 1 turns it off)
  7. keep the best round and append one line to runs/<run>/results.jsonl
     (every round is also written to rounds.jsonl)

Only the Python standard library is used.

Examples:
  python3 harness.py --tasks add trim --attempts 3
  python3 harness.py --tasks trim --attempts 4 --rounds 3
  python3 harness.py --conventions CONVENTIONS.md --attempts 5
  python3 harness.py --summary runs/20261005-213000
"""

import argparse
import copy
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
import time
import urllib.error
import urllib.request
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent
TASKS = ROOT / "tasks"
COMMON = TASKS / "_common"

# Same wording as the Aider experiments, plus what an API call needs:
# the spec is pasted in (Aider used to show the file) and the answer
# format is fixed so the code can be extracted.
PROMPT = """Create {name}.c implementing the functions declared in {name}.h, \
following the comment in {name}.h. Follow the 42 Norm. Include "{name}.h". \
At most 25 lines per function and at most 5 functions in the file.

Reply with the complete file in a single ```c code block and nothing else.

{name}.h:
```c
{spec}
```
"""

# Anything in the judge's output that means "the code touched memory it should not".
SANITIZER_MARKS = ("ERROR: AddressSanitizer", "ERROR: LeakSanitizer",
                   "ERROR: UndefinedBehaviorSanitizer", "runtime error:")

ANSI = re.compile(r"\x1b\[[0-9;]*m")


# ----------------------------------------------------------------- helpers --

def sh(cmd, timeout=None, stdin=None):
    """Run a command. Returns (return code, stdout+stderr as text, timed_out)."""
    try:
        r = subprocess.run(cmd, stdin=stdin, capture_output=True, text=True,
                           errors="replace", timeout=timeout)
        return r.returncode, (r.stdout or "") + (r.stderr or ""), False
    except subprocess.TimeoutExpired as e:
        out = e.stdout or ""
        if isinstance(out, bytes):
            out = out.decode(errors="replace")
        return -9, out, True


def task_names():
    return sorted(p.name for p in TASKS.iterdir()
                  if p.is_dir() and not p.name.startswith("_"))


def build_prompt(name, conventions, show_judge):
    spec = (TASKS / name / f"{name}.h").read_text()
    prompt = PROMPT.format(name=name, spec=spec.rstrip())
    if conventions:
        prompt = ("Follow these conventions when you write C:\n\n"
                  + conventions.strip() + "\n\n" + prompt)
    if show_judge:
        judge = (TASKS / name / f"test_{name}.c").read_text()
        prompt += f"\nThe judge, test_{name}.c:\n```c\n{judge.rstrip()}\n```\n"
    return prompt


def generate(server, messages, temperature, max_tokens, timeout):
    """Ask the model. Returns (reply text, completion tokens or None)."""
    body = json.dumps({
        "model": "local",
        "messages": messages,
        "temperature": temperature,
        "max_tokens": max_tokens,
    }).encode()
    req = urllib.request.Request(
        server.rstrip("/") + "/v1/chat/completions", data=body,
        headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        data = json.load(resp)
    reply = data["choices"][0]["message"]["content"] or ""
    return reply, (data.get("usage") or {}).get("completion_tokens")


# ------------------------------------------------------------- cloud tier --
# The cloud model is Anthropic's native Messages API. The key is read from an
# environment variable and only ever goes into the request header: it is never
# printed, never stored in run.json and never given as a command-line value.

class ApiError(Exception):
    """The cloud API refused or failed (the message never contains the key)."""


class SpendLimit(Exception):
    """The run reached --max-spend."""


RETRY_CODES = (429, 500, 502, 503, 529)
SPENT = {"usd": 0.0, "in": 0, "out": 0}      # running totals for this process


def api_key(args):
    key = os.environ.get(args.api_key_env, "").strip()
    if not key:
        sys.exit(f"the environment variable {args.api_key_env} is empty or not set.\n"
                 f"Set it in this terminal first:  export {args.api_key_env}=...")
    return key


def anthropic_request(args, path, body=None, retries=5):
    """One call to the Anthropic API, with retries for busy/rate-limit errors."""
    url = args.api_base.rstrip("/") + path
    headers = {"x-api-key": api_key(args), "anthropic-version": "2023-06-01",
               "content-type": "application/json"}
    data = json.dumps(body).encode() if body is not None else None
    for attempt in range(retries + 1):
        req = urllib.request.Request(url, data=data, headers=headers,
                                     method="POST" if body is not None else "GET")
        try:
            with urllib.request.urlopen(req, timeout=args.gen_timeout) as resp:
                return json.load(resp)
        except urllib.error.HTTPError as e:
            text = e.read().decode("utf-8", "replace")[:500]
            if e.code in RETRY_CODES and attempt < retries:
                wait = e.headers.get("retry-after")
                wait = float(wait) if wait and wait.replace(".", "", 1).isdigit() else 2 ** (attempt + 1)
                print(f"      API busy (HTTP {e.code}), waiting {wait:g}s...", flush=True)
                time.sleep(wait)
                continue
            raise ApiError(f"HTTP {e.code} from {url}: {text}")
        except urllib.error.URLError as e:
            if attempt < retries:
                time.sleep(2 ** (attempt + 1))
                continue
            raise ApiError(f"could not reach {url}: {e.reason}")


def call_model(args, messages, temperature):
    """Ask the model. Returns (reply, completion tokens, prompt tokens, cost in USD)."""
    if args.provider == "local":
        reply, tokens = generate(args.server, messages, temperature,
                                 args.max_tokens, args.gen_timeout)
        return reply, tokens, None, 0.0
    if SPENT["usd"] >= args.max_spend:
        raise SpendLimit(f"spent ${SPENT['usd']:.4f}, the limit is ${args.max_spend:.2f}")
    body = {"model": args.model, "max_tokens": args.max_tokens, "messages": messages}
    if not args.no_temperature:
        body["temperature"] = temperature
    if args.effort:
        body["output_config"] = {"effort": args.effort}
    if args.thinking:
        body["thinking"] = {"type": args.thinking}
    data = anthropic_request(args, "/v1/messages", body)
    reply = "".join(b.get("text", "") for b in data.get("content", [])
                    if b.get("type") == "text")
    if not reply.strip():
        kinds = ",".join(b.get("type", "?") for b in data.get("content", [])) or "none"
        print(f"      WARNING: empty reply from the cloud (stop_reason={data.get('stop_reason')}, "
              f"content blocks: {kinds}). Thinking tokens count toward --max-tokens: "
              f"try a bigger --max-tokens.", flush=True)
    usage = data.get("usage") or {}
    tin, tout = usage.get("input_tokens") or 0, usage.get("output_tokens") or 0
    cost = (tin * args.price_in + tout * args.price_out) / 1_000_000
    SPENT["usd"] += cost
    SPENT["in"] += tin
    SPENT["out"] += tout
    return reply, tout, tin, cost


def list_models(args):
    data = anthropic_request(args, "/v1/models?limit=100")
    for m in data.get("data", []):
        print(f"{m.get('id')}  {m.get('display_name', '')}")


def extract_code(reply):
    """Find the C code in the reply. Returns (code or None, 'fenced'|'bare'|'none')."""
    blocks = re.findall(r"```[A-Za-z]*[ \t]*\n(.*?)```", reply, re.DOTALL)
    blocks = [b for b in blocks if "#include" in b or "(" in b]
    if blocks:
        return max(blocks, key=len), "fenced"
    pos = reply.find("#include")
    if pos != -1:
        return reply[pos:], "bare"
    return None, "none"


# ----------------------------------------------------------------- judging --

def parse_judge(out):
    """Read the judge's output protocol (see tasks/_common/judge.h)."""
    total = None
    passed = 0
    failed = []
    score = None
    for line in out.splitlines():
        if line.startswith("TOTAL "):
            total = int(line.split()[1])
        elif line.startswith("PASS "):
            passed += 1
        elif line.startswith("FAIL "):
            failed.append(line[5:])
        elif line.startswith("SCORE "):
            p, t = line[6:].split("/")
            score = (int(p), int(t))
    return total, passed, failed, score


def judge_code(task, cfile, workdir, run_timeout, debug=False):
    """Compile cfile together with the task's judge and run it. With debug, compile with -g
    so that sanitizer reports carry file names and line numbers."""
    binary = workdir / "judge_bin"
    flags_file = TASKS / task / "judge_flags.txt"
    extra_flags = flags_file.read_text().split() if flags_file.exists() else []
    cmd = (["cc", f"-I{TASKS / task}", f"-I{COMMON}", "-Wall", "-Wextra",
            "-Werror", "-fsanitize=address,undefined"] + (["-g"] if debug else [])
           + [str(cfile), str(TASKS / task / f"test_{task}.c"), "-o", str(binary)] + extra_flags)
    rc, out, _ = sh(cmd, timeout=120)
    (workdir / "compile.txt").write_text(out)
    if rc != 0:
        return {"status": "no_compile", "passed": 0, "total": None,
                "compile_errors": out.count("error:"),
                "detail": next((l for l in out.splitlines() if "error:" in l), "")}

    rc, out, timed_out = sh([str(binary)], timeout=run_timeout)
    (workdir / "judge.txt").write_text(out)
    total, passed, failed, score = parse_judge(out)
    result = {"passed": passed, "total": total, "compile_errors": 0}
    san = next((l for l in out.splitlines()
                if any(m in l for m in SANITIZER_MARKS)), None)
    if timed_out:
        status, detail = "timeout", f"no answer after {run_timeout}s (infinite loop?)"
    elif "JUDGE BUG" in out:
        status, detail = "judge_bug", next(l for l in out.splitlines() if "JUDGE BUG" in l)
    elif san:
        status, detail = "sanitizer", san.strip()
    elif score and score[0] == score[1] and rc == 0:
        status, detail = "pass", ""
    elif score:
        status, detail = "fail", "; ".join(failed[:3])
    else:
        status, detail = "crash", "the judge stopped without printing a SCORE"
    result.update(status=status, detail=detail)
    if score:
        result["passed"], result["total"] = score
    return result


def norminette_run(path):
    """Run norminette. Returns (counts per error kind, error lines), or None
    if norminette is not installed. Header errors are left out."""
    if not shutil.which("norminette"):
        return None
    _, out, _ = sh(["norminette", str(path)], timeout=60)
    kinds = {}
    lines = []
    for line in ANSI.sub("", out).splitlines():
        m = re.match(r"Error: (\w+)", line)
        if m and m.group(1) != "INVALID_HEADER":
            kinds[m.group(1)] = kinds.get(m.group(1), 0) + 1
            lines.append(re.sub(r"\s+", " ", line.strip()))
    return kinds, lines


def norm_errors(path):
    """norminette errors in path, header errors excluded. None if not installed."""
    result = norminette_run(path)
    return None if result is None else result[0]


def format_code(src, dst):
    """Run c_formatter_42 on src, write the result to dst. False if not possible."""
    if not shutil.which("c_formatter_42"):
        return False
    with open(src) as fin:
        rc, out, _ = sh(["c_formatter_42"], stdin=fin, timeout=60)
    if rc != 0 or not out.strip():
        return False
    dst.write_text(out)
    return True


# ------------------------------------------------------------- one attempt --

# Which outcome is "better" when we choose the best round of an attempt.
# A program that compiles beats one that does not; one that only misbehaves
# beats one that crashes; and so on up to a pass.
STATUS_RANK = {"judge_bug": 0, "no_code": 0, "no_compile": 1, "crash": 2,
               "timeout": 2, "sanitizer": 3, "fail": 4, "pass": 5}


def rank_key(rec):
    """Bigger is better: status, then judge cases passed, then verified,
    then fewer Norm errors."""
    norm = rec.get("norm_fmt")
    if norm is None:
        norm = rec.get("norm_raw")
    return (STATUS_RANK.get(rec["status"], 0), rec.get("passed") or 0,
            1 if rec.get("verified") else 0, -(norm if norm is not None else 10 ** 6))


def is_done(rec):
    """Stop asking for repairs: verified, or nothing more can be checked."""
    if rec["status"] == "judge_bug":
        return True
    return rec["status"] == "pass" and (rec.get("verified") or rec.get("norm_raw") is None)


def evaluate(args, task, reply, workdir):
    """Judge one reply. Returns (record, extra). extra holds text for the
    feedback message and is not written to results.jsonl."""
    (workdir / "reply.md").write_text(reply)
    rec = {"norm_raw": None, "norm_fmt": None}
    extra = {"cfile": None, "norm_lines": [], "norm_code": None}
    code, how = extract_code(reply)
    rec["format"] = how
    if code is None:
        rec.update(status="no_code", passed=0, total=None, compile_errors=0,
                   detail="no C code found in the reply", verified=False)
        return rec, extra

    cfile = workdir / f"{task}.c"
    cfile.write_text(code)
    extra["cfile"] = cfile
    rec.update(judge_code(task, cfile, workdir, args.run_timeout,
                          debug=getattr(args, "sanitizer_hints2", False)))

    raw = norminette_run(cfile)
    if raw is not None:
        rec["norm_raw"] = sum(raw[0].values())
        rec["norm_raw_kinds"] = raw[0]
        extra["norm_lines"], extra["norm_code"] = raw[1], code
        fmt_dir = workdir / "fmt"
        fmt_dir.mkdir(exist_ok=True)
        if format_code(cfile, fmt_dir / f"{task}.c"):
            fmt = norminette_run(fmt_dir / f"{task}.c")
            rec["norm_fmt"] = sum(fmt[0].values())
            extra["norm_lines"] = fmt[1]
            extra["norm_code"] = (fmt_dir / f"{task}.c").read_text()
    # "verified" = the judge says pass AND the formatted code is Norm-clean
    if rec["status"] == "pass" and rec["norm_fmt"] is not None:
        rec["verified"] = rec["norm_fmt"] == 0
    else:
        rec["verified"] = False
    return rec, extra


def clip(text, max_lines=30, max_chars=2500):
    """Keep feedback short: the model has a small context window."""
    lines = text.strip().splitlines()
    more = len(lines) - max_lines
    if more > 0:
        lines = lines[:max_lines] + [f"... ({more} more lines)"]
    return "\n".join(lines)[:max_chars]


def crash_report(out):
    """The part of the judge output that describes the crash: from the first
    sanitizer line on (or the last lines if there is none), without noise."""
    lines = out.splitlines()
    start = next((i for i, l in enumerate(lines)
                  if any(m in l for m in SANITIZER_MARKS)), max(0, len(lines) - 14))
    text = "\n".join(lines[start:])
    return re.sub(r" \(BuildId: [0-9a-f]+\)", "", text)


FENCE = "```"
ASK = ("Reply with the complete corrected file in a single " + FENCE
       + "c code block and nothing else.")


# Hints for sanitizer reports, by the text of the "runtime error" line. Only the
# two kinds below exist so far (experiment: --sanitizer-hints).
SANITIZER_HINTS = [
    ("signed integer overflow",
     "Signed integer overflow is undefined behavior: an int or long result that "
     "does not fit is a bug, even if it seems to work. Do the arithmetic in the "
     "matching unsigned type instead: unsigned arithmetic wraps around in a "
     "well-defined way. Convert the operands first, for example "
     "'(unsigned int)a + (unsigned int)b'."),
    ("negation of",
     "The smallest signed value (INT_MIN, LONG_MIN) has no positive counterpart, so "
     "'-n' on it overflows. Convert to the unsigned type first and negate there: "
     "'u = 0UL - (unsigned long)n;' is well defined for every n."),
]


# Experiment --sanitizer-hints2: more kinds of report, and for AddressSanitizer / LeakSanitizer
# reports the lines of the model's code where the error happened, where the memory was
# allocated and where it was freed.
SANITIZER_HINTS2 = [
    ("null pointer passed as argument",
     "A function that never accepts NULL (memcpy, strlen, strcmp, ...) received a NULL pointer. "
     "Check every pointer argument for NULL before the call: a malloc result, and an input "
     "that the specification allows to be NULL."),
    ("member access within null pointer",
     "A NULL pointer was dereferenced. Check the pointer for NULL before you use it "
     "(a malloc result, a function argument, a list or tree node)."),
    ("load of null pointer",
     "A NULL pointer was dereferenced. Check the pointer for NULL before you use it."),
    ("store to null pointer",
     "A NULL pointer was written through. Check the pointer for NULL before you use it, "
     "and check that malloc succeeded."),
]
ASAN_HINTS = [
    ("heap-buffer-overflow",
     "The program read or wrote outside a heap block (see 'is located N bytes after ...-byte "
     "region' in the report). Typical causes: malloc is one byte too small (a string of n "
     "characters needs n + 1 bytes for the terminating '\\0'; an array of n items needs "
     "n * sizeof(item) bytes), a loop runs one step too far, or an index is computed from the "
     "wrong variable. Compare the size you allocated with the largest index you use."),
    ("heap-use-after-free",
     "Memory was used after it was freed (or after realloc moved it). Do not touch a pointer "
     "after free(). After realloc use only the pointer it returns, and keep the old pointer "
     "only if realloc returned NULL."),
    ("negative-size-param",
     "A length that became negative or wrapped around (for example a size_t subtraction when "
     "the second number is bigger) was passed to memcpy, memset or malloc. Check the numbers "
     "before you subtract."),
    ("requested allocation size",
     "malloc was asked for an impossibly large size, usually because an unsigned subtraction "
     "wrapped around or a multiplication overflowed. Check how the size is computed."),
    ("SEGV",
     "The program crashed by using an invalid pointer, usually NULL or an index outside the "
     "array. Check pointers for NULL before using them and keep indexes in range."),
    ("LeakSanitizer",
     "Memory that was allocated was never freed. Every malloc needs a free on every path, "
     "including error paths: if a later allocation fails, free the earlier ones before "
     "returning NULL."),
]
FRAME = re.compile(r"#\d+\s+0x[0-9a-f]+\s+in\s+\S+\s+(\S+?\.c):(\d+)")


def asan_context(out, task, code_lines):
    """For an AddressSanitizer or LeakSanitizer report: (kind, text). The text quotes the
    line of the model's code where the error happened, where the memory was allocated
    and where it was freed, and the report's 'is located ...' sentence."""
    lines = out.splitlines()
    kind = None
    section = "error"
    first = {}
    located = ""
    for l in lines:
        if kind is None:
            m = re.search(r"ERROR: (AddressSanitizer: )?([\w-]+(?: allocation size)?)", l)
            if m and ("AddressSanitizer" in l or "LeakSanitizer" in l):
                kind = m.group(2) if m.group(1) else "LeakSanitizer"
            continue
        if "is located" in l and not located:
            located = re.sub(r"0x[0-9a-f]+", "...", l.strip())
        if re.match(r"\s*(previously )?allocated by thread", l) or "allocated from:" in l:
            section = "allocated"
        elif re.match(r"\s*freed by thread", l):
            section = "freed"
        m = FRAME.search(l)
        if m and Path(m.group(1)).name == f"{task}.c" and section not in first:
            first[section] = int(m.group(2))
    if kind is None:
        return None, ""
    text = ""
    labels = (("error", "The error happens on this line of your code"),
              ("allocated", "The memory was allocated on this line"),
              ("freed", "The memory was freed on this line"))
    for key, label in labels:
        n = first.get(key)
        if n and 1 <= n <= len(code_lines):
            text += f"{label}:\n{FENCE}\nline {n}: {code_lines[n - 1].strip()}\n{FENCE}\n"
    if located:
        text += f"The report says: {located}\n"
    return kind, text


def sanitizer_advice(out, task, code, v2=False):
    """The offending line of the model's code and one hint per kind of error,
    for the runtime errors in SANITIZER_HINTS (and with v2 more kinds, and the lines
    of an AddressSanitizer report). Empty text if none applies."""
    code_lines = code.splitlines()
    table = SANITIZER_HINTS + (SANITIZER_HINTS2 if v2 else [])
    quoted, hints = [], []
    for line in out.splitlines():
        m = re.search(r"(\S+\.c):(\d+):\d+: runtime error: (.*)", line)
        if not m or Path(m.group(1)).name != f"{task}.c":
            continue
        for key, hint in table:
            if key in m.group(3) and hint not in hints:
                hints.append(hint)
                n = int(m.group(2))
                if 1 <= n <= len(code_lines):
                    quoted.append(f"line {n}: {code_lines[n - 1].strip()}")
    text = ""
    if v2:
        kind, context = asan_context(out, task, code_lines)
        if kind:
            text += context
            for key, hint in ASAN_HINTS:
                if key in kind and hint not in hints:
                    hints.append(hint)
    if not hints:
        return ""
    quoted = [q for q in quoted if q not in text]
    if quoted:
        text += "The error is on this line of your code:\n" + FENCE + "\n" + "\n".join(quoted) + "\n" + FENCE + "\n"
    return text + "\n".join(hints) + "\n"


def build_feedback(rec, extra, workdir, args):
    """The message that tells the model what was wrong with its last answer."""
    st = rec["status"]
    if st == "no_code":
        return "Your reply did not contain a C code block. " + ASK
    if st == "no_compile":
        errors = (workdir / "compile.txt").read_text().replace(str(workdir) + "/", "")
        return ("Your file did not compile. The compiler said:\n" + FENCE + "\n"
                + clip(errors) + "\n" + FENCE + "\nFix the errors. " + ASK)
    if st == "timeout":
        return (f"Your file compiled, but the tests did not finish in {args.run_timeout} "
                "seconds. There may be an infinite loop. Fix it. " + ASK)
    if st in ("fail", "sanitizer", "crash"):
        out = (workdir / "judge.txt").read_text().replace(str(workdir) + "/", "")
        if st == "fail":
            failed = [l for l in out.splitlines() if l.startswith("FAIL ")]
            shown = clip("\n".join(failed), max_lines=15)
            intro = (f"Your file compiled, but it passed only {rec['passed']} of "
                     f"{rec['total']} tests. The failed tests:\n")
        else:
            shown = clip(crash_report(out), max_lines=14)
            intro = ("Your file compiled, but running the tests ended with this "
                     "memory error or crash:\n")
        advice = ""
        v2 = getattr(args, "sanitizer_hints2", False)
        if st == "sanitizer" and (getattr(args, "sanitizer_hints", False) or v2):
            cfile = workdir / f"{rec['task']}.c"
            code = cfile.read_text() if cfile.exists() else ""
            advice = sanitizer_advice(out, rec["task"], code, v2)
        return (intro + FENCE + "\n" + shown + "\n" + FENCE + "\n" + advice
                + "Fix the code. " + ASK)
    # st == "pass" but not Norm-clean yet
    lines = clip("\n".join(extra["norm_lines"]), max_lines=20)
    code = (extra["norm_code"] or "").rstrip()
    budget, budget_skip = "", ()
    if getattr(args, "func_budget", False):
        budget = budget_advice(rec["task"], code, extra["norm_lines"])
        if budget:
            budget_skip = ("TOO_MANY_LINES", "TOO_MANY_VARS_FUNC", "TOO_MANY_FUNCS")
    return ("The tests pass, but the code is not Norm-clean. After automatic formatting "
            "norminette still reports:\n" + FENCE + "\n" + lines + "\n" + FENCE
            + "\nThe formatted code is:\n" + FENCE + "c\n" + code + "\n" + FENCE + "\n"
            + norm_advice(extra["norm_lines"], code, getattr(args, "norm_hints2", False),
                          skip=budget_skip)
            + budget
            + "Fix these Norm errors without changing what the functions do. "
            "Your answer must be different from the code above. " + ASK)


# What to do about the Norm errors that the formatter cannot fix. The first
# word of each key is the norminette error name.
NORM_HINTS = {
    "TERNARY_FBIDDEN": "The ? : operator is forbidden. Rewrite it with if / else: "
                       "'x = (c) ? a : b;' becomes 'if (c)  x = a;  else  x = b;'.",
    "WRONG_SCOPE_COMMENT": "Comments are not allowed inside a function body. Delete them.",
    "TOO_MANY_LINES": "A function may have at most 25 lines. Move part of it into a "
                      "separate static helper function.",
    "TOO_MANY_VARS_FUNC": "A function may declare at most 5 variables. Move part of it "
                          "into a separate static helper function.",
    "TOO_MANY_FUNCS": "A file may have at most 5 functions. Merge or remove helpers.",
    "FORBIDDEN_CS": "A forbidden keyword is used (for, do, switch, goto...). "
                    "Use while and if instead.",
}
QUOTE_KINDS = ("TERNARY_FBIDDEN", "WRONG_SCOPE_COMMENT")

# Experiment --norm-hints2: quote more kinds of error and give a worked rewrite.
QUOTE_KINDS2 = QUOTE_KINDS + ("FORBIDDEN_CS", "VAR_DECL_START_FUNC", "MULT_DECL_LINE",
                              "DECL_ASSIGN_LINE")
NORM_HINTS2 = {
    "FORBIDDEN_CS": "The Norm forbids for, do, switch and goto. Use while. A loop "
                    "'for (i = 0; i < n; i++) { body }' becomes 'i = 0;' (with i declared "
                    "at the top of the function), then 'while (i < n)' and a block that "
                    "holds the body and ends with 'i++;'. Never declare a variable in "
                    "the loop head.",
    "TOO_MANY_LINES": "A function may have at most 25 lines between its braces. "
                      "Shortening lines does not help. Move a self-contained part (a loop, "
                      "a check) into a separate static helper function written above it, "
                      "and call that helper. A file may hold up to 5 functions. Your "
                      "answer replaces the old file: write every function exactly once. "
                      "Do not keep the old long version next to the new one.",
    "VAR_DECL_START_FUNC": "Declare every variable at the top of the function, before any "
                           "other statement. Assign to it later.",
    "MULT_DECL_LINE": "Declare one variable per line.",
    "DECL_ASSIGN_LINE": "Declare and assign on separate lines: 'int i;' first, then "
                        "'i = 0;' on its own line.",
}


def header_functions(task):
    """Names of the functions the task header declares (the ones the file must define)."""
    text = (TASKS / task / f"{task}.h").read_text()
    names = []
    for line in text.splitlines():
        m = re.match(r"^(?!typedef)[A-Za-z_][\w \t\*]*?[ \t\*](\w+)\(.*\);\s*$", line)
        if m and m.group(1) not in names:
            names.append(m.group(1))
    return names


def code_functions(code):
    """The functions defined in formatted code: list of (name, first line, last line,
    body lines). A definition is a line starting with '{' in column 0 whose previous
    line holds the name; the body ends at the next '}' in column 0."""
    lines = code.splitlines()
    found = []
    i = 0
    while i < len(lines):
        if lines[i] == "{" and i > 0 and "(" in lines[i - 1] and not lines[i - 1].endswith(";"):
            m = re.search(r"(\w+)\s*\(", lines[i - 1])
            end = i + 1
            while end < len(lines) and lines[end] != "}":
                end += 1
            found.append((m.group(1) if m else "?", i, end + 1, end - i - 1))
            i = end
        i += 1
    return found


def budget_advice(task, code, norm_lines):
    """--func-budget: one message that replaces the three generic hints for the
    structure rules (too many functions / lines / variables), with real numbers:
    the functions the file has, the ones the header requires, and how many helpers
    are left. Returns '' when none of those errors occurred."""
    kinds = {m.group(1) for l in norm_lines for m in [re.match(r"Error: (\w+)", l)] if m}
    if not kinds & {"TOO_MANY_FUNCS", "TOO_MANY_LINES", "TOO_MANY_VARS_FUNC"}:
        return ""
    funcs = code_functions(code)
    required = header_functions(task)
    have = [f[0] for f in funcs]
    helpers = [n for n in have if n not in required]
    room = max(0, 5 - len(required))
    out = ("Function budget. A file may hold at most 5 functions in total, static "
           "helpers included; a function body may have at most 25 lines and 5 variables. ")
    out += f"Your file has {len(funcs)} functions: {', '.join(have)}. "
    out += (f"The header requires {len(required)} of them ({', '.join(required)}), so you "
            f"may keep at most {room} other function{'s' if room != 1 else ''}"
            f" (you have {len(helpers)}). ")
    long_ones = [f"{n} ({b} lines)" for n, _, _, b in funcs if b > 25]
    var_ones = []
    for l in norm_lines:
        m = re.match(r"Error: TOO_MANY_VARS_FUNC \(line:\s*(\d+)", l)
        if m:
            num = int(m.group(1))
            var_ones += [n for n, a, z, _ in funcs if a <= num <= z and n not in var_ones]
    if long_ones:
        out += "Too long: " + ", ".join(long_ones) + ". "
    if var_ones:
        out += "Too many variables: " + ", ".join(var_ones) + ". "
    out += ("Plan first: choose the final list of at most 5 function names, then write "
            "the code. A helper that is called from only one place can be merged "
            "into its caller (its code moves into the caller), as long as the caller "
            "stays within 25 lines. Do not "
            "add a helper when you are already at the limit. Your answer replaces the old "
            "file: write every function exactly once.\n")
    return out


def norm_advice(norm_lines, code, v2=False, skip=()):
    """Specific text for the norminette errors: the offending source lines and
    one hint per kind of error. With v2, more kinds are quoted and some hints
    are replaced by longer ones."""
    quote_kinds = QUOTE_KINDS2 if v2 else QUOTE_KINDS
    hints = {**NORM_HINTS, **NORM_HINTS2} if v2 else NORM_HINTS
    code_lines = code.splitlines()
    quoted, kinds = [], []
    for line in norm_lines:
        m = re.match(r"Error: (\w+) \(line:\s*(\d+)", line)
        if not m:
            continue
        kind, num = m.group(1), int(m.group(2))
        if kind not in kinds:
            kinds.append(kind)
        if kind in quote_kinds and 1 <= num <= len(code_lines):
            quoted.append(f"line {num}: {code_lines[num - 1].strip()}")
    out = ""
    if quoted:
        out += "The offending lines:\n" + "\n".join(quoted[:5]) + "\n"
    for kind in kinds:
        if kind in hints and kind not in skip:
            out += hints[kind] + "\n"
    return out


def same_reply(a, b):
    """True if two replies carry the same C code (or the same text, if no code)."""
    code_a, code_b = extract_code(a)[0], extract_code(b)[0]
    if code_a is not None and code_b is not None:
        return code_a.strip() == code_b.strip()
    return a.strip() == b.strip()


def run_attempt(args, run_dir, task, k, conventions, tier="local"):
    """One attempt = up to args.rounds rounds. Returns the best round's record."""
    attempt_dir = run_dir / task / (f"attempt_{k}" if tier == "local" else f"{tier}_attempt_{k}")
    messages = [{"role": "user", "content": build_prompt(task, conventions, args.show_judge)}]
    history = []
    previous_reply = None
    best = best_key = None
    best_round = 0
    total_seconds = 0.0
    total_tokens = None
    total_cost = 0.0
    stop_reason = "last_round"

    for r in range(1, args.rounds + 1):
        workdir = attempt_dir / f"round_{r}"
        workdir.mkdir(parents=True, exist_ok=True)
        (workdir / "prompt.txt").write_text(messages[-1]["content"])
        (workdir / "messages.json").write_text(json.dumps(messages, indent=2))

        temperature = args.temperature
        if r > 1 and args.repair_temperature is not None:
            temperature = args.repair_temperature
        started = time.monotonic()
        reply, tokens, prompt_tokens, cost = call_model(args, messages, temperature)
        seconds = round(time.monotonic() - started, 1)

        rec, extra = evaluate(args, task, reply, workdir)
        same = r > 1 and same_reply(reply, previous_reply)
        previous_reply = reply
        rec.update(task=task, attempt=k, round=r, seconds=seconds,
                   completion_tokens=tokens, prompt_tokens=prompt_tokens,
                   cost_usd=round(cost, 6), temperature=temperature,
                   same_reply=same, tier=tier)
        with open(run_dir / "rounds.jsonl", "a") as f:
            f.write(json.dumps(rec) + "\n")
        history.append({"round": r, "status": rec["status"], "passed": rec.get("passed"),
                        "norm_fmt": rec["norm_fmt"], "verified": rec["verified"],
                        "same_reply": same})
        total_seconds += seconds
        total_cost += cost
        if tokens is not None:
            total_tokens = (total_tokens or 0) + tokens
        if args.rounds > 1:
            note = "  (same reply as before)" if same else ""
            print(f"      round {r}: {rec['status']:<10} verified {rec['verified']}"
                  f"  {seconds}s{note}", flush=True)

        key = rank_key(rec)
        if best is None or key > best_key:
            best, best_key, best_round = rec, key, r
        if is_done(rec):
            stop_reason = "done"
            break
        if r == args.rounds:
            stop_reason = "last_round"
            break
        if same and getattr(args, "stop_on_same", False):
            stop_reason = "same_reply"
            print("      stop: same code as the round before", flush=True)
            break
        budget = getattr(args, "attempt_budget", 0) or 0
        if budget and total_seconds >= budget:
            stop_reason = "budget"
            print(f"      stop: attempt budget used ({round(total_seconds)}s >= {budget:g}s)", flush=True)
            break
        feedback = build_feedback(rec, extra, workdir, args)
        messages = [messages[0], {"role": "assistant", "content": reply},
                    {"role": "user", "content": feedback}]

    final = dict(best)
    final.pop("round", None)
    final.update(best_round=best_round, rounds_used=len(history),
                 rounds_max=args.rounds, history=history,
                 seconds=round(total_seconds, 1), completion_tokens=total_tokens,
                 cost_usd=round(total_cost, 6), tier=tier, stop_reason=stop_reason)
    return final


# ----------------------------------------------------------------- summary --

STATUSES = ("no_code", "no_compile", "fail", "sanitizer", "timeout",
            "crash", "pass")


def median(values):
    values = [v for v in values if v is not None]
    return statistics.median(values) if values else None


def show(v):
    return "-" if v is None else (f"{v:g}" if isinstance(v, float) else str(v))


def print_attempt(rec, args):
    score = f"{rec['passed']}/{rec['total']}" if rec.get("total") else "-"
    print(f"    best: {rec['status']:<10} score {score:<7} norm_raw {show(rec['norm_raw'])}"
          f" norm_fmt {show(rec['norm_fmt'])}  verified {rec['verified']}"
          f"  round {rec['best_round']}/{rec['rounds_used']}"
          f"  {rec['seconds']}s  {rec['detail'][:50]}")
    if SPENT["in"] or SPENT["out"]:
        print(f"    cloud cost so far: ${SPENT['usd']:.4f} of ${args.max_spend:.2f}", flush=True)


def cloud_args(args):
    """The settings of the cloud tier, as a copy of args."""
    c = copy.copy(args)
    c.provider, c.model = "anthropic", args.cloud_model
    c.price_in, c.price_out = args.cloud_price_in, args.cloud_price_out
    c.thinking, c.effort = args.cloud_thinking, args.cloud_effort
    c.max_tokens, c.rounds = args.cloud_max_tokens, args.cloud_rounds
    c.no_temperature = True
    return c


def run_escalating(args, cargs, run_dir, task, conventions, results_path):
    """Local model first; the cloud model only if no local attempt is verified.
    Each tier stops at its first verified attempt. Returns one summary row."""
    row = {"task": task, "solved_by": "none", "local": 0, "cloud": 0, "cloud_usd": 0.0}
    for tier, a, n in (("local", args, args.attempts), ("cloud", cargs, args.cloud_attempts)):
        for k in range(1, n + 1):
            print(f"[{task} {tier} {k}/{n}] asking the model...", flush=True)
            try:
                rec = run_attempt(a, run_dir, task, k, conventions, tier)
            except ApiError as e:
                sys.exit(f"cloud API error: {e}")
            except OSError as e:
                sys.exit(f"could not reach the model at {a.server}: {e}\n"
                         "Is llama-server running?")
            with open(results_path, "a") as f:
                f.write(json.dumps(rec) + "\n")
            print_attempt(rec, args)
            row[tier] += 1
            row["cloud_usd"] += rec.get("cost_usd") or 0.0
            if rec["verified"]:
                row["solved_by"] = tier
                return row
    return row


def escalation_summary(rows):
    lines = [f"{'task':<24}{'solved by':<11}{'local tries':>12}{'cloud tries':>12}{'cloud $':>10}",
             "-" * 69]
    for r in rows:
        lines.append(f"{r['task']:<24}{r['solved_by']:<11}{r['local']:>12}{r['cloud']:>12}"
                     f"{r['cloud_usd']:>10.4f}")
    n = len(rows)
    by = {k: sum(1 for r in rows if r["solved_by"] == k) for k in ("local", "cloud", "none")}
    went = sum(1 for r in rows if r["cloud"])
    lines += ["", f"tasks: {n}   solved by the local model: {by['local']}   "
                  f"solved by the cloud: {by['cloud']}   unsolved: {by['none']}",
              f"share of tasks that needed the cloud: {went}/{n}"
              + (f" ({100 * went // n}%)" if n else ""),
              f"cloud cost: ${sum(r['cloud_usd'] for r in rows):.4f}"]
    if by["cloud"]:
        lines.append(f"cloud cost per task the cloud solved: "
                     f"${sum(r['cloud_usd'] for r in rows) / by['cloud']:.4f}")
    return "\n".join(lines)


def summarize(records):
    totals = {}
    for r in records:
        if r.get("total"):
            totals[r["task"]] = r["total"]
    lines = []
    head = (f"{'task':<8}{'n':>3}  " + " ".join(f"{s:>10}" for s in STATUSES)
            + f"  {'score':>6} {'norm_raw':>9} {'norm_fmt':>9} {'verified':>9}")
    lines.append(head)
    lines.append("-" * len(head))
    for task in sorted({r["task"] for r in records}):
        rs = [r for r in records if r["task"] == task]
        counts = {s: sum(1 for r in rs if r["status"] == s) for s in STATUSES}
        t = totals.get(task)
        scores = [(r["passed"] / t if t else 0) for r in rs]
        mean_score = f"{100 * sum(scores) / len(scores):.0f}%" if scores else "-"
        lines.append(
            f"{task:<8}{len(rs):>3}  "
            + " ".join(f"{counts[s]:>10}" for s in STATUSES)
            + f"  {mean_score:>6} {show(median([r['norm_raw'] for r in rs])):>9}"
            + f" {show(median([r['norm_fmt'] for r in rs])):>9}"
            + f" {sum(1 for r in rs if r.get('verified')):>6}/{len(rs)}")
    lines.append("")
    lines.append("score = mean share of judge cases passed (0 if it did not compile)")
    lines.append("verified = judge says pass AND code is Norm-clean after c_formatter_42")
    lines.append("with several rounds, each row shows the best round of every attempt")
    lines.extend(by_round_tables(records, totals))
    return "\n".join(lines)


def by_round_tables(records, totals):
    """How many attempts were solved by round 1, by round 2, ...: what each retry adds."""
    rs = [r for r in records if r.get("history")]
    rmax = max((r.get("rounds_max") or 1 for r in rs), default=1)
    if rmax < 2:
        return []
    out = []
    for title, test in (("judge pass", lambda h: h["status"] == "pass"),
                        ("verified", lambda h: h["verified"])):
        out.append("")
        out.append(f"attempts with {title}, counting rounds up to:")
        out.append(f"{'task':<8}{'n':>3}  " + " ".join(f"{'round ' + str(i):>8}" for i in range(1, rmax + 1)))
        for task in sorted({r["task"] for r in rs}):
            tr = [r for r in rs if r["task"] == task]
            cells = []
            for i in range(1, rmax + 1):
                n = sum(1 for r in tr if any(h["round"] <= i and test(h) for h in r["history"]))
                cells.append(f"{n:>8}")
            out.append(f"{task:<8}{len(tr):>3}  " + " ".join(cells))

    out.append("")
    out.append("mean judge score of the best round so far (%), counting rounds up to:")
    out.append(f"{'task':<8}{'n':>3}  " + " ".join(f"{'round ' + str(i):>8}" for i in range(1, rmax + 1)))
    for task in sorted({r["task"] for r in rs}):
        tr = [r for r in rs if r["task"] == task]
        total = totals.get(task)
        cells = []
        for i in range(1, rmax + 1):
            if not total:
                cells.append(f"{'-':>8}")
                continue
            best = [max((h["passed"] or 0) for h in r["history"] if h["round"] <= i) / total
                    for r in tr]
            cells.append(f"{100 * sum(best) / len(best):>7.0f}%")
        out.append(f"{task:<8}{len(tr):>3}  " + " ".join(cells))

    repeats = sum(1 for r in rs for h in r["history"] if h.get("same_reply"))
    repairs = sum(len(r["history"]) - 1 for r in rs)
    if any("same_reply" in h for r in rs for h in r["history"]):
        out.append("")
        out.append(f"repair rounds where the model sent back the same code as before: "
                   f"{repeats} of {repairs}")
    return out


def load_results(run_dir):
    path = Path(run_dir) / "results.jsonl"
    return [json.loads(l) for l in path.read_text().splitlines() if l.strip()]


# -------------------------------------------------------------------- main --

def main(argv=None):
    ap = argparse.ArgumentParser(description="Run tasks through a local model and judge the results.")
    ap.add_argument("--tasks", nargs="*", help="task names (default: all in tasks/)")
    ap.add_argument("--attempts", type=int, default=3, help="attempts per task")
    ap.add_argument("--rounds", type=int, default=3,
                    help="rounds per attempt: 1 = no repair, 3 = up to two repairs (default 3)")
    ap.add_argument("--server", default="http://127.0.0.1:8080", help="llama-server address")
    ap.add_argument("--conventions", help="file with coding rules to put in the prompt")
    ap.add_argument("--show-judge", action="store_true", help="also show the judge file to the model")
    ap.add_argument("--temperature", type=float, default=0.2)
    ap.add_argument("--repair-temperature", type=float, default=None,
                    help="temperature for rounds 2 and up (default: same as --temperature)")
    ap.add_argument("--sanitizer-hints", action="store_true",
                    help="add a hint and the offending line to the feedback for signed overflow errors")
    ap.add_argument("--sanitizer-hints2", action="store_true",
                    help="experiment: more kinds of sanitizer report get a hint, and the lines "
                         "where the memory error happened, was allocated and was freed are quoted")
    ap.add_argument("--norm-hints2", action="store_true",
                    help="quote more Norm errors (for, declarations) and give a worked rewrite for for / too many lines")
    ap.add_argument("--provider", choices=("local", "anthropic"), default="local",
                    help="local = llama-server (default); anthropic = the cloud API")
    ap.add_argument("--model", help="cloud model id (needed with --provider anthropic)")
    ap.add_argument("--api-base", default="https://api.anthropic.com", help="cloud API address")
    ap.add_argument("--api-key-env", default="ANTHROPIC_API_KEY",
                    help="NAME of the environment variable that holds the key (never the key itself)")
    ap.add_argument("--price-in", type=float, help="USD per million input tokens (cloud)")
    ap.add_argument("--price-out", type=float, help="USD per million output tokens (cloud)")
    ap.add_argument("--max-spend", type=float, default=0.50,
                    help="stop the run when the cloud cost reaches this many USD (default 0.50)")
    ap.add_argument("--no-temperature", action="store_true",
                    help="do not send a temperature (for models that refuse it)")
    ap.add_argument("--effort", choices=("low", "medium", "high", "xhigh", "max"),
                    help="cloud: how hard the model works/thinks (default: the model's own default)")
    ap.add_argument("--thinking", choices=("disabled", "adaptive", "between_tools"),
                    help="cloud: thinking mode (disabled is allowed on Haiku 5.5 at effort high or below)")
    ap.add_argument("--list-models", action="store_true",
                    help="print the model ids your key can use, then stop")
    ap.add_argument("--func-budget", action="store_true",
                    help="Norm feedback for too many functions/lines/variables names the "
                         "functions, the ones the header requires and the helpers left")
    ap.add_argument("--escalate", action="store_true",
                    help="local model first, the cloud model only when no local attempt is "
                         "verified; each tier stops at its first verified attempt")
    ap.add_argument("--cloud-model", help="--escalate: the cloud model id")
    ap.add_argument("--cloud-price-in", type=float, help="--escalate: USD per million input tokens")
    ap.add_argument("--cloud-price-out", type=float, help="--escalate: USD per million output tokens")
    ap.add_argument("--cloud-attempts", type=int, default=2, help="--escalate: cloud attempts per task")
    ap.add_argument("--cloud-rounds", type=int, default=3, help="--escalate: rounds per cloud attempt")
    ap.add_argument("--cloud-max-tokens", type=int, default=4000)
    ap.add_argument("--cloud-thinking", choices=("disabled", "adaptive", "between_tools"))
    ap.add_argument("--cloud-effort", choices=("low", "medium", "high", "xhigh", "max"))
    ap.add_argument("--max-tokens", type=int, default=1500)
    ap.add_argument("--gen-timeout", type=int, default=1800, help="seconds to wait for one answer")
    ap.add_argument("--run-timeout", type=int, default=20, help="seconds the judge may run")
    ap.add_argument("--stop-on-same", action="store_true",
                    help="stop an attempt when a repair round returns the same code as before")
    ap.add_argument("--attempt-budget", type=float, default=0,
                    help="seconds per attempt; no new repair round starts after that (0 = off)")
    ap.add_argument("--out", help="output folder (default runs/<timestamp>)")
    ap.add_argument("--label", default="", help="a note stored with the run")
    ap.add_argument("--summary", help="only print the table of an existing run folder")
    args = ap.parse_args(argv)

    if args.summary:
        print(summarize(load_results(args.summary)))
        return 0

    if args.list_models:
        try:
            list_models(args)
        except ApiError as e:
            sys.exit(f"error: {e}")
        return 0
    if args.escalate:
        if args.provider != "local":
            sys.exit("--escalate needs --provider local (the cloud tier uses the --cloud-* options)")
        if not args.cloud_model or args.cloud_price_in is None or args.cloud_price_out is None:
            sys.exit("--escalate needs --cloud-model, --cloud-price-in and --cloud-price-out")
        api_key(args)
    if args.provider == "anthropic":
        if not args.model or args.price_in is None or args.price_out is None:
            sys.exit("--provider anthropic needs --model, --price-in and --price-out "
                     "(prices in USD per million tokens, so the spending cap works)")
        api_key(args)
    if args.rounds < 1:
        sys.exit("--rounds must be at least 1")
    names = args.tasks or task_names()
    for n in names:
        if not (TASKS / n / f"{n}.h").exists():
            sys.exit(f"unknown task '{n}'. Available: {', '.join(task_names())}")
    if not shutil.which("cc"):
        sys.exit("cc (the C compiler) was not found")
    for tool in ("norminette", "c_formatter_42"):
        if not shutil.which(tool):
            print(f"warning: {tool} not found, its columns will show '-'")

    conventions = Path(args.conventions).read_text() if args.conventions else None
    run_dir = Path(args.out) if args.out else ROOT / "runs" / datetime.now().strftime("%Y%m%d-%H%M%S")
    run_dir.mkdir(parents=True, exist_ok=True)
    (run_dir / "run.json").write_text(json.dumps(
        {"args": vars(args), "started": datetime.now().isoformat(timespec="seconds")}, indent=2))
    results_path = run_dir / "results.jsonl"
    print(f"run folder: {run_dir}")
    esc_rows = []

    try:
        for task in names:
            if args.escalate:
                esc_rows.append(run_escalating(args, cloud_args(args), run_dir, task,
                                               conventions, results_path))
                continue
            for k in range(1, args.attempts + 1):
                print(f"[{task} {k}/{args.attempts}] asking the model...", flush=True)
                try:
                    rec = run_attempt(args, run_dir, task, k, conventions)
                except ApiError as e:
                    sys.exit(f"cloud API error: {e}")
                except OSError as e:
                    sys.exit(f"could not reach the model at {args.server}: {e}\n"
                             "Is llama-server running?")
                with open(results_path, "a") as f:
                    f.write(json.dumps(rec) + "\n")
                score = f"{rec['passed']}/{rec['total']}" if rec.get("total") else "-"
                print(f"    best: {rec['status']:<10} score {score:<7} norm_raw {show(rec['norm_raw'])}"
                      f" norm_fmt {show(rec['norm_fmt'])}  verified {rec['verified']}"
                      f"  round {rec['best_round']}/{rec['rounds_used']}"
                      f"  {rec['seconds']}s  {rec['detail'][:50]}")
                if args.provider != "local":
                    print(f"    cloud cost so far: ${SPENT['usd']:.4f} of ${args.max_spend:.2f}", flush=True)
    except SpendLimit as e:
        print(f"\nstopped: spending limit reached ({e}). Results so far are saved.")
    except KeyboardInterrupt:
        print("\nstopped by you (results so far are saved)")
    if args.escalate:
        print()
        print(escalation_summary(esc_rows))
    elif results_path.exists():
        print()
        print(summarize(load_results(run_dir)))
    if args.provider != "local" or args.escalate:
        print(f"cloud cost of this run: ${SPENT['usd']:.4f}  "
              f"({SPENT['in']} input + {SPENT['out']} output tokens, model "
              f"{args.cloud_model if args.escalate else args.model})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
