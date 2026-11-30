// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/layout.h>

// goal: Supply deterministic preview fonts without OS lookup or runtime files.
// result: Twelve immutable Liberation Serif/Sans/Mono 2.1.5 faces/style bindings.
// internals: embed-fonts.cmake generates compiled arrays from checked-in upstream
//            font bytes. First use copies bytes once; later calls share faces.
std::vector<turjan::FontBinding> preview_fonts();
