# Native host list command probe

The test-owned DOCX smoke Application calls the same execute actions used by the
ribbon and menus. Explicit layout waits separate canonical edits from geometry
assertions. Decimal creation, generated marker presence, removal, Undo and bullet
conversion are asserted; two final Undos restore original definitions/membership
and the retained view selection. NativeEvents is owned by the outer DOCX wrapper.
No user store, clipboard, private DOCX or URI activation is touched.


## Restart and continue

The second synthetic paragraph gets an independent restart counter, then the actual
Continue action must bind it to the first paragraph's counter. Two Undos restore
its original membership before removal/conversion probes finish.
