# Actual Home controls and independent font/PDF inspection

The explicit executable/directory CLI invokes only --smoke with an isolated capture
path, bypassing normal user recovery. The app exercises real native font choices,
editable size callback, mixed state, style-gallery actions, indent and the modal
paragraph dialog's Cancel/Apply. Its optional sample applies Title/Heading and Mono
through those callbacks and writes the actual canonical Cairo PDF and screenshots.

pypdf requires embedded Serif/Sans/Mono faces with ToUnicode and checks retained
synthetic document/table text. Poppler renders the first page for visual inspection.
The script records verification.json and checks light/dark/narrow artifact presence.
It does not recreate a PDF or claim a new pixel-equivalence/Word compatibility test.

Run with the explicit test-tool Python containing pypdf and Poppler on PATH:

```powershell
C:/devel/dependencies/build-tools/Scripts/python.exe tests/model/verify-home-output.py `
  build/Release/Release/typelior.exe build/home-output
```

The native executable requires a Windows display; subprocess timeout is 30 seconds.
Tests use no normal recovery, patient data, system clipboard or Word process.
Ordinary build/use has no Python/Poppler dependency. Inspect home.png,
home.png.styled-dark.png, home.png.narrow.png and pdf-page-1.png after generation.

## Responsive ribbon capture

The same synthetic app smoke also narrows Home and invokes the real font choice
inside its compact group panel, then undoes the edit and restores wide controls.
Capture mode writes home.png.font-panel.png in addition to wide/dark/narrow outputs.
The proof still inspects actual canonical PDF fonts/text; it makes no new claim of
Word parity, complete installed-font selection or modeless panel dismissal.

## Expanded style gallery captures

Optional smoke also writes home.png.styles-popup.png and
home.png.styles-popup-dark.png from the real six-item grid. Cancel retains snapshot
identity, Enter applies Quote and undo restores the selection's paragraph styles.
The script still independently checks actual production PDF fonts/text; UI samples
are illustrative native glyphs, not a canonical preview-font equivalence test.

## Actual selected-word output

The optional sample now applies Sans bold/italic only to cafe inside the Unicode
paragraph and captures .characters.png with that word selected. The Mono sample
uses a real nonempty selection. This exercises changed character scope while the
font-family/PDF check still reads production output. Point-size/font verification
per word additionally lives in tests/layout/verify-characters.py.

## Managed style output

Optional smoke captures now include actual light/dark style-manager drafts. Both
files must exist alongside selected-character output; the report states the actual
paragraph-definition inheritance profile without claiming full Word precedence.

## Nested editor artifacts

The optional production smoke must emit light/dark Font, Paragraph and Tabs images
alongside the main style manager. It still independently inspects actual embedded
fonts/Unicode PDF; native dialog previews do not assert exact document shaping.

## Searchable font popup artifacts

The same explicit smoke now also captures .font-chooser.png and
.font-chooser-dark.png; both must exist. Actual search/Enter/Escape handlers run in
Home and nested style modals. The app asserts unchanged snapshots/font generation
on browsing/cancel, while confirmed selection uses the real character command.
These row samples now use exact canonical fonts through the host adapter; the
separate production PDF verification still checks retained embedded fonts/text.
