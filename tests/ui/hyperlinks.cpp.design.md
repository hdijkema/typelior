# Actual link modal workflow

Test-owned Application state inserts synthetic text, selects a range and drives
the real native modal through a timer. Cancel must preserve the snapshot; OK must
publish the selected mailto target; unlink and Undo retain canonical semantics.
The wrapper's NativeEvents boundary isolates physical input. The probe restores
original text/selection/history content before the existing DOCX workflow.
No URI launch, clipboard or user recovery is exercised. Timer callbacks remain
stack-borrowed only while the modal loop is active.

Cancel/OK stage diagnostics identify modal failures in CTest output. Accepted
edits use canonical selection before layout completes, followed by an explicit
layout wait for geometry-dependent assertions.
An imported link ending between a base letter and its combining accent is edited
without losing its scalar range or publishing an invalid grapheme selection.
