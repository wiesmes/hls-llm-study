"""Experiment settings shared by the CLI, Makefile, and harness."""
import argparse
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_SETTING = "z7020_int16_n32"

@dataclass(frozen=True)
class Setting:
    name: str
    device: str
    part: str
    period: float
    dtype: str
    n: int
    iters: int
    limits: dict
    num_ctx: int = 4096
    seeded: bool = False

    @property
    def results(self):
        return ROOT / "results" / self.name / "results.csv"

    @property
    def logs(self):
        return ROOT / "logs" / "llm_logs" / self.name

SETTINGS = {
    DEFAULT_SETTING: Setting(DEFAULT_SETTING, "Xilinx Zynq-7020 FPGA", "xc7z020clg400-1",
                            10.0, "int16", 32, 10,
                            {"dsp": 220, "bram": 280, "lut": 53200, "ff": 106400}),
    "zcu106_int8_n32": Setting("zcu106_int8_n32", "Xilinx Zynq UltraScale+ FPGA (ZCU106)",
                              "xczu7ev-ffvc1156-2-e", 10.0, "int8", 32, 15,
                              {"dsp": 1728, "bram": 624, "lut": 230400,
                               "ff": 460800, "uram": 96}),
    "zcu106_int8_n64": Setting("zcu106_int8_n64", "Xilinx Zynq UltraScale+ FPGA (ZCU106)",
                              "xczu7ev-ffvc1156-2-e", 10.0, "int8", 64, 15,
                              {"dsp": 1382, "bram": 499, "lut": 184320,
                               "ff": 368640, "uram": 76},
                              num_ctx=8192, seeded=True),
}


def get_setting(name=DEFAULT_SETTING):
    return SETTINGS[name]


def header_context(setting):
    # Preserve the original Setting A prompt's header text exactly. Both types
    # resolve to the same interface compiled through gemm.h's macro selection.
    return (ROOT / "kernels/gemm/gemm.h").read_text(encoding="utf-8").split(
        "// BEGIN CONFIGURABLE TYPES")[0] + f"""#define N {setting.n}            //  Matrix size ({setting.n}x{setting.n})
typedef {setting.dtype}_t data_t; // input element type
typedef int32_t acc_t; // accumulator/output type (avoids overflow)


void gemm(data_t A[N][N], data_t B[N][N], acc_t C[N][N]);

#endif // GEMM_H"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--make", choices=SETTINGS, required=True)
    args = parser.parse_args()
    s = get_setting(args.make)
    print(s.part, f"{s.period:g}", s.n, s.dtype)
