# Explicit synthetic font provisioning

generate verifies the exact original Liberation Serif SHA256, loads it through
FontTools 4.65.0 and retains ASCII plus the fi glyph. It renames the modified face,
adds a test liga substitution and an authored one-third GDEF caret, and saves a
second variant without GDEF. Original font bytes cannot be overwritten. Outputs
and hashes/tool version go to the explicit build fixture directory, not the source
tree or a system font installation. No production font is bundled by this script.

The two variants make real coverage fallback and exact/approximate caret paths
testable without implementing a font parser/subsetter ourselves. FontTools can
drop unsupported source tables (the irrelevant FFTM warning is recorded by setup);
the test font is intentionally synthetic and not used to claim font roundtrip
fidelity. The main test/font baseline still uses the unmodified original file.
