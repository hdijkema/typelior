# Preview font provenance

Records the upstream Liberation Fonts 2.1.5 release archive URL/hash, SIL-OFL-1.1
and SHA256 for twelve unmodified Serif/Sans/Mono faces, LICENSE and AUTHORS. The regular Serif face
matches the previously qualified layout fixture. embed-fonts.cmake enforces face
hashes during configuration. These third-party binaries remain separate from the
application's source license; no font was subsetted, renamed or edited here.

## Sans and Mono provisioning

The complete Regular/Bold/Italic/BoldItalic Sans and Mono families are now bundled
alongside Serif. Provisioning used the same upstream 2.1.5 archive URL and verified
archive SHA-256 before extracting the eight exact files; no modified system font
was adopted. Per-file hashes are recorded and verified by embed-fonts.cmake.
Existing LICENSE/AUTHORS and Serif hashes remain unchanged. All raw fonts are
unmodified SIL-OFL-1.1 assets. Embedding increases app data size but makes the three
initial font choices independent of local installations. Full OS font discovery,
document-owned fonts and script-coverage expansion remain later work.
