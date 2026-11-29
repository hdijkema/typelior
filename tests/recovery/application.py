# SPDX-License-Identifier: LGPL-3.0-or-later
"""Restart the actual application twice against an explicit isolated recovery DB."""
import argparse
from contextlib import closing
import sqlite3
import subprocess
import sys
import tempfile
from pathlib import Path


def verify(executable, directory):
    directory.mkdir(parents=True, exist_ok=True)
    directory = directory.resolve()
    with tempfile.TemporaryDirectory(prefix="app-recovery-", dir=directory) as temporary:
        database = Path(temporary) / "session.sqlite"
        assert Path(temporary).resolve().is_relative_to(directory)
        for number in (1, 2):
            subprocess.run([str(executable), "--recovery-smoke", str(database)], check=True, timeout=20)
            with closing(sqlite3.connect(database)) as connection:
                revision, payload = connection.execute("SELECT revision,payload FROM checkpoints ORDER BY sequence DESC LIMIT 1").fetchone()
                assert int(revision) == number
                assert payload.count("Persisted café. ".encode("utf-8")) == number
                assert connection.execute("PRAGMA integrity_check").fetchone()[0] == "ok"
            if number == 1:
                # Abrupt writer exit: no Connection destructor/context rollback.
                interrupted = subprocess.run([sys.executable, "-c",
                    "import sqlite3,sys,os; c=sqlite3.connect(sys.argv[1]); "
                    "c.execute('BEGIN IMMEDIATE'); "
                    "c.execute(\"INSERT INTO checkpoints(revision,payload,checksum) VALUES('999',x'FF','partial')\"); "
                    "os._exit(73)", str(database)], timeout=10)
                assert interrupted.returncode == 73
                with closing(sqlite3.connect(database)) as connection:
                    assert connection.execute("SELECT max(CAST(revision AS INTEGER)) FROM checkpoints").fetchone()[0] == 1
    print("PASS actual application startup, automatic recovery and second-process reopen")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("executable", type=Path)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.directory)
