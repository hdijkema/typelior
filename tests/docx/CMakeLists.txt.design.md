# Executable DOCX qualification build

Standalone CMake project for the engine's optional DOCX component. It uses an
installed `turjan-docengine` 0.20 package with the `docx` component, or an explicit
TYPELIOR_DOCX_ENGINE_SOURCE checkout; no dependency is downloaded.

It builds `typelior-docx-io` and registers: native roundtrip, independent ZIP/XML
contracts, deterministic damaged-XML mutations and, only when TYPELIOR_DOCX_CORPUS_DIR
names a pre-fetched cache, the pinned external fixtures. Python 3.10 is required.
The mutation test has a 240-second limit because it starts several hundred
processes; the others are bounded at 30-40 seconds. Optional Word reference capture
and Word-saved verification are manual commands, not CTest entries.

## D2 correctness increment

Installed DOCX tests now require SDK 0.20.2. The independent package campaign includes retained narrow/equal/nested grids and explicit/missing/automatic/invalid theme fallback cases.

SDK minimum is 0.20.3 for explicit modern compatibility output and legacy-percentage reports. Headless docx discovery still requires no renderer or FLTK.

## SDK 0.21 package coverage

Independent XML cases exercise outline levels 0/1/8/9, invalid -1/10 and legal negative fixed Word margins. Strict/approved-omission results distinguish unsupported policy from malformed values. Installed DOCX discovery now requires 0.21.0; mandatory tests do not read local private documents.

## Mixed selection SDK boundary

Engine 0.22 adds canonical mixed-block selection commands and ordered paragraph
insertion. Writer 0.3 routes document selection/geometry to that authority. All
static consumers rebuild together; recovery/DOCX wire formats are unchanged.
The host adds core-only block-selection contracts and a serial native Ctrl+A/
physical-drag regression without private document fixtures.

## Signed-indent consumer baseline (2026-12-08)

Standalone installed DOCX tests require Turjan 0.22.3. The independent package script now checks signed physical side properties as strict admitted content; no GUI or private document is needed.

## Contextual spacing SDK baseline (2026-12-09)

Installed consumers require engine 0.23.0 and, where used, rebuilt writer 0.5.0. The enlarged public layout aggregate must match all static object code. The headless layout suite additionally qualifies actual contextual spacing through contextual.cpp.


## Hyperlink ABI baseline (2026-12-09)

Installed consumers require engine 0.24 and rebuilt writer 0.6 where used. Source mode uses matching sibling targets. New model/input executables qualify semantic link ranges and native host callback routing. No dependency download or application database enters these consumers.


## Numbering SDK baseline

Engine 0.25/writer 0.7 require rebuilt document/layout aggregate consumers. New host model/native/installed layout tests cover single-level lists. Existing source/installed dependency boundaries remain unchanged.


## Ligature SDK baseline

Engine 0.26/writer 0.8 require rebuilt character/shaping aggregates. Host model/native and installed layout/DOCX consumers qualify explicit OpenType policy. The optional layout verification Python additionally supplies FontTools for a renamed generated GSUB test fixture; normal builds never download dependencies.

## Endnote ownership increment (2026-12-09)

SDK 0.27 / writer 0.9 append distinct endnote object/story roles while retaining
all historical enum values. Existing collapsed-bookmark ownership, text editing,
structure deletion, live ranges and Undo remain authoritative. Validation requires
a matching note role and forbids floating placement. Typelior selects checkpoint
v27 only for endnotes, widening enum admission only at that version; v1-v26 bytes
and note-free documents keep their previous profile. DOCX, numbering, layout and
native note navigation remain explicit later gates; no file admission is added.
See ADR 103 and the synthetic typelior-endnote-model regression.

## SDK 0.28 / writer 0.10 baseline

The enlarged AnchoredObject carries managed inline note ownership. Require rebuilt
matching static packages. The host model suite adds typelior-note-reference-model,
covering ordinary and mixed/table selection, Unicode tailoring, history, immutable
readers and conditional v28 recovery. No runtime library/download/widget is added.

