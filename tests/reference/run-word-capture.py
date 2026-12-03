# SPDX-License-Identifier: LGPL-3.0-or-later
"""Bounded parent for optional Word automation; never attach to user sessions."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

import win32api
import win32con
import win32process


def stop_owned_server(output):
    """Terminate only the worker-recorded process with matching creation/path identity."""
    identity = output / "owned-server.json"
    if not identity.exists():
        print("No verified server identity; no Word process was terminated.")
        return
    server = json.loads(identity.read_text(encoding="utf-8"))
    handle = None
    try:
        rights = win32con.PROCESS_QUERY_INFORMATION | win32con.PROCESS_VM_READ | win32con.PROCESS_TERMINATE
        handle = win32api.OpenProcess(rights, False, server["pid"])
        created = win32process.GetProcessTimes(handle)["CreationTime"].isoformat()
        path = win32process.GetModuleFileNameEx(handle, 0)
        if created != server["created"] or path.casefold() != server["path"].casefold():
            print("Server identity changed; no process was terminated.")
            return
        if Path(path).name.casefold() != "winword.exe":
            raise RuntimeError("Refusing to terminate a non-Word server")
        win32api.TerminateProcess(handle, 1)
        print("Stopped the verified test-owned Word server after timeout/failure.")
    except win32api.error as error:
        if error.winerror not in (87, 1168):
            raise
    finally:
        if handle is not None:
            handle.Close()


def run(source, output, timeout, extra):
    """Capture logs outside the fresh worker folder and bound every COM campaign."""
    source = source.resolve(strict=True)
    output = output.resolve()
    if output.exists():
        raise FileExistsError("Choose a fresh capture folder")
    output.parent.mkdir(parents=True, exist_ok=True)
    command = [sys.executable, "-u", str(Path(__file__).with_name("capture-word.py")), str(source), str(output), *extra]
    stdout = output.with_name(output.name + ".stdout.log")
    stderr = output.with_name(output.name + ".stderr.log")
    with stdout.open("x", encoding="utf-8") as out, stderr.open("x", encoding="utf-8") as err:
        worker = subprocess.Popen(command, stdout=out, stderr=err, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            code = worker.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            worker.kill()
            worker.wait()
            stop_owned_server(output)
            code = 124
        if code and code != 124:
            stop_owned_server(output)
    print(stdout.read_text(encoding="utf-8"), end="")
    print(stderr.read_text(encoding="utf-8"), end="", file=sys.stderr)
    return code


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--timeout", type=int, default=55)
    parser.add_argument("--observe-only", action="store_true")
    parser.add_argument("--skip-pdf", action="store_true")
    parser.add_argument("--cases", type=Path)
    args = parser.parse_args()
    if not 1 <= args.timeout <= 300:
        parser.error("timeout must be 1..300 seconds")
    flags = [name for enabled, name in ((args.observe_only, "--observe-only"), (args.skip_pdf, "--skip-pdf")) if enabled]
    if args.cases:
        flags += ["--cases", str(args.cases.resolve(strict=True))]
    sys.exit(run(args.input, args.output, args.timeout, flags))
