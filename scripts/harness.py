# harness.py
# The LLM optimization loop: build the prompt, ask the model, extract the code,
# skip duplicates, synthesize, and keep the best valid kernel.
# Usage: py scripts/harness.py [full | metrics_only] [--setting NAME] [--iters N]

# Part 1: imports
import argparse
import csv
import json
import re
from pathlib import Path
from datetime import datetime


from llm_client import ModelCallError, NUM_PREDICT, ask, save_counts
from run_variant import BenchTimeout, run_variant
from settings import DEFAULT_SETTING, SETTINGS, get_setting, header_context



# Part 2: file paths
ROOT = Path(__file__).resolve().parent.parent # repo root

START_KERNEL = ROOT/"kernels/gemm/gemm.cpp"
PROMPT = ROOT/"prompts/gemm_optimize.txt"
START_LABEL = "gemm_unopt"


def build_dir(name, setting):
    return ROOT / "build" / f"{setting.name}_gemm_gemm_{name}"


# Part 3: extract_code(reply) -> code string or None
def extract_code(reply):
    """Return the code inside the first ```cpp block, or None if there isn't one."""
    match = re.search(r"```(?:cpp|c\+\+)?[ \t]*\n(.*?)```", reply, re.DOTALL)
    return match.group(1).strip() if match else None

def normalize(code):
    """Strip comments and whitespace so kernels that differ only cosmetically count as the same."""
    code = re.sub(r"//.*", "", code)                         # remove // comments
    code = re.sub(r"/\*.*?\*/", "", code, flags=re.DOTALL)   # remove /* */ comments
    return re.sub(r"\s+", "", code)                          # remove all whitespace

def has_interface_pragma(code):
    """Detect interface overrides before building a default-interface candidate."""
    code = re.sub(r"\\\n", "", code)
    code = re.sub(r"/\*.*?\*/", " ", code, flags=re.DOTALL)
    return bool(re.search(r"^\s*#\s*pragma\s+HLS\s+INTERFACE\b", code,
                          flags=re.MULTILINE | re.IGNORECASE))


def get_change(code):
    """Return the model's one-line description of its change, from a '// CHANGE:' comment."""
    match = re.search(r"//\s*CHANGE:\s*(.*)", code)
    return match.group(1).strip()[:120] if match else "no description given"

# Part 4: find_row(label) -> the results.csv row with that label
def find_row(label, results_csv):
    """Return the most recent results.csv row whose label matches, as a dict."""
    if not results_csv.exists():
        return None
    with open(results_csv, newline="", encoding="utf-8") as f:
        rows = [r for r in csv.DictReader(f) if label in r.values()]
    return rows[-1] if rows else None

def format_metrics(row):
    return "\n".join(f"{key}: {value}" for key, value in row.items())

def get_warnings(name, setting):
    """Return the useful lines from this run's HLS log, or "" if there's no log."""
    log_path = build_dir(name, setting)/"hls"/"hls.log"
    if not log_path.exists():
        return ""
    kept =[]
    for line in log_path.read_text(encoding = "utf-8", errors = "ignore").splitlines():
        if "WARNING" in line or "ERROR" in line or "Pipelining result" in line or "Loop Constraint Status" in line:
            kept.append(line[:300])
    return "\n".join(kept)

def get_failure_reason(name, setting):
    """Return the first compiler error from this run's csim log, cleaned of the file path."""
    log_path = build_dir(name, setting)/"hls"/"csim"/"report"/"gemm_csim.log"
    if not log_path.exists():
        return "No csim log found."
    for line in log_path.read_text(encoding = "utf-8", errors = "ignore").splitlines():
        if "mismatches" in line:
            return line.strip()[:300]
        if "error:" in line:
            return line.split("/")[-1][:300]

    return "No error found in csim log."