## Note policy/appearance increment (2026-12-09)

Installed DOCX discovery requires SDK 0.29. The existing independent-contracts
target now includes related note-settings/section-override ZIP/XML probes; mutation
and corpus suites remain unchanged and use isolated output paths.

## Managed endnote profile (2026-12-10)

Installed discovery advances to SDK 0.30. Actual note-part admission remains unchanged; existing roundtrip/packages/mutations/corpus gates retain their strict negative controls.

## Managed footnote profile (2026-12-10)

Installed discovery advances to SDK 0.31. Note-part DOCX admission remains unchanged;
existing roundtrip/packages/mutations/corpus gates guard against silent flattening.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Requires SDK 0.32 and adds a bounded independent notes.py package test using the existing installed CLI. Five tests now cover roundtrips, independent packages/notes, mutation and pinned corpus. No user/Word input is implicit.


## Header/image integration

headers.py independently generates header/body pictures with part-local duplicate names, note parts and hostile relationships. It verifies standard package output over two cycles and explicit failures. No private fixtures are added to CTest.


## Memo compatibility increment (qualified Windows profile)

Independent review-profile OPC tests inspect generated output with Python zipfile/ElementTree and two cycles. Private fixtures are excluded.


## Book compatibility increment (Windows profile qualified)

Adds the independent standard-library book OPC/roundtrip/hostile-footer test, alongside existing review/header/corpus tests. Fixtures require explicit build paths only.


## Structured-report compatibility (implementation in qualification)

The installed DOCX consumer adds the independent structured-report package and hostile variants. No private source, PDF or service dependency enters mandatory tests.

## Equal-width column delivery

SDK 0.37 / writer 0.19 require rebuilt consumers for authored column metadata and retained input geometry. Column conversion/layout modules remain in the headless engine; independent synthetic model/native/OPC tests remain in Typelior. Normal configuration adds no downloads or dependencies.

SDK 0.37.1 / writer 0.19.1 pin the Word-reference column-flow correction; rebuilt source and installed consumers must use the corrected paginator.


## Scientific document delivery

SDK 0.38.0 / writer 0.20.0 pin the scientific AST/image ABI. Native science fixture/profile and independent OPC tests extend source qualification; no private document is a CTest input.


## Scientific SDK consumer pin

Installed tests now require SDK 0.38.0 (and the corresponding writer where used), so the formula/image/font-policy ABI cannot be mixed with historical static binaries.


## Margin-frame consumer pin

Installed consumers require SDK 0.39.0 / matching writer for the extended frame/document policy ABI. Synthetic margin packages and owned native input extend the application/DOCX checks; no private file becomes a CTest input.


## SDK 0.40 / writer 0.22

Matching static rebuilds are required for new paragraph fill/spacing and derived publication/measurement data. Engine core owns document_index; layout owns paragraph_cache. Host CTest adds independent repeated-image/paragraph fixtures, cold-versus-cached phase measurement and serial owned native event-to-flush checks. Installed consumers require the same SDK generation; normal configuration adds no downloads.


## Immediate input ABI (SDK 0.41 / writer 0.23)

Matching static consumer rebuilds are required for shared registry/page storage
and private derived flow checkpoints. The installed engine includes shared_vector.h;
local paragraph patching and flow checkpoints remain private implementation modules.
The host adds cold-versus-incremental inline-flow qualification and a test-only
actual-application typing probe with explicit isolated recovery. No new dependency
or normal-build download is introduced.

The standalone DOCX consumer requires SDK 0.42. Independent ZIP/XML tests cover numeric margin table placement, preserved real table XML and strict/explicit-lossy bounds handling.

## Word-target diagnostic distinction (SDK 0.42.1)
The three legacy corpus cases are now named typelior-docx-corpus-diagnostics and
labelled diagnostic-contract/not-word-parity. They retain their explicit failure
and approved-loss behavior contracts; they are not passing fidelity evidence.
The separate tests/corpora/ooxmlimport project registers 164 real strict targets
without WILL_FAIL. Installed docx discovery remains minimum 0.42.0/SameMinor.
