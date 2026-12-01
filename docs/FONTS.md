# Installed fonts and canonical output

Normal paginated Windows startup lists all family names exposed by DirectWrite,
alongside the three pinned bundled Liberation families. Home, Modify style and
Style font use the same catalog. Selecting a family loads the closest actual
OpenType face lazily. Enumeration does not copy every installed font into memory.
Collection indices and variable-instance coordinates remain attached to exact
immutable bytes; document, style preview and PDF receive the same resources.

```mermaid
flowchart LR
    OS[Windows DirectWrite metadata and face stream] --> C[Typelior FontCatalog]
    UI[Home or private style draft] --> C
    C --> V[Prepare candidate command and fonts]
    V --> D[Canonical document command]
    V --> S[LayoutSession resource generation]
    D --> S
    S --> O[Shared page RGB and embedded-font PDF]
    C --> P[Canonical synthetic style preview]
```

The app validates candidate used fonts before publishing formatting/style edits.
Replacing session resources preserves the document, views and undo history. Each
background job retains its immutable resource set and generation; obsolete jobs
cannot publish even when the authored document revision has not changed.

Real B/I faces take priority. Missing effects are synthesized from the closest
usable face, so Century supports bold/italic without separate installed faces.
The immutable synthesis flags follow the face through shaping, preview, document
ink, bounds and PDF. Unsupported formats still report an error. This is family
selection, not a complete weight/stretch/axis UI. Latin
fallback is explicit, not a claim of full multilingual/color-emoji coverage. The
catalog is a startup snapshot. Missing fonts in restored documents currently cause
an error; an interactive substitution workflow remains future work. Non-Windows OS
catalogs are not yet implemented. Deterministic smoke/recovery tests retain pinned
bundles; separate tests explicitly qualify actual Windows resources.

Synthetic bold uses the existing FreeType/Cairo emboldening and HarfBuzz advance
adjustments. Synthetic italic uses HarfBuzz slant plus an explicit Cairo font matrix
shared by RGB/bounds/PDF. The FT oblique synthesis flag is deliberately avoided:
source-backed probing found a reversed slant in generated PDF subsets. PDF retains
selectable Unicode text and embedded font subsets. These are our defined fallback
policies, not a claim of exact Word-version geometry. SDK 0.3.2 and
[ADR-046](../../fltk-writer/docs/adr/046-missing-font-style-synthesis.md) supersede the
initial strict real-face-only policy.

The existing family string is persisted; SQLite schema and payload v1-v4 remain
unchanged. OS font files are not shipped or stored by Typelior. PDF subset embedding
uses the existing output path; a font-specific embedding-permission/substitution
policy remains to be implemented for general distribution/export qualification.

See [catalog contract](../src/font_catalog.h.design.md),
[loading details](../src/font_catalog.cpp.design.md),
[preview resources](../src/style_preview.cpp.design.md),
[engine font boundary](../../../turjan-docengine/docs/FONTS.md) and
[ADR-045](../../fltk-writer/docs/adr/045-system-fonts-and-style-preview.md).

## Editable chooser and row previews

Home and both style editors now use the independent FLTK font chooser. Search and
case-folded alphabetic rows retain original catalog indexes; each visible family
name is rendered using the canonical engine at 13 pt where supported. Unsupported
row rendering falls back to native names. Shared session recents are UI state,
not document content; no new persistent preference or format field is introduced.

FontCatalog.load returns preview-only bindings without retaining them/advancing
document generation. The app caches at most 48 name masks with a 16 MiB RGB+RGBA
pixel estimate; actual resolved RGB handles theme-index changes. Exact font plan
validation still occurs when a user confirms a command. Browsing, hover and popup
cancel never mutate the document or queue a font-resource relayout.
See [ADR-048](../../fltk-writer/docs/adr/048-font-chooser-host-adoption.md).
Cloud fonts, theme-font grouping, physical IME/accessibility and other platforms
remain outside the qualified first chooser profile.