def failure_type(name, setting):
    """Say why a kernel produced no CSV row: tool_error, wrong_result, compile_error, or synth_fail."""
    log_path = build_dir(name, setting)/"hls"/"csim"/"report"/"gemm_csim.log"
    if not log_path.exists():
        return "tool_error"      # csim never ran: a setup problem, not the model
    log = log_path.read_text(encoding="utf-8", errors="ignore")
    if "mismatches" in log:      # checked first: a wrong-result log also has ERROR lines
        return "wrong_result"
    if "error:" in log:
        return "compile_error"
    return "synth_fail"          # csim passed, so synthesis must have failed

def classify(row, setting=None):
    """Return 'build_fail', 'over_limit', 'timing_fail', or 'ok' for a run_variant result."""
    setting = setting or get_setting()
    if row is None:
        return "build_fail"
    if any(float(row[resource]) > limit for resource, limit in setting.limits.items()):
        return "over_limit"
    if float(row["estimated_period_ns"]) > setting.period:
        return "timing_fail"
    return "ok"

# Part 5: build_prompt(kernel, metrics) -> the filled-in prompt

def build_prompt(kernel, metrics, warnings="", history="", setting=None):
    setting = setting or get_setting()
    text = PROMPT.read_text(encoding="utf-8")
    text = text.replace("{device}", setting.device)
    text = text.replace("{part}", setting.part)
    text = text.replace("{clock_mhz}", f"{1000 / setting.period:g}")
    if setting.name == "zcu106_int8_n64":
        text = text.replace(" MHz target clock", f" MHz ({setting.period:g} ns) target clock")
        text = text.replace(
            "2. Hard rules\n",
            "2. Hard rules\n"
            "* Keep the default block-RAM interface. Do not add m_axi or s_axilite pragmas.\n",
        )
    for resource, limit in setting.limits.items():
        text = text.replace("{" + resource + "_limit}", f"{limit:,}" if resource in ("lut", "ff") else str(limit))
    uram = f"\n* URAM: no more than {setting.limits['uram']}" if "uram" in setting.limits else ""
    text = text.replace("{uram_limit_line}", uram)
    text = text.replace("{header}", header_context(setting))
    text = text.replace("{kernel}", kernel)
    text = text.replace("{metrics}", metrics)
    text = text.replace("{warnings}", warnings)
    text = text.replace("{history}", history)
    return text

