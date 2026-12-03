# Bounded Word reference worker

run resolves the input directory, refuses an existing output folder and creates
exclusive log files beside it. It launches capture-word.py using the same Python
executable as a hidden child and waits at most the configured 1..300 seconds
(default 55). Success returns zero; timeout stops our child and returns 124.
Ordinary worker failures and timeouts invoke stop_owned_server before logs are shown.

The cleanup guard opens only the recorded PID and compares its creation timestamp
and executable path; mismatched identity is ignored, and a non-WINWORD executable
is explicitly rejected. Missing identity never authorizes termination. Handles are
closed even on errors. The worker records identity after the first document opens,
so a pre-identity startup hang cannot be automatically cleaned up safely.

The caller chooses a fresh output folder; partial logs/artifacts are retained.
verify-runner.py demonstrates stale identity and non-Word refusal with our own
hidden disposable child. A full six-case capture completed through this runner.
No arbitrary user Word session is attached or selected for cleanup.

## Paragraph Word references (2026-12-03)

Forward a validated existing --cases path to the same bounded isolated worker. The existing identity/path/creation-time guard and fresh output/log ownership remain unchanged. The disposable-child guard test still passes.
