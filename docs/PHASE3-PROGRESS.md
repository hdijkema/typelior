# Phase 3 progress: basic layout and native viewport delivered

Updated 2026-11-28. **Step 3.1's initial basic body-text profile is implemented and
qualified. Step 3.2's initial native viewport is also delivered; 4.1 is next.** The shared [roadmap](../../fltk-writer/roadmap.md)
tracks progress; [the profile contract](../../fltk-writer/docs/LAYOUT.md) defines
what completion means here. This is not a complete Word-compatible editor.

## Delivered in 3.1

| Area | Actual behavior |
| --- | --- |
| Canonical topology | DocumentState-owned ordered stories/blocks, nested tables, cell content, linked text-box flows, note stories and image attachment/geometry |
| History/compatibility | One text/topology undo authority; atomic closure deletion, stable IDs, exact old/late live-range restoration, story-aware joins/REF |
| Shaping | Optional installed shaping target, immutable copied font bytes, worker-local HB font/buffer, twip glyph/cluster/extent output and GDEF caret data |
| Paragraph analysis | FriBidi paragraph levels/per-line reorder, basic script itemization and explicit whole-grapheme ordered font fallback |
| Line/page flow | Unicode opportunities, greedy/emergency grapheme fitting, LTR tabs, soft/empty lines, indents, spacing, alignment/word justification, real automatic/explicit page flow |
| Geometry queries | Retained line/page/glyph output, grapheme caret stops, GDEF/marked approximate ligature positions, hit testing and reversed/bidi selection boxes |
| Shared output | Same LayoutResult to direct bitmap and PDF, without renderer shaping or repagination |

## Verified evidence

Windows x64, MSVC 19.44 Release:

- Typelior source/installed app suites: **5/5 each**; installed-core standalone
  semantic/structure suite: **2/2**.
- Writer component **3/3**, headless core **1/1**, installed core/view consumers
  **1/1 each**; optional installed directed-run consumer **1/1**.
- Installed layout suite **5/5**: paragraph/geometry scenarios, two upstream Unicode
  18 bidi conformance executables, canonical output producer and independent PDF
  verifier. Source/data/font/tool pins are in tests/layout/source-manifest.json.
- Independent libunibreak **6/6**, including all **19,338** Unicode 17 line cases.
- Pinned output: **four pages, 55/55/51/1 lines**, independently extracted from PDF;
  **80** unchanged combining sequences, embedded fonts/ToUnicode and first-page
  direct-vs-Poppler ink bounds within two pixels in all **55** line regions.
  All four PDF pages were visually inspected.
- Synthetic fonts verify actual whole-grapheme fallback plus the difference between
  an authored GDEF one-third ligature caret and a marked approximate subdivision.

Counts describe separately configured suites, not an inflated total of independent
features. No representative performance result or Word layout equality is claimed.
The old poc/structure sidecar remains historical research; production topology is
now the real canonical model and its public-API tests.

## Explicit boundaries and next step

The qualified profile records Unicode 18 for graphemes/HB/bidi and Unicode **17**
for line breaks (ADR-028/029). Newly assigned-script behavior and a future line-data
upgrade require separate qualification. It does not claim universal Unicode 18
layout support. The base font fixture is Liberation Serif with exact pinned bytes.

Initial layout rejects tables/objects/inline fields, RTL tabs and justified tabs
rather than silently omitting or misdrawing them. Canonical rich topology exists;
actual table/frame/note/wrap/field layout remains later work. Styled runs, exact
line-spacing rules, full script-extension tailoring, keep/widow/orphan behavior,
sections, hyphenation, optimal breaking and incremental caches are still open.

Step **3.2** now adds a layout-driven native page viewport with scroll/zoom, page
drawing and hit testing over this canonical output. The diagnostic view remains
separate. This provides read-only text selection; typing/IME remains step 4.1.
DOCX roundtrip, recovery, IME, Scheme/AI providers and production review remain in
later roadmap phases. Detailed setup and artifacts are in [layout tests](../tests/layout/README.md).

The initial profile also rejects non-LF break controls and discretionary soft
hyphens with source intact; their bidi/rendered-break semantics need a later
qualified profile. These are explicit support limits, not silent data loss.

## Delivered in 3.2 (2026-11-28)

- Optional installed paged-view and renderer components, separate from core and
  diagnostic view. One production Cairo/FreeType bridge now serves native display,
  RGB and embedded-font PDF; the earlier test-only duplicate was removed.
- Shared background LayoutSession, one coalesced pending snapshot, cooperative
  cancellation, current-revision publication/error recovery and joined lifetime.
- Independent native view/window scroll, .25..4 zoom, fit width, page hits and tracked
  mouse/drag selection; per-view RGB LRU bounded at 16 MiB. Workspace light/dark
  leaves white paper and authored layout unchanged. Device-density sampling is
  implemented; the measured screen fixture ran at device scale 1.0.
- Typelior defaults to paginated preview with four compiled unmodified Liberation
  Serif 2.1.5 faces, real bold formatting, multi-page content and an authored break.
  Fixed fonts stabilize preview/references; a future general resolver must support
  installed and document fonts with explicit substitution reporting.

Windows/MSVC Release: source/installed app **5/5 each**, component **3/3**, installed
viewport **2/2**, updated production-renderer/layout suite **5/5**, and core-only
consumer from the full SDK **1/1** with all optional package discovery disabled.
The viewport fixture exports three pages and checks all **55** first-page screen
line regions against an independent Poppler PDF raster within three device pixels.
PDF fonts/Unicode and **80** exact combining sequences are verified independently.
The four-page canonical proof still extracts **55/55/51/1** lines. Native screenshots
and PDF-derived previews were visually inspected.

Architecture, ownership and geometry are in writer's [VIEWPORT.md](../../fltk-writer/docs/VIEWPORT.md);
[viewport setup/artifacts](../tests/viewport/README.md) documents the test producer.
This does not establish Word parity, representative performance, other platforms,
rich-object painting, DOCX IO or complete editing. Raster sampling is on the GUI
thread; layout is background full recomputation. Next is **4.1 input/editing/recovery**.
