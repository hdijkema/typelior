# Word-native synthetic reference macro source

This source was prepared at the owner's suggestion to move save/PDF calls inside
Word, avoiding those calls across the PowerShell COM boundary. It uses explicit
synthetic case filenames and development output paths, refusing an existing output
directory. It opens only generated inputs read-only, saves separate DOCX/PDF copies
and records progress. No application macros or user documents are inspected.

The source has not been compiled/executed: the local automation probe could not
access a usable VBProject. It is not an accepted Word capture or exporter. Existing
Word policy is left unchanged. Error/timeout handling is still experimental; a
bounded worker and review are required before running it unattended. Root input/
output paths are deliberately explicit test-only values, not a portable macro API.

The explicit synthetic development paths now point into devel/zc5/FLTK. Relocation does not execute or further qualify this optional macro.
