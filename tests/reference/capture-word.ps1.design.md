# Optional Word launcher

The Windows-only parameter interface resolves explicit input/output/Python paths
and invokes run-word-capture.py with a bounded timeout. SkipPdf and ObserveOnly
are forwarded explicitly. Nonzero worker status becomes a PowerShell error.
The default optional Python environment is the local build-tools venv; callers can
supply another installation with pywin32. Normal app builds never invoke this file.

COM operations and process ownership live in the adjacent Python modules, not in
PowerShell variant/by-reference calls. Six full captures now succeed. See README.md
for independent verification and the earlier failed direct-COM/macro experiments.
No permanent execution policy, Word security settings or user documents change.

After the FLTK tree moved under zc5, the default optional Python environment resolves five parent levels from tests/reference to devel/dependencies; an explicit PythonExecutable still overrides it.
