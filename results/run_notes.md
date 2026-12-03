# Run comparability notes

Recorded 2026-11-16 (America/New_York).

- Source base commit: `ad9151925c4d6e49c8db7b7bc5c520cdc18e9740`.
  The implementation commit containing these notes also captures the previously
  uncommitted harness behavior used for the November runs. No new search-loop
  decisions were added; the new harness edits only save response token counts.
- Ollama client and historical server version: `0.40.15`.
- Model: `qwen2.5-coder:7b`; local manifest ID
  `4aaba1ee422af93aad53ecbdfc8a159770cf254a9950b7a4304cf9ee3555ef31`
  (short ID `4aaba1ee422a`). `ollama list` could not be queried because the server
  was stopped; the ID was calculated from its on-disk manifest instead.
- Temperature: `0.8`; context window (`num_ctx`): `4096`.
  Both are confirmed in historical per-request server logs and are now explicit
  request options. No seed is set. Historical random seeds were not recorded.
- All 30 saved prompts fit the context window; corresponding server requests
  recorded `truncated = 0`. New responses save `prompt_eval_count` and `eval_count`
  in an attempt-specific `_counts.json` beside the prompt and reply.
- Full and metrics_only retain the same template, model settings, starting state,
  and search rules; only warnings/history blocks differ between conditions.

| Existing run | Decision | Reason |
| --- | --- | --- |
| 20261112_1425_full | counted | Same supported working-code version and confirmed settings; no prompt truncation. Best valid latency remains 16,395 cycles. Attempt 10 qualification below. |
| 20261113_1626_full | counted | Same supported working-code version and confirmed settings; no prompt truncation. Best valid latency 16,395 cycles. Wrong-result and duplicate attempts remain part of the ten-attempt budget. |
| 20261113_1721_metrics_only | counted | Same supported working-code version and confirmed settings; no prompt truncation. Best valid latency 1,361 cycles. Wrong-result attempt remains part of the ten-attempt budget. |

## Attempt 10 synthesis retry

`20261112_1425_full`, attempt 10, passed CSim originally, but its original synthesis
log ended mid-process without a completed result. This attempt is recorded as a
synthesis failure in the original run and again on the 2026-11-16 re-run. The
November 12 run is counted. Its saved kernel was re-run on
2026-11-16, without any LLM call, using the unchanged Makefile/Tcl flow:

```bash
export PATH="$PATH:/c/Program Files (x86)/GnuWin32/bin:/c/AMDDesignTools/2025.2/Vitis/bin"
make bench KERNEL=gemm VARIANT=20261112_1425_full_iter10
```

The harness label is `gemm_20261112_1425_full_iter10`. The retry failed (make exit
code 2): Vitis resolved the component path to
`C:/Users/wwa228/hls-llm-study/build/gemm_gemm_20261112_1425_full_iter10` and failed
with permission denied while trying to create that directory. This was a setup
failure before CSim/synthesis, not evidence of an invalid kernel. Per the study
owner's instruction it is recorded as a synthesis failure, with this qualification.
No metrics row was appended and the attempt is not accepted. The current best
remains 16,395 cycles; no completed measurements exist to test against the fit
limits (53,200 LUT, 106,400 FF, 220 DSP, 280 BRAM_18K, 10 ns).

The retry transcript is `results/20261112_1425_full_iter10_resynthesis.log`.
Counting this run is explicitly requested by the study owner despite the
unresolved original synthesis outcome. At the time of that retry, the batch had
not been started.

## Batch launch

- Batch started 2026-11-16T16:23:45-05:00 (EST), using commit
  `3d2186fee9ca50ddd222192c546d167a7652f012`, with
  `bash scripts/run_batch.sh 4 3` in a separate persistent Git Bash window.
  The user confirmed sleep while plugged in was set to Never. No existing
  harness, batch, make, or Vitis process was running before launch.
- First run: `20261116_1623_metrics_only`. Attempt 1 saved a non-empty reply
  and token counts (`prompt_eval_count: 1022`, `eval_count: 197`), completed
  synthesis, and was accepted: 16,395 cycles, 1,484 LUT, 1,621 FF, 32 DSP,
  0 BRAM_18K, estimated period 6.471 ns. The batch continued to attempt 2.

