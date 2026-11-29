# SPDX-License-Identifier: LGPL-3.0-or-later
"""Verify timeout cleanup refuses a stale identity and a real non-Word process."""
import argparse
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

import win32api
import win32con
import win32process


def verify(base):
    """Use only our disposable Python child; never target an actual user process."""
    base = base.resolve()
    base.mkdir(parents=True, exist_ok=True)
    stop = runpy.run_path(str(Path(__file__).with_name("run-word-capture.py")))["stop_owned_server"]
    worker = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(30)"],
                              creationflags=subprocess.CREATE_NO_WINDOW)
    try:
        handle = win32api.OpenProcess(win32con.PROCESS_QUERY_INFORMATION | win32con.PROCESS_VM_READ, False, worker.pid)
        try:
            created = win32process.GetProcessTimes(handle)["CreationTime"].isoformat()
            path = win32process.GetModuleFileNameEx(handle, 0)
        finally:
            handle.Close()
        with tempfile.TemporaryDirectory(dir=base) as name:
            folder = Path(name).resolve()
            assert folder.is_relative_to(base), "Temporary cleanup must stay inside explicit test root"
            record = folder / "owned-server.json"
            record.write_text(json.dumps({"pid": worker.pid, "created": "stale", "path": path}), encoding="utf-8")
            stop(folder)
            assert worker.poll() is None, "Stale identity killed the child"
            record.write_text(json.dumps({"pid": worker.pid, "created": created, "path": path}), encoding="utf-8")
            try:
                stop(folder)
            except RuntimeError as error:
                assert "non-Word" in str(error)
            else:
                raise AssertionError("Non-Word identity was accepted")
            assert worker.poll() is None, "Cleanup killed a non-Word child"
        print("PASS stale process identity and non-Word cleanup rejection")
    finally:
        if worker.poll() is None:
            worker.kill()
        worker.wait(timeout=5)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    verify(parser.parse_args().root)
