# Host hyperlink workflows and content menus

Application owns Ctrl+K native modal drafts, unlink commands, explicit activation
policy and per-view context composition. The dialog edits one paragraph range or
the link under a caret. Cancel changes nothing; validated OK uses the retained
revision for one canonical command. Text replacement and semantic target changes
are atomic. New links receive direct blue/underline appearance, while existing
formatting remains independent; unlink removes metadata without guessing which
authored appearance to clear. Readonly rejects modifications.

The reusable writer supplies canonical source/coordinates and activation values.
The host handles #bookmark navigation and explicit http/https/mailto launches only.
No import/render/test automatically launches a URI. Other opaque targets remain
editable/preserved but cannot be opened here. Link context offers open/edit/remove/
copy address; body fallback offers normal text actions. Nonlink cells defer to the
existing table context. Menus use fltk-css and cursor-local coordinates; copied
values, source identity and widget tracking guard popup lifetime.

Right-click retains an existing ordinary, block or table selection when the hit
lies inside its canonical interval. Otherwise it places a caret at the hit before
dispatch. Scheme checks are ASCII case-insensitive without rewriting the target.
After a committed modal edit, TextEditor selects the new canonical range directly;
the asynchronous layout/view refresh follows. Calling the geometry-dependent view
select at that point would reject a valid edit while layout is pending.
Imported link metadata can end inside a combining grapheme; visible selection
expands to surrounding grapheme boundaries while retaining exact scalar link
bounds. These bounds are calculated before publication.
Synthetic smoke mode propagates dialog failures to CTest instead of blocking in an
unattended error alert; interactive errors keep the draft available for correction.

Application outlives view callbacks. Callbacks may be replaced/cleared for another
host. Native synthetic tests exercise modal Cancel/OK/unlink/Undo without actual
launch or system clipboard. Internal targets with missing bookmarks report a
host error. General multi-paragraph link creation, rich clipboard and PDF link
annotations remain later scope.


## DOCX note parts and authored markers (2026-12-10, SDK 0.32)

Generic content menus now also consult canonical note_navigation_target. Managed references offer Go to note; note text offers Return to note reference. Snapshot/widget lifetime is rechecked after popup, then existing select/focus reveals the target without editing source/history. Both kinds use the same path; unrelated cell context still falls through to table menus.


Content context lookup also recognizes a local control atom at its before/after source caret and offers Edit value. Stable ID/snapshot/revision and widget lifetime are rechecked across the popup; nested cell controls retain ordinary table context behavior.
