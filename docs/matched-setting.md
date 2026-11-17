# Matched-setting experiments

Work on branch `matched-setting` in the isolated `.matched-setting` worktree.
The original checkout and its historical results/logs are not moved or rewritten.

| Setting | Part | Inputs / sums | N | Clock | Default attempts |
| --- | --- | --- | --- | --- | --- |
| z7020_int16_n32 (default) | xc7z020clg400-1 | int16 / int32 | 32 | 10 ns | 10 |
| zcu106_int8_n32 | xczu7ev-ffvc1156-2-e | int8 / int32 | 32 | 10 ns | 15 |

`scripts/settings.py` is the experiment configuration registry. The header also
has standalone C++ fallbacks for Setting A when compiling outside Make.

## Git Bash commands

```bash
cd /c/Users/wwa228/Desktop/hls-llm-study/.matched-setting
export PATH="$PATH:/c/Program Files (x86)/GnuWin32/bin:/c/AMDDesignTools/2025.2/Vitis/bin"

# Create the unoptimized starting row before running a new setting.
make bench SETTING=z7020_int16_n32 LABEL=gemm_unopt
py scripts/harness.py full --setting z7020_int16_n32
py scripts/harness.py metrics_only --setting z7020_int16_n32 --iters 1

# Optional third batch argument; the old two-count syntax still selects A.
bash scripts/run_batch.sh 4 3 z7020_int16_n32
```

No batch is started by creating or testing this code. Before running Setting B,
the administrator must install/enable its part and the study owner must confirm
it is installed. These commands are for that later verification:

```bash
make bench SETTING=zcu106_int8_n32 LABEL=gemm_unopt
make bench SETTING=zcu106_int8_n32 VARIANT=opt1
make bench SETTING=zcu106_int8_n32 VARIANT=opt2
make bench SETTING=zcu106_int8_n32 VITIS_DEFAULT=1
# After checking the device Available row against settings.py:
py scripts/harness.py full --setting zcu106_int8_n32
bash scripts/run_batch.sh 4 3 zcu106_int8_n32
```

Every build runs C simulation before synthesis. `VITIS_DEFAULT=1` permits only
the unmodified source and defaults to the `gemm_vitis_default` label. All LLM
candidate builds explicitly set `VITIS_DEFAULT=0`; their automatic pipelining
remains disabled. Make also accepts explicit `PART`, `PERIOD`, `N`, and `DTYPE`
overrides, but those overrides should not be mixed into a named study setting.

## Output locations

- CSV: `results/<setting>/results.csv`.
- Prompts, replies, counts, and run configuration: `logs/llm_logs/<setting>/`.
- Batch summaries: `results/<setting>/batch_log.txt`.
- Batch transcripts: `logs/batch/<setting>/`.
- Components: `build/<setting>_gemm_<label>/`, always one level under `build/`.
- `--output-root results/smoke_test` instead writes the CSV and an `llm_logs/`
  subdirectory under `results/smoke_test/`. It must already contain a
  `gemm_unopt` starting row. It refuses the legacy `results/` directory.

The prompt originally named the FPGA, part, clock, and resource limits. Those
values now use settings placeholders. Matrix size and integer types already
come from the included header context; no new prose was added for them.
Setting A's rendered template/header remain identical to the original when
kernel, metrics, warnings, and history are the same. Setting B adds its URAM
limit to the existing resource list. The only condition-dependent prompt
blocks remain warnings and history.

## Verification status

Setting A opt2 passed C simulation and synthesis: 1,032 cycles, top-level
interval 1,024, 32 DSP, 823 LUT, 1,746 FF, 0 BRAM_18K. Setting B stopped at
`set_part` because xczu7ev-ffvc1156-2-e is not installed; no Setting B CSim,
synthesis, or Available-row validation has been completed.

Vitis path diagnosis showed that restricted execution lost the Desktop path
component in Tcl pwd/file normalization, while unrestricted execution retained
it. Make now supplies absolute project/source/testbench/script paths and Tcl
uses them directly, retaining the project-working-directory workaround.

## Setting A smoke test (2026-11-17)

Exactly one real LLM attempt was run, with no batch:

```bash
py scripts/harness.py metrics_only --setting z7020_int16_n32 --iters 1 --output-root results/smoke_test
```

The isolated CSV was initialized with only the historical Setting A `gemm_unopt`
row (165,953 cycles), read from the existing CSV without editing it. The test run
`20261117_1620_z7020_int16_n32_metrics_only` exited 0, passed CSim/synthesis,
and accepted its candidate: 43,073 cycles, top-level interval 43,074, 4 DSP,
338 LUT, 183 FF, 0 BRAM_18K, estimated period 6.471 ns.

Run metadata confirmed the Setting A limits (220 DSP, 280 BRAM_18K, 53,200 LUT,
106,400 FF), a 10 ns clock and one iteration. Token counts were 1,022 input and
186 output tokens. Artifacts are under `results/smoke_test/`: `results.csv`,
`llm_logs/`, `harness.log`, and `verification.json`. SHA-256 comparisons confirmed
both the main-checkout and worktree legacy `results/results.csv` files were
unchanged. These local smoke artifacts are excluded from the study results and
are not included in the code commit. Four offline unit tests and the batch
script's Bash syntax check passed. Setting B hardware verification is pending.
