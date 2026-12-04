# Working optional Word capture using pywin32

capture refuses existing Word sessions, validates named synthetic input existence
and creates a fresh output directory. It initializes COM and DispatchEx creates an
owned Word instance. It opens inputs read-only without recent-file entries, reads
observations, saves separate DOCX copies and exports print-optimized PDFs. Original
input hashes must remain unchanged. A progressive manifest records exact source/
output hashes, Word build, page settings, language and text/format observations.

pywin32 supplies existing COM argument marshalling rather than a custom dispatcher.
This route completed all six inputs where the experimental PowerShell path stalled
or produced PSObject/by-reference conversion errors. That proves a working binding;
it does not fully diagnose every earlier timeout. No Word settings, Normal.dotm,
add-ins or user documents are modified. Input document macros are disabled only
inside the owned test instance. Close/Quit/CoUninitialize run in finally.

Text font properties exclude the paragraph mark; custom tabs filter CustomTab so
default periodic stops are not mistaken for explicit definitions. Requested font
names are not actual fallback identities: verify-capture records PDF font reports.
Named synthetic cases only; no arbitrary document macro or user file is executed.

This script is optional Windows reference equipment, not a build/runtime dependency.
run-word-capture.py is the bounded parent for unattended automation. Existing sessions make the run fail
instead of being attached or terminated. Local outputs remain in ignored build
folders; source baselines contain reviewed metadata, not private Office documents.

After the first synthetic document opens, document.ActiveWindow.Hwnd resolves the
owned server PID; creation timestamp and executable path are recorded for guarded
cleanup. Word.Application does not provide that Hwnd property. ObserveOnly omits
both output formats; SkipPdf omits PDF only, and flags are explicit in the manifest.
These reduced modes cannot pass the completed-capture offline acceptance check.

The manifest includes platform/Python/pywin32 versions, physical margins and explicit
export format/options. Nested finally blocks attempt Quit even when Close fails,
and always uninitialize this COM apartment. Timeout cleanup is the parent's job.

## Paragraph Word references (2026-12-03)

An optional --cases file selects a separate campaign without changing the original six cases. New campaigns record actual Word KeepWithNext/KeepTogether/WidowControl and exact line-spacing properties for every paragraph. Existing fresh-folder, read-only/no-recent-files, macro-disabled and owned-process cleanup behavior is unchanged; Word remains optional reference equipment.

## B.2 (2026-12-04)

An opt-in table_operation case applies actual Word Table.Split before row 3, verifies two tables and one empty parent paragraph, and optionally deletes only that paragraph to join. These operations run solely in the existing bounded, identity-checked, test-owned Word document, with macro security/read-only inputs/no recent entries unchanged. Version/hash/observed operations go into the manifest. Normal paragraph capture cases are unchanged.
