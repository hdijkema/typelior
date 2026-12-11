# content_controls.cpp design

Actual Application modal test, compiled only under TYPELIOR_TEST_CAPTURE. A small
independent control fixture is exported/imported at the live ID frontier, installed
as one history entry and rendered through the shared session. A test-owned timer
chooses the second dropdown display entry and invokes Cancel/OK synchronously.
Cancel preserves the same snapshot; accept retains field ID/metadata and updates
the cache. Two Undo operations restore the old cache and complete original source.
The fixture uses the existing test process input boundary, no OS input/clipboard,
preferences, external binding or normal user application window.
