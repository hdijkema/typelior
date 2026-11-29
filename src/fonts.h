// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <fltk_writer/layout.h>

// goal: Supply deterministic preview fonts without OS lookup or runtime files.
// result: Four owned immutable Liberation Serif 2.1.5 faces and style bindings.
// internals: embed-fonts.cmake generates compiled arrays from checked-in upstream
//            font bytes. Each FontFace copies its input; callers can share faces.
std::vector<fltk_writer::FontBinding> preview_fonts();
