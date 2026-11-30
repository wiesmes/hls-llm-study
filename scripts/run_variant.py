import csv
import os
import pathlib
import signal
import subprocess
import tempfile

from settings import ROOT, get_setting

BENCH_TIMEOUT_SECONDS = 3600


class BenchTimeout(Exception):
    pass


def stop_bench_tree(process):
    if os.name == "nt":
        stopped = subprocess.run(
            ["taskkill.exe", "/T", "/F", "/PID", str(process.pid)],
            capture_output=True, text=True,
        )
        if stopped.returncode != 0 and process.poll() is None:
            raise RuntimeError(f"Could not stop benchmark tree: {stopped.stderr.strip()}")
        process.wait(timeout=15)
        running = subprocess.run(
            ["tasklist.exe", "/FO", "CSV", "/NH"],
            check=True, capture_output=True, text=True,
        )
        bench_images = {"make.exe", "mingw32-make.exe", "vitis_hls.exe", "vitis-run.exe"}
        remaining = [row[:2] for row in csv.reader(running.stdout.splitlines())
                     if row and row[0].lower() in bench_images]
        if remaining:
            raise RuntimeError(f"Benchmark processes still running after timeout: {remaining}")
    else:
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        process.wait(timeout=15)


def run_bench(command):
    timeout = int(os.environ.get("HLS_BENCH_TIMEOUT_SECONDS", BENCH_TIMEOUT_SECONDS))
    if timeout < 1:
        raise ValueError("HLS_BENCH_TIMEOUT_SECONDS must be positive")
    # A file avoids waiting on pipes inherited by the Windows tool processes.
    with tempfile.TemporaryFile(mode="w+t", encoding="utf-8", errors="replace") as output:
        with subprocess.Popen(
            command, cwd=ROOT, stdout=output, stderr=subprocess.STDOUT,
            start_new_session=os.name != "nt",
        ) as process:
            try:
                process.wait(timeout=timeout)
            except subprocess.TimeoutExpired:
                stop_bench_tree(process)
                print(f"Benchmark timeout after {timeout}s. "
                      "The benchmark process tree was stopped.")
                raise BenchTimeout from None
        output.seek(0)
        return subprocess.CompletedProcess(command, process.returncode, output.read())


def run_variant(name: str, source: str, setting=None, results_csv=None) -> dict | None:
    setting = setting or get_setting()
    results_csv = pathlib.Path(results_csv) if results_csv is not None else setting.results
    # write source to kernels/gemm/gemm_{name}.cpp
    kernel_path = ROOT / "kernels/gemm"
    (kernel_path / f"gemm_{name}.cpp").write_text(source)   

    results = run_bench(
        ["make", "bench", "KERNEL=gemm", f"VARIANT={name}",
         f"SETTING={setting.name}", f"CSV={results_csv.as_posix()}", "VITIS_DEFAULT=0"],
    )

    if results.returncode != 0:
        print(f"Error running variant {name}: {results.stdout}")
        return None
    
    with open(results_csv, newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["label"] == f"gemm_{name}"]
    return rows[-1] if rows else None


if __name__ == "__main__":
    src = pathlib.Path("kernels/gemm/gemm_opt2.cpp").read_text()
    print(run_variant("test", src))