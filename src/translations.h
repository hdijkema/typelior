// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <string_view>
namespace typelior {
// Borrow a UTF-8 Dutch catalog value, or return the unchanged message ID.
// Catalog values live for the process; a missing ID retains the caller's lifetime.
// GUI text only: never translate authored document text or stored style identities.
std::string_view dutch_translation(std::string_view id) noexcept;
}
