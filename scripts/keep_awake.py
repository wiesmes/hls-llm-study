"""Hold a Windows system-required request while the batch shell runs."""

import ctypes
from ctypes import wintypes
import os
import subprocess
import sys


ES_CONTINUOUS = 0x80000000
ES_SYSTEM_REQUIRED = 0x00000001


def main(command):
    set_thread_execution_state = ctypes.WinDLL("kernel32").SetThreadExecutionState
    set_thread_execution_state.argtypes = (wintypes.DWORD,)
    set_thread_execution_state.restype = wintypes.DWORD
    if not set_thread_execution_state(ES_CONTINUOUS | ES_SYSTEM_REQUIRED):
        print("Could not hold the Windows system-required request.", file=sys.stderr)
        return 1

    try:
        return subprocess.call(command, env={**os.environ, "HLS_BATCH_KEEP_AWAKE": "1"})
    finally:
        set_thread_execution_state(ES_CONTINUOUS)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
