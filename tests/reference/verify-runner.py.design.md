# Cleanup identity safety check

verify loads only the runner's definitions, creates an explicit isolated temporary
folder under the supplied build root and starts its own hidden disposable Python
child. It obtains that child's actual Windows process identity, then verifies that
a stale timestamp leaves it alive and an otherwise matching non-Word executable
is rejected without termination. The finally block stops only this known child.

pywin32 is required; no Word installation or GUI interaction is needed. The test
passes on Windows. It validates refusal paths rather than pretending to simulate
a successful Word capture. PID/path/timestamp checks are Windows-specific.
