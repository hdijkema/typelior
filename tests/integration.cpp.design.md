# Application-level engine and widget workflow

workflow() creates a synthetic Document and two real FLTK views through public
writer headers/targets. It tests independent selections, text/style edits, an
attached review-like LiveRange, frozen background input, compound undo/redo,
split/undo attachment, stale AI proposal rejection and continued use after one
view is destroyed. Explicit exceptions keep checks active in Release builds.

These are Typelior integration scenarios; writer retains headless unit contracts
and minimal widget/installed-consumer checks. No engine source is copied into the
application. The review-like range is transient: comments/review metadata are not
implemented. Both views are diagnostic and do not perform shaping or pagination.

The FLTK window owns heap widgets; deleting one removes it from its parent. The
shared document outlives both recipients. The test requires a display, writes no
files/preferences, and uses no Word installation, network, patient data or provider.
main reports the failure and returns a nonzero status for CTest.
