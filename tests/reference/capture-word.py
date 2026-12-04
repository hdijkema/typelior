# SPDX-License-Identifier: LGPL-3.0-or-later
"""Optional Word reference capture using pywin32's COM argument marshalling."""
import argparse
import hashlib
import json
import platform
from importlib.metadata import version
from datetime import datetime, timezone
from pathlib import Path
import subprocess
import re
import sys

import pythoncom
import win32com.client
import win32api
import win32process
import win32con


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def capture(source, output, observe_only=False, skip_pdf=False, case_file=None):
    """Open only named synthetic inputs in a new Word instance; preserve originals."""
    # This is a process check, not an instruction to terminate or reuse user Word.
    running = subprocess.run(["tasklist", "/FI", "IMAGENAME eq WINWORD.EXE", "/FO", "CSV", "/NH"],
                             capture_output=True, text=True, check=True)
    if "WINWORD.EXE" in running.stdout.upper():
        raise RuntimeError("Existing Word session: skip isolated reference capture")
    cases = json.loads((case_file or Path(__file__).with_name("cases.json")).read_text(encoding="utf-8"))
    source = source.resolve(strict=True)
    for case in cases:
        if not re.fullmatch(r"[a-z-]+", case["id"]):
            raise ValueError("Unsafe reference case name")
        if not (source / (case["id"] + ".docx")).is_file():
            raise FileNotFoundError(case["id"])
    output = output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    pythoncom.CoInitialize()
    word = None
    document = None
    try:
        word = win32com.client.DispatchEx("Word.Application")
        word.Visible = False
        word.DisplayAlerts = 0
        word.AutomationSecurity = 3  # Only synthetic DOCX; never execute document macros.
        result = {"captured_utc": datetime.now(timezone.utc).isoformat(),
                  "word_version": word.Version, "word_build": word.Build,
                  "platform": platform.platform(), "python_version": platform.python_version(),
                  "pywin32_version": version("pywin32"),
                  "active_printer": word.ActivePrinter, "binding": "pywin32",
                  "export_profile": {"docx_format": 12, "pdf_format": 17,
                                     "pdf_optimization": "print", "include_doc_properties": False},
                  "pdf_skipped": bool(observe_only or skip_pdf), "docx_save_skipped": bool(observe_only),
                  "cases": [], "actual_font_resolution": "Inspect exported PDF fonts; family requests alone are insufficient."}
        for case in cases:
            stem = case["id"]
            path = source / (stem + ".docx")
            before = digest(path)
            print("Opening " + stem, flush=True)
            document = word.Documents.Open(FileName=str(path), ReadOnly=True, AddToRecentFiles=False, Visible=False)
            if not (output / "owned-server.json").exists():
                _, server_pid = win32process.GetWindowThreadProcessId(document.ActiveWindow.Hwnd)
                server_handle = win32api.OpenProcess(win32con.PROCESS_QUERY_INFORMATION | win32con.PROCESS_VM_READ, False, server_pid)
                try:
                    server = {"pid": server_pid,
                              "created": win32process.GetProcessTimes(server_handle)["CreationTime"].isoformat(),
                              "path": win32process.GetModuleFileNameEx(server_handle, 0)}
                finally:
                    server_handle.Close()
                (output / "owned-server.json").write_text(json.dumps(server), encoding="utf-8")
            operation = case.get("table_operation")
            table_observation = None
            if operation:
                # Opt-in synthetic table cases only, inside this owned document.
                # Word Table.Split inserts the parent paragraph; deleting only
                # that paragraph tests the corresponding adjacent-table join.
                if operation not in ("split", "split-join"):
                    raise ValueError("Unsupported table reference operation")
                document.Repaginate()
                original_table = document.Tables.Item(1)
                original_table.Split(BeforeRow=3)
                if document.Tables.Count != 2:
                    raise RuntimeError("Word table split did not create two tables")
                first, second = document.Tables.Item(1), document.Tables.Item(2)
                gap = document.Range(Start=first.Range.End, End=second.Range.Start)
                if gap.Text != "\r":
                    raise RuntimeError("Word split separator was not one empty paragraph")
                table_observation = {"operation": operation, "split_tables": 2, "separator": gap.Text}
                if operation == "split-join":
                    gap.Delete()
                    if document.Tables.Count != 1:
                        raise RuntimeError("Deleting Word separator did not join tables")
                table_observation["result_tables"] = int(document.Tables.Count)
            document.Repaginate()
            paragraphs = []
            for paragraph in document.Paragraphs:
                text = paragraph.Range.Duplicate
                if text.End > text.Start:
                    text.End -= 1
                tabs = [float(tab.Position) for tab in paragraph.Format.TabStops if tab.CustomTab]
                paragraphs.append({"text": paragraph.Range.Text,
                                   "requested_font": text.Font.Name,
                                   "font_size_pt": float(text.Font.Size), "bold": int(text.Font.Bold),
                                   "space_before_pt": float(paragraph.Format.SpaceBefore),
                                   "space_after_pt": float(paragraph.Format.SpaceAfter),
                                   "explicit_tabs_pt": tabs})
                if case_file:
                    paragraphs[-1].update({"keep_with_next": int(paragraph.Format.KeepWithNext),
                                           "keep_lines": int(paragraph.Format.KeepTogether),
                                           "widow_control": int(paragraph.Format.WidowControl),
                                           "line_spacing_pt": float(paragraph.Format.LineSpacing),
                                           "line_spacing_rule": int(paragraph.Format.LineSpacingRule)})
            observed = {"id": stem, "input_sha256": before, "pages": int(document.ComputeStatistics(2)),
                        "compatibility_mode": int(document.CompatibilityMode),
                        "language_id": int(document.Content.LanguageID),
                        "width_pt": float(document.PageSetup.PageWidth),
                        "height_pt": float(document.PageSetup.PageHeight),
                        "margins_pt": {name: float(getattr(document.PageSetup, name))
                                       for name in ("TopMargin", "BottomMargin", "LeftMargin", "RightMargin")},
                        "default_tab_pt": float(document.DefaultTabStop), "paragraphs": paragraphs}
            if table_observation:
                observed["table_operation"] = table_observation
            saved = output / (stem + "-word.docx")
            pdf = output / (stem + ".pdf")
            observed["resaved_sha256"] = None
            observed["pdf_sha256"] = None
            if not observe_only:
                print("Saving DOCX " + stem, flush=True)
                document.SaveAs2(FileName=str(saved), FileFormat=12, AddToRecentFiles=False)
                observed["resaved_sha256"] = digest(saved)
            if not observe_only and not skip_pdf:
                print("Exporting PDF " + stem, flush=True)
                document.ExportAsFixedFormat(OutputFileName=str(pdf), ExportFormat=17, OpenAfterExport=False,
                                            OptimizeFor=0, IncludeDocProps=False)
                observed["pdf_sha256"] = digest(pdf)
            result["cases"].append(observed)
            document.Close(SaveChanges=0)
            document = None
            if digest(path) != before:
                raise RuntimeError("Read-only input changed")
            (output / "manifest.json").write_text(json.dumps(result, ensure_ascii=True, indent=2) + "\n", encoding="utf-8")
        result["complete"] = True
        (output / "manifest.json").write_text(json.dumps(result, ensure_ascii=True, indent=2) + "\n", encoding="utf-8")
        print(f"Captured {len(cases)} Word references", flush=True)
    finally:
        # A failed Close must still attempt Quit, and COM always unwinds.
        try:
            if document is not None:
                document.Close(SaveChanges=0)
        finally:
            try:
                if word is not None:
                    word.Quit(SaveChanges=0)
            finally:
                pythoncom.CoUninitialize()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--observe-only", action="store_true")
    parser.add_argument("--skip-pdf", action="store_true")
    parser.add_argument("--cases", type=Path)
    arguments = parser.parse_args()
    try:
        capture(arguments.input, arguments.output, arguments.observe_only, arguments.skip_pdf, arguments.cases)
    except Exception as error:
        print(str(error), file=sys.stderr)
        raise
