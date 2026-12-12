# Host font-resource contract

FontCatalog is an application-owned, GUI-thread adapter. It discovers installed
family names, loads only requested family/bold/italic resources and supplies owned
immutable Turjan FontBindings. It contains no document commands, persistence or
widget. The engine never discovers OS fonts itself.

families() borrows the startup catalog until destruction. The three bundled
Liberation families come first; sorted, deduplicated Windows family names follow.
ensure(style) is idempotent for a loaded family/B/I key. ensure_document(snapshot)
visits used paragraph defaults and direct character spans, including cell text;
unused style definitions need no bytes. bindings() returns a cheap owning copy,
and generation() changes only after a successful new binding. Sizes do not create
separate resources. Real matching faces take priority; missing B/I effects become
explicit immutable FontSynthesis inputs. Unsupported formats still fail visibly.

font_catalog() is the application-lifetime singleton. use_system_fonts must be
called before first use: normal Windows startup enables discovery; deterministic
smoke/recovery fixtures disable it. The separate OS-font tests enable it explicitly
and use only synthetic documents. Non-Windows builds retain bundled families;
other OS discovery adapters have not been implemented or qualified.

See [implementation](font_catalog.cpp.design.md) and
[font architecture](../docs/FONTS.md) for loading, failure and export limits.

## Preview-only owning loads

load returns an owning FontBinding without retaining new resources or changing
generation. It reuses an existing exact binding where possible and otherwise loads
the same byte/index/axes/effect/fallback plan transiently. It is const but still
GUI-thread-only due to the host OS adapter. ensure is the only persistent catalog
publication path; previews can discard returned resources without relayout.


## Authored font alternatives (scientific profile)

Document loading now admits document-authored alternative family policy. ensure_document synchronizes and invalidates alias resources as needed; load may resolve a missing requested family through that policy while preserving FontBinding.family. Raw load without a preceding document policy retains the previous explicit unavailable-font failure. Snapshot names remain unchanged across save/recovery.
