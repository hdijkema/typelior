# Local Cairo Windows build correction

The patch is against the 1.18.6 release source and changes only
src/win32/cairo-win32-system.c. The tested upstream Meson Windows configuration
targets Vista and disables DirectWrite. New MTA cleanup code still required the
opaque Win8 cookie type and unconditionally referenced dwrite finalization.

The patch includes objbase.h, declares the opaque cookie handle for the tested
pre-Win8 target and guards dwrite finalization behind CAIRO_HAS_DWRITE_FONT.
The existing runtime GetProcAddress/fallback logic is retained. No rendering,
font parsing, shaper or PDF algorithms are copied/rewritten. The original source
license remains applicable; this patch is an upstream-candidate repair, not a fork.

Static MSVC build and the installed SDK consumer pass after the patch. This does
not qualify all Windows SDK/MinGW/older OS combinations. Upstream submission and
wider compilation remain future work; nothing has been pushed externally.
