# Installed fonts and canonical output

Normal paginated Windows startup lists all family names exposed by DirectWrite,
alongside the three pinned bundled Liberation families. Home, Modify style and
Style font use the same catalog. Selecting a family loads the requested actual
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

Real B/I faces are selected; absent variants and unsupported formats are reported
explicitly. This is family selection, not a complete weight/stretch/axis UI. Latin
fallback is explicit, not a claim of full multilingual/color-emoji coverage. The
catalog is a startup snapshot. Missing fonts in restored documents currently cause
an error; an interactive substitution workflow remains future work. Non-Windows OS
catalogs are not yet implemented. Deterministic smoke/recovery tests retain pinned
bundles; separate tests explicitly qualify actual Windows resources.

The existing family string is persisted; SQLite schema and payload v1-v4 remain
unchanged. OS font files are not shipped or stored by Typelior. PDF subset embedding
uses the existing output path; a font-specific embedding-permission/substitution
policy remains to be implemented for general distribution/export qualification.

See [catalog contract](../src/font_catalog.h.design.md),
[loading details](../src/font_catalog.cpp.design.md),
[preview resources](../src/style_preview.cpp.design.md),
[engine font boundary](../../../turjan-docengine/docs/FONTS.md) and
[ADR-045](../../fltk-writer/docs/adr/045-system-fonts-and-style-preview.md).
