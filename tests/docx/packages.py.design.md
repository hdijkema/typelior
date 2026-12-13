# packages.py

## Responsibility

Independent Python ZIP/XML checks around the C++ DOCX operations, plus the shared `run` helper used by other DOCX test scripts.

## Structure and internal flow

`qualify` runs the native roundtrip, then verifies the generated package with Python's zipfile and ElementTree: tables, spans, headers, bookmark and nested text. It builds a hand-written package with unrelated part names and namespace prefixes to catch filename/prefix assumptions, converts it, and checks text, tab and break output. A table of hostile or unsupported inputs asserts the exact exit code and report code: non-ZIP, traversal, duplicate case-folded names, macro part, DOCTYPE, numbering, drawing and floating table. Normalizations that keep the visible result must import strictly with an INFO notice: a theme-relative color and an autofit table. `qualify_character_styles` builds a package with a styles part (a character style based on another) and checks that the exported run carries the flattened bold, italic and color while a plain run stays untouched, and that a cyclic `basedOn` chain is rejected. Lossy opt-in must still report omissions.

## API, ownership and failure behavior

Arguments: executable and a private output folder. Assertion or subprocess mismatch fails with captured output. Uses only the standard library; no network, Word or user data.

## Relationships and qualification

Complements contracts.cpp and mutations.py. These are profile-boundary checks, not XSD validation or full Word compatibility.

## D2 correctness increment

qualify_saved_grids checks original OOXML widths after two engine conversions for one/equal/nested autofit grids and narrow fixed grids. qualify_theme_fallbacks checks ink, underline, border, cell fill/pattern and run fill: real RGB is informational and retained; automatic/missing fallback rejects strictly and remains an unsupported notice after explicit partial import; malformed RGB still rejects. This is independent XML/semantic checking, not a Word/pixel-fidelity claim.

SDK 0.20.3 independently checks exported mode-15 settings and strict/partial legacy, absent and unknown percentage-mode handling, plus malformed/duplicate setting rejection. It does not infer general settings support.

## SDK 0.21 package coverage

Independent XML cases exercise outline levels 0/1/8/9, invalid -1/10 and legal negative fixed Word margins. Strict/approved-omission results distinguish unsupported policy from malformed values. Installed DOCX discovery now requires 0.21.0; mandatory tests do not read local private documents.

## Signed paragraph DOCX coverage (2026-12-08)

qualify_signed_indents produces direct and inherited-style packages with alternate namespace prefixes, start=-142/end=-284 and hanging=72. Strict import/export and semantic comparisons must pass, and XML inspection independently verifies emitted negative left/right properties. Invalid/out-of-int32 indents and negative paragraph spacing must reject. All cases use synthetic packages and isolated output paths.

## Independent contextual XML (2026-12-09)

Synthetic alternate-prefix packages check empty/true/0 on-off spellings, independently parse emitted XML and compare strict canonical roundtrips. An enabled legacy table spacing compatibility switch must remain explicitly unsupported. This suite is independent of native widgets.


## Default-byte preservation (2026-12-09)

A default false may be omitted by export; XML assertions accept absence or val=0 while strict semantic comparison still requires false. The inherited-true cancellation case remains covered by model/DOCX tests.

## Independent hyperlink OPC checks (2026-12-09)

Alternate-prefix inputs check external mailto relationships, escaped query data, styled runs, tooltip and internal bookmark anchors. Emitted ZIP/XML is inspected independently and strict semantic reimport compared. Missing/duplicate/wrong-role/internal-mode relationships must reject; no test launches a URI or contacts the target.


## Single-level lists (2026-12-09)

Independent packages cover used level-zero hybrid definitions, interrupted counters, restart override, Symbol bullet normalization and absent/duplicate/unsupported instances/levels/suffixes. Export checks confirm labels are numbering metadata, not typed w:t prefixes. The previous empty-numPr control now expects the specific style-numbering diagnostic.


## Explicit ligature policy (2026-12-09)

Independent XML packages use alternate extension prefixes, all sixteen tokens, defaults/base/explicit-none inheritance, and invalid namespace/attribute/duplicate/future-value controls. Exported namespaced values, MC compatibility and unchanged text are inspected independently of C++ structures.

## Note policy/appearance increment (2026-12-09)

qualify_note_policy generates synthetic related settings parts and section
overrides. It inspects saved ZIP/XML independently, verifies Word defaults, supported
policies, namespace aliases, starts and placement normalization, and rejects malformed
values/duplicates. Unsupported formats, attributes, zero starts and endnote eachPage
report explicit loss. Actual note references remain a negative admission control.
All artifacts stay under the existing isolated generated-output directory.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

The dangling endnote reference control now expects malformed-target rejection (exit 1), rather than unsupported generic inline content. Existing note-free settings/normalization and hostile-package probes remain unchanged.


## Drawing diagnostic specialization

The intentionally empty unsupported drawing still rejects with exit 3; its precise diagnostic is now floating-picture rather than the former generic inline-feature. Valid default-header/inline-picture behavior is independently qualified in headers.py.


## Memo integration qualification

The used nondecimal higher-level negative case now expects numbering-format, since decimal hierarchy itself is supported. The independent memo fixture supplies positive style-bound hierarchy coverage; Roman formats remain explicitly unsupported.


## Actual Word-reference correction

The character-style fixture now includes an already-bold/italic paragraph. A derived character-style chain must toggle both off; an explicit direct bold run restores bold afterwards. Independent XML checks repeat after two generations, catching absolute-style application and false complex-script toggle diagnostics.

The floating-table increment independently constructs numeric margin-relative OOXML and checks emitted tblpPr coordinates/distances and a real tbl (no DrawingML substitution). Negative unsupported position rejects in strict mode with the established floating-table code; explicit lossy import must report the omission and retain an in-flow tbl without tblpPr. These are synthetic inputs, not private files or Word fidelity claims.

## Word-confirmed OPC and text interpretation
Independent package inputs cover main-part extension Default (case-insensitive),
explicit Override precedence, duplicate declarations and invalid override rejection.
A literal-tab/xml:space fixture separately checks Word's preserved versus default
text policy, explicit tabs/breaks and model roundtrip. The plain character-style
fixture now explicitly declares preserve for its significant trailing space; the
style assertion is unchanged. No hostile-input or macro check is weakened.
