import subprocess, csv, pathlib
from settings import ROOT, get_setting
 # declare a function
def run_variant(name: str, source: str, setting=None, results_csv=None) -> dict | None:
    setting = setting or get_setting()
    results_csv = pathlib.Path(results_csv) if results_csv is not None else setting.results
    # write source to kernels/gemm/gemm_{name}.cpp
    kernel_path = ROOT / "kernels/gemm"
    (kernel_path / f"gemm_{name}.cpp").write_text(source)   

    results = subprocess.run(
        ["make", "bench", "KERNEL=gemm", f"VARIANT={name}",
         f"SETTING={setting.name}", f"CSV={results_csv.as_posix()}", "VITIS_DEFAULT=0"],
        cwd=ROOT, capture_output=True, text=True,
    )

    if results.returncode != 0:
        print(f"Error running variant {name}: {results.stdout}\n{results.stderr}")
        return None
    
    with open(results_csv, newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["label"] == f"gemm_{name}"]
    return rows[-1] if rows else None


if __name__ == "__main__":
    src = pathlib.Path("kernels/gemm/gemm_opt2.cpp").read_text()
    print(run_variant("test", src))