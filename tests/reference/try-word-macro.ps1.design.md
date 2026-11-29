# Optional local VBA import/run experiment

The owner explicitly suggested running the reference work inside Word as a macro.
This script creates its own Word instance/document, attempts to import the adjacent
trusted synthetic .bas and calls its entry point. It refuses any existing Word
session. It does not change Trust Access, macro policy, Normal.dotm, add-ins or user
documents. Quit/Close receive by-reference discard values and COM wrappers release.

The attempted run did not expose a usable VBProject, so the import failed and the
macro was not executed. That does not prove why Word's save/PDF operations stall;
the underlying policy/installation/binding condition is not established. The .bas
remains source for a separately authorized/manual macro experiment. This script
is optional and must use an external bounded worker when invoked unattended.
