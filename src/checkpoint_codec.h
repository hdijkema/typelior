// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/document.h>
#include <span>

namespace typelior {
// goal: Serialize one coherent host checkpoint without using C++ object layout.
// result: Versioned little-endian bytes preserving current model fields and ID
//         frontier. Decode validates the whole graph before returning ownership.
//         Without named definitions: plain v1, pixels v2, character spans v3.
//         Named definitions/links use v4; all previous versions remain readable.
//         Appearance uses bounded v5 extensions; legacy-only content retains its
//         prior version/bytes. Older applications reject v5; SQLite is unchanged.
// internals: Explicit bounded field codec, UTF-8 and Document restore validation;
//            no GUI, database, history stack or live selection is serialized.
std::vector<unsigned char> encode_checkpoint(const turjan::DocumentCheckpoint& checkpoint);
turjan::DocumentCheckpoint decode_checkpoint(std::span<const unsigned char> bytes);
std::string checkpoint_checksum(std::span<const unsigned char> bytes); // FNV-1a, corruption check, not authentication.
} // namespace typelior
