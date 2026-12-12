# Windows metadata and lazy exact-face acquisition

Data owns DirectWrite factory/collection COM references, family-name/index mapping,
loaded bindings and a monotonically increasing resource generation. Construction
enumerates names only; UTF-16 metadata is converted to canonical UTF-8. English
family names are preferred where present. Font bytes are not eagerly loaded.

ensure first checks the loaded key, then selects the closest real 400/700-weight,
normal-stretch face. A large mismatch penalty gives real matching B/I priority;
intrinsically bold/italic-only families can still use their nearest real design.
DirectWrite simulated faces are skipped because our portable engine owns fallback
effects. Requested B/I absent in the chosen real face becomes FontSynthesis.
It acquires a single-file OpenType stream, bounds its size to 128 MiB,
copies bytes into FontFace and retains its collection index. A matching bundled
Liberation Serif face is the explicit Latin-coverage fallback. Native stream
fragments are released on success and exception; COM references use RAII. Adding
a binding is the final publication step, so failure leaves the generation intact.

Variable instances retain real fvar coordinates. DirectWrite also exposes static
axis descriptors; zero-range axes are excluded, and little-endian DirectWrite tags
are converted to big-endian OpenType tags. Turjan validates and applies identical
coordinates in HarfBuzz shaping and FreeType/Cairo output.

The host prepares candidate formatting/style edits, ensures their used resources,
then updates LayoutSession before publishing the actual command. Failed loading
does not partly author the document. Accepted preview loads may warm this cache
even when the dialog is cancelled; they do not author or persist anything.

Limitations: startup catalog only; no family refresh UI, weight/stretch/
axis controls, multi-file/legacy bitmap faces, comprehensive script fallback or
missing-font substitution workflow. Existing documents naming an unavailable font
can fail to open; a future explicit substitution policy must address that. Family
names use the existing codec; OS font files are neither bundled nor stored there.
PDF uses the existing subset embedder; font-specific embedding permissions still
need a dedicated policy before general font redistribution/export qualification.

The Windows synthetic probe proves discovery, four real Arial variants, lazy
resource replacement, Bahnschrift variable output, forced fallback over bundled
regular outlines and actual Century fallback where installed. It does not prove every
installed font, every glyph/script or other operating systems.

## Separate load from retention

load now owns the actual face-selection/stream-copy path, returning a binding while
a local Fragment guard releases the borrowed native stream fragment on all exits.
It first reuses a loaded binding where available. ensure returns for known keys or
publishes load's successful result and increments generation once. Chooser previews
therefore do not accumulate document font bindings, change its generation or queue
background document layout. The synthetic font probe asserts this separation.


## Note-part integration (2026-12-10)

ensure_document now retains explicit NoteMarker fonts as well as paragraph/default spans. A family used only by the generated numeral must be present in shared layout resources; unused style definitions remain metadata.


## Memo compatibility increment (qualified Windows profile)

Used list marker appearance now participates in explicit immutable font resolution alongside paragraph runs and note markers. Font availability remains a host concern; the standalone engine receives concrete bytes/faces.


## Authored font alternatives (scientific profile)

ensure_document installs the current snapshot's explicit font alternatives. When policy changes, cached alias bindings are retired while real installed/bundled families remain valid. load first prefers a real available authored family, otherwise follows its validated alternative chain and returns immutable exact font bytes under the original binding identity. No style name is rewritten, unknown families without an authored alternative still fail visibly, and no external font file is opened by a document-controlled path. This supports standard DOCX altName without a per-document font-name special case.