20261116_1623_metrics_only: PC was put to sleep during attempt 2's synthesis (about 16:28 to 17:35 EST). The run resumed in the same process; attempt 2's result (16,395 cycles, matching attempt 1's design) is unaffected.

## 2026-11-27 model verification (America/New_York)

- Manifest file SHA-256: `4aaba1ee422af93aad53ecbdfc8a159770cf254a9950b7a4304cf9ee3555ef31`.
  The manifest was last modified on 2026-11-12 at 13:38 EST, before the first
  counted run (`20261112_1425_full`).
- `ollama list` reports ID `dae161e27b0e` for `qwen2.5-coder:7b` (7.6B parameters,
  `Q4_K_M` quantization).
- Ollama is now `0.40.16`. The earlier counted runs used `0.40.15`.

## 2026-11-27 synthesis timeout (America/New_York)

Any synthesis attempt that runs longer than 60 minutes is stopped and counted as
`synth_fail`. This rule applies to all counted runs and matches the planned
main-experiment timeout.

Run `20261127_1300_full`, attempt 1, started synthesis at about 13:02 EST.
At 15:10 EST, `vitis_hls` was still using CPU, with about 4,282 CPU seconds
and rising. The synthesis was stopped at `2026-11-27T16:04:39.0165132-05:00`.
The harness recorded `synth_fail` in the iteration 2 prompt history.
The kernel is saved at `kernels/gemm/gemm_20261127_1300_full_iter1.cpp`.
Its CHANGE was “Loop unrolling and pipelining” with complete
`ARRAY_PARTITION` on A, B and C and `PIPELINE II=4`.


## 2026-11-30 study closeout (America/New_York)

- The November 27 batch launched at 12:14:55 EST. The first run started at
  12:15:10 EST and the final run ended at 18:04:17 EST on November 27.
  Command: `bash scripts/run_batch.sh 2 2`. Source commit:
  `1ef90a297bed299925042d176164fb6f55b97523`. Ollama: `0.40.16`.
  Reported model ID: `dae161e27b0e`. Manifest SHA-256 prefix: `4aaba1ee422a`
  (full hash above). All four runs exited 0.
- The November 16 batch was stopped manually after three complete runs.
  Its partial fourth run, `20261117_1342_full`, is excluded from the study.

### Timeout audit for the ten counted runs

Attempt intervals were estimated from successive prompt file modification
times, using the batch end time for the final attempt where available.
Three intervals exceeded 60 minutes.

| Run and attempt | Estimated interval | Recorded outcome | Best feasible latency if counted as synth_fail |
| --- | ---: | --- | --- |
| `20261116_1623_metrics_only`, attempt 2 | 72.28 min | Feasible at 16,395 cycles. The PC slept about 67 minutes. HLS reported 1 min 18 s for synthesis. | Unchanged at 4,369 cycles. The measured synthesis was below the cutoff. |
| `20261116_1842_metrics_only`, attempt 2 | 1,101.39 min | Synthesized at 812 cycles, over the DSP, LUT and FF limits. HLS reported 18 h 16 min 44 s for synthesis. | Unchanged at 4,713 cycles. |
| `20261127_1300_full`, attempt 1 | 185.09 min | Stopped at 16:04:39 EST and recorded as `synth_fail`. No metrics row. | Unchanged at the 165,953-cycle `gemm_unopt` baseline. |

All other measurable intervals were below 60 minutes. Attempt 10 of
`20261112_1425_full`, `20261113_1626_full`, and
`20261113_1721_metrics_only` had no batch end timestamp for this estimate.

## 2026-11-30 ZCU106 matched setting (America/New_York)

- Counted 32x32 INT16 Zynq-7020 runs used the old testbench, including
  its symmetric A input. The ZCU106 INT8 testbench compares every output
  against a software reference for two fixed-seed input sets, each using
  the full INT8 range in both matrices.
- `zcu106_int8_n64` uses `qwen2.5-coder:7b` at temperature 0.8 with
  `num_ctx=8192`. Run k in each condition uses Ollama seed k (1 through 5).
  Each attempt within a run uses the same seed.
- The harness gives each `make bench` invocation 3,600 seconds and records
  an expired attempt as `timeout` after stopping the build process tree.

## 2026-12-02 ZCU106 batch exclusion and model request fixes

All ZCU106 batch runs from November 30 through December 1 are excluded.
Every attempt in a run reused the same seed, and repeated metrics_only
prompts often returned byte-identical replies. Attempt 9 of
`20261201_1135_zcu106_int8_n64_metrics_only` raised a 600-second Ollama
read timeout and ended the run. A read timeout also ended the seed-2 full run.

- Keep base seeds 1 through 5 per condition. Attempt n sends
  `base_seed * 1000 + n` so repeated prompts can receive a different sample.
- Cap generation at `num_predict=2048` and save request options per attempt.
- Record model timeouts as `llm_timeout` and other request failures as
  `llm_error`. Each counts as a failed attempt and the run continues.
  A refused connection ends the run as `tool_error`.

## 2026-12-03 ZCU106 timeout diagnosis and power settings

- Ollama ran on the CPU at 3.05 to 5.53 generated tokens per second. The laptop
  has Intel Iris Xe graphics and no NVIDIA GPU. Comparing `num_ctx=4096` with
  `8192` showed no consistent speed difference across the measurements.
- The Ollama request timeout is now 1,800 seconds. Generating a full 2,048-token
  reply at 3.05 tokens per second can take over 11 minutes before prompt
  evaluation and model loading are included. Request timeouts still count as
  `llm_timeout`.
- The November 30 to December 1 batch ran partly on battery. On December 1,
  Windows entered Modern Standby at 12:00:55 PM EST after an idle timeout.
  The exit event at 12:35:58 PM confirmed sleep on battery. Ollama returned
  HTTP 500 two seconds later.
- During the December 2 smoke test, closing the lid put the laptop into
  Modern Standby on battery at 1:08:06 PM EST while Ollama was loading the
  model. The lid reopened at 3:02:38 PM, when Ollama logged the client
  disconnect. Windows logged a separate battery-triggered hibernation
  after the request ended.
- The one-hour synthesis limit counts wall-clock time. Keep the laptop
  awake and plugged in for the whole batch, with the lid open if closing
  it triggers sleep. On Windows, the batch holds a system-required power
  request until the batch shell exits.
