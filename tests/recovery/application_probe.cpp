// SPDX-License-Identifier: LGPL-3.0-or-later
#include "../../src/application.h"
#include "../../src/recovery.h"
using namespace turjan;

// Test-only callers supply an isolated path. This exercises actual startup,
// automatic storage and restart without reading normal user recovery files.
int Application::recovery_test() {
    if (!recovery_) throw std::logic_error("Recovery test requires an explicit store");
    document_->edit("Application recovery test", [](Edit& edit) { edit.insert({1, 0}, "Persisted caf\xC3\xA9. ");
        const auto id = typelior::ensure_preset(edit, typelior::ParagraphPreset::normal); edit.apply_named_style(1, id);
        edit.format_characters(1, 0, 9, {{}, {}, true, {}}); });
    recovery_->flush();
    const auto loaded = typelior::read_recovery(recovery_path_);
    if (!loaded || typelior::encode_checkpoint(loaded->checkpoint) != typelior::encode_checkpoint(document_->checkpoint()))
        throw std::runtime_error("Application recovery did not publish the complete revision");
    return 0;
}

