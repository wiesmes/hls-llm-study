"""Checks for setting isolation; no Ollama or HLS calls."""
import csv
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import harness
import run_variant
from settings import get_setting


class MatchedSettingsTests(unittest.TestCase):
    def test_limits_and_timing_use_selected_setting(self):
        a = get_setting()
        b = get_setting("zcu106_int8_n32")
        row = {key: "0" for key in b.limits}
        row.update(dsp="221", estimated_period_ns="10")
        self.assertEqual(harness.classify(row, a), "over_limit")
        self.assertEqual(harness.classify(row, b), "ok")
        row["uram"] = "97"
        self.assertEqual(harness.classify(row, b), "over_limit")
        row.update(uram="0", estimated_period_ns="10.01")
        self.assertEqual(harness.classify(row, b), "timing_fail")

    def test_prompt_uses_selected_hardware_and_effective_header(self):
        a = harness.build_prompt("kernel", "metrics")
        b = harness.build_prompt("kernel", "metrics", setting=get_setting("zcu106_int8_n32"))
        for text in (a, b):
            self.assertNotIn("{header}", text)
            self.assertNotIn("{device}", text)
        self.assertIn("xc7z020clg400-1", a)
        self.assertIn("typedef int16_t data_t", a)
        self.assertNotIn("* URAM:", a)
        self.assertIn("xczu7ev-ffvc1156-2-e", b)
        self.assertIn("typedef int8_t data_t", b)
        self.assertIn("* URAM: no more than 96", b)
        self.assertIn("* DSP: no more than 1728", b)

    def test_n64_prompt_matches_classifier_caps(self):
        setting = get_setting("zcu106_int8_n64")
        prompt = harness.build_prompt("kernel", "metrics", setting=setting)
        self.assertIn("xczu7ev-ffvc1156-2-e", prompt)
        self.assertIn("100 MHz (10 ns) target clock", prompt)
        self.assertIn("default block-RAM interface", prompt)
        self.assertIn("#define N 64", prompt)
        self.assertIn("typedef int8_t data_t", prompt)
        self.assertIn("typedef int32_t acc_t", prompt)
        self.assertEqual((setting.period, setting.iters, setting.num_ctx), (10, 15, 8192))
        self.assertEqual(setting.limits, {
            "lut": 184320, "ff": 368640, "dsp": 1382, "bram": 499, "uram": 76,
        })
        row = dict(setting.limits, estimated_period_ns=10)
        self.assertEqual(harness.classify(row, setting), "ok")
        for resource, cap in setting.limits.items():
            with self.subTest(resource=resource):
                self.assertIn(f"{cap:,}" if resource in ("lut", "ff") else str(cap), prompt)
                self.assertEqual(
                    harness.classify(dict(row, **{resource: cap + 1}), setting), "over_limit"
                )

    def test_detects_interface_overrides(self):
        self.assertTrue(harness.has_interface_pragma(
            "  #pragma HLS INTERFACE m_axi port=A"
        ))
        self.assertTrue(harness.has_interface_pragma(
            "  # pragma hls /* comment */ interface s_axilite port=return"
        ))
        self.assertFalse(harness.has_interface_pragma(
            "// #pragma HLS INTERFACE m_axi port=A\n#pragma HLS PIPELINE II=1"
        ))

    def test_expired_bench_stops_tree_and_raises_timeout(self):
        with patch.object(run_variant.subprocess, "Popen") as popen, patch.object(
            run_variant, "stop_bench_tree"
        ) as stop, patch.dict(run_variant.os.environ, {"HLS_BENCH_TIMEOUT_SECONDS": "60"}):
            process = popen.return_value.__enter__.return_value
            process.wait.side_effect = subprocess.TimeoutExpired("make", 3600)
            with self.assertRaises(run_variant.BenchTimeout):
                run_variant.run_bench(["make", "bench"])
            process.wait.assert_called_once_with(timeout=60)
            stop.assert_called_once_with(process)

    def test_windows_cleanup_checks_for_vitis_processes(self):
        process = SimpleNamespace(pid=7, wait=lambda timeout: None)
        stopped = SimpleNamespace(returncode=0)
        running = SimpleNamespace(stdout='"vitis_hls.exe","8"')
        with patch.object(run_variant.os, "name", "nt"), patch.object(
            run_variant.subprocess, "run", side_effect=[stopped, running]
        ) as command:
            with self.assertRaisesRegex(RuntimeError, "Benchmark processes still running"):
                run_variant.stop_bench_tree(process)
        self.assertEqual(command.call_args_list[0].args[0], [
            "taskkill.exe", "/T", "/F", "/PID", "7",
        ])
        self.assertEqual(command.call_args_list[1].args[0][0], "tasklist.exe")

    def test_variant_routes_csv_and_forces_auto_pipelining_off(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "kernels/gemm").mkdir(parents=True)
            target = root / "results.csv"
            with target.open("w", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=["label", "latency_max"])
                writer.writeheader()
                writer.writerow({"label": "gemm_test", "latency_max": "1032"})
            with patch.object(run_variant, "ROOT", root), patch.object(
                run_variant, "run_bench", return_value=SimpleNamespace(returncode=0)
            ) as make:
                row = run_variant.run_variant("test", "source", get_setting(), target)
            self.assertEqual(row["latency_max"], "1032")
            args = make.call_args.args[0]
            self.assertIn("SETTING=z7020_int16_n32", args)
            self.assertIn(f"CSV={target.as_posix()}", args)
            self.assertIn("VITIS_DEFAULT=0", args)

    def test_default_iterations_and_separate_paths(self):
        a = get_setting()
        b = get_setting("zcu106_int8_n32")
        self.assertEqual((a.iters, b.iters), (10, 15))
        self.assertNotEqual(a.results, b.results)
        self.assertIn(a.name, str(a.logs))
        self.assertEqual(harness.build_dir("unopt", a).name, a.name + "_gemm_gemm_unopt")


if __name__ == "__main__":
    unittest.main()
