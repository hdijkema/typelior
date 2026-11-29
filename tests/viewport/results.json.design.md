# Recorded native viewport evidence

Records the actual independent verifier output from build/viewport/artifacts plus
platform, separately configured CTest counts and native scenario scope. It is a
reviewable milestone record, not an executable test or substitute for regenerated
artifacts. Regenerate/check using the commands in README.md and update the record
only after successful verification. Device scale 1.0, three actual PDF pages and
55 checked first-page line regions describe this fixture, not all deployments.

The separate repaint_qualification entry records the later 2026-11-29 suites and
observed real window clip/cache values from native-repaint. Top-level counts keep
their original phase 3.2 baseline. Pixel equivalence and no-op/blink checks do not
claim incremental pagination or general latency targets.
The later filled-selection fields record actual light/dark/pale RGB/contrast
checks and visually inspected build-directory captures. They are UI presentation
proofs, not document color/style or rich-object layout support.