# Part 6: main() -> run one iteration
def main():
    parser = argparse.ArgumentParser(description="Run one greedy LLM optimization experiment.")
    parser.add_argument("condition", nargs="?", choices=("full", "metrics_only"), default="full")
    parser.add_argument("--setting", choices=SETTINGS, default=DEFAULT_SETTING)
    parser.add_argument("--iters", type=int, help="Override the setting's iteration count")
    parser.add_argument("--seed", type=int, help="Ollama seed for this run")
    parser.add_argument("--output-root", type=Path,
                        help="Isolate test CSV and logs under this directory")
    args = parser.parse_args()
    setting = get_setting(args.setting)
    n_iters = setting.iters if args.iters is None else args.iters
    if n_iters < 1:
        parser.error("--iters must be at least 1")
    if setting.seeded and args.seed is None:
        parser.error("--seed is required for " + setting.name)
    condition = args.condition
    output_root = args.output_root.resolve() if args.output_root else None
    results_csv = output_root / "results.csv" if output_root else setting.results
    log_dir = output_root / "llm_logs" if output_root else setting.logs
    legacy_csv = ROOT / "results/results.csv"
    if results_csv.resolve() == legacy_csv.resolve():
        parser.error("--output-root must not target the legacy results/results.csv")
    run_id = datetime.now().strftime("%Y%m%d_%H%M") + "_" + setting.name + "_" + condition
    print("Run ID:", run_id)

    # Starting state
    current_row = find_row(START_LABEL, results_csv)

    if current_row is None:
        raise SystemExit(f"No row labeled {START_LABEL} in {results_csv}. Synthesize the unoptimized baseline first.")

    current_code = START_KERNEL.read_text(encoding="utf-8")
    current_warnings = get_warnings("unopt", setting)
    print("Start warnings length:", len(current_warnings))  # 0 means get_warnings can't find hls.log (Fix 2)
    history = []
    seen = {normalize(current_code): "the starting kernel"}

    log_dir.mkdir(parents=True, exist_ok=True)
    print("Setting:", setting.name, "Limits:", setting.limits, "Clock:", setting.period)
    print("Results:", results_csv, "Logs:", log_dir, "Iterations:", n_iters)
    (log_dir / f"{run_id}_run.json").write_text(json.dumps({
        "setting": setting.name, "part": setting.part, "period_ns": setting.period,
        "dtype": setting.dtype, "n": setting.n, "iters": n_iters,
        "num_ctx": setting.num_ctx, "seed": args.seed, "num_predict": NUM_PREDICT, "temperature": 0.8,
        "limits": setting.limits, "results_csv": str(results_csv), "log_dir": str(log_dir),
    }, indent=2) + "\n", encoding="utf-8")

    for i in range(1, n_iters + 1):
        name = f"{run_id}_iter{i}"
        print(f"\n=== {name} ===")

        if condition == "full":
            warnings_text = current_warnings
            history_text = "\n".join(history)
        else:
            warnings_text = ""
            history_text = ""

        prompt = build_prompt(current_code, format_metrics(current_row),
                              warnings_text, history_text, setting)

        (log_dir / f"{name}_prompt.txt").write_text(prompt, encoding="utf-8")
        attempt_seed = None if args.seed is None else args.seed * 1000 + i
        print("Asking model...")
        try:
            reply = ask(prompt, num_ctx=setting.num_ctx, seed=attempt_seed,
                        request_log=log_dir / f"{name}_request.json")
        except ModelCallError as error:
            detail = " ".join(str(error).split())
            summary = f'iter{i}: "model request" -> {error.status}: {detail}'
            history.append(summary)
            print(summary)
            if error.status == "tool_error":
                raise SystemExit(1) from None
            continue
        (log_dir / f"{name}_reply.txt").write_text(reply, encoding="utf-8")
        save_counts(log_dir / f"{name}_counts.json")

        code = extract_code(reply)
        if code is None:
            row, status = None, "no_code"
        elif setting.name == "zcu106_int8_n64" and has_interface_pragma(code):
            row, status = None, "interface_override"
        elif normalize(code) in seen:
            row, status = None, "duplicate"
        else:
            print("Synthesizing...")
            try:
                row = run_variant(name, code, setting, results_csv)
            except BenchTimeout:
                row, status = None, "timeout"
            else:
                status = classify(row, setting)
            if status == "build_fail":
                status = failure_type(name, setting)
                if status == "tool_error":
                    raise SystemExit(f"{name}: csim never ran. Fix the setup, then rerun.")

        # One-line summary for history and the screen
        change = get_change(code) if code else "no code"
        if status == "duplicate":
            summary = f'iter{i}: "{change}" -> duplicate of {seen[normalize(code)]}, not synthesized'
        elif row is None:
            if status in ("wrong_result", "compile_error", "synth_fail"):
                summary = f'iter{i}: "{change}" -> {status}: {get_failure_reason(name, setting)}'
            else:
                summary = f'iter{i}: "{change}" -> {status}'
        else:
            summary = (f'iter{i}: "{change}" -> {status}, latency {row["latency_max"]}, '
                       f'DSP {row["dsp"]}, LUT {row["lut"]}, '
                       f'est. clock {row["estimated_period_ns"]} ns')
        history.append(summary)
        print(summary)

        # Remember this kernel so a repeat is caught next time
        if code and status != "duplicate":
            seen[normalize(code)] = f"iter{i} ({status})"

        # Greedy: accept only a valid improvement
        if status == "ok" and float(row["latency_max"]) < float(current_row["latency_max"]):
            current_code = code
            current_row = row
            current_warnings = get_warnings(name, setting)
            print("Accepted as new current kernel.")

    print("\nBest result:", format_metrics(current_row))

if __name__ == "__main__":
    main()
