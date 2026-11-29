# License scope during development

New maintained C++ and Python sources explicitly grant LGPL-3.0-or-later, matching
writer's new component code. The full LGPLv3 and referenced GPLv3 texts are included.
The root GPLv2 LICENSE was present in the initial repository and is retained; it
must not be interpreted as downgrading LGPLv3 writer code to GPLv2-only. No original
third-party code has been relicensed. The initial repository contained no app source.

This source-only development build is not a complete release license inventory.
Before distributing, align the root project license declaration with the explicit
new-source grants and supply all actual FLTK/utf8proc and future dependency notices,
source/relinking provisions and build instructions. The copied utf8proc notice is
retained. Word reference equipment is optional and is not shipped with Typelior.

The optional typography probe additionally links HarfBuzz and FreeType. Their main
notices and the selected FreeType FTL text are retained in typography/. Portions of
this software are copyright (C) 1996-2026 The FreeType Project (https://freetype.org).
All rights reserved. Full module/font notices and an offline source inventory are
still release work; the installed test font is not redistributed.

The optional rendering probe selects Cairo's LGPL 2.1 alternative with pixman/zlib
notices retained in rendering/. Its local Windows repair remains a separate patch;
no upstream files are silently relicensed. Ordinary app targets do not link these
research libraries yet. The current copied utf8proc notice is from 2.12.0.

The paginated preview embeds the four unmodified Liberation Serif 2.1.5 style
faces under SIL-OFL-1.1, independently of application licensing. Complete upstream
LICENSE/AUTHORS and exact release/file hashes are in resources/fonts. Bundle those
notices with a distributed preview. Fonts are build-time resources, not a runtime
system-font dependency. This preview policy does not prohibit installed or document
fonts in the future general resolver. Rendering dependency notices are retained
in the sibling writer LICENSES/rendering inventory; release packaging remains open.

Recovery uses unmodified SQLite 3.54.1, whose public-domain dedication is retained
in sqlite.txt. Its source/archive pins are in cmake/sqlite-source.json. Native chrome
reuses fltk-css (LGPL component in the sibling repository); its source/license must
accompany release materials as applicable. No Qt/encrypted ZC4 SQLite is linked into
this recovery adapter. Source distribution/clean-machine packaging remains a release gate.
