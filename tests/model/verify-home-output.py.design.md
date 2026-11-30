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
