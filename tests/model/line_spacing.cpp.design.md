# Headless line-spacing contracts

The executable owns synthetic Document/TextEditor objects and consumes turjan::core
plus host formatting.cpp, without fonts/widgets/files. It verifies direct/mixed
queries, immutable older snapshots, exact Undo/Redo, invalid atomic rejection,
linked parent updates, explicit single overriding inherited spacing, paragraph
split and checkpoint import. CMake registers typelior-line-spacing-model in the
source/installed host and standalone model suites. Geometry and IO are tested in
separate real-font/recovery/native fixtures, not inferred from this model test.
