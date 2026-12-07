# fixtures.h: synthetic DOCX input packages

This test-only header owns the small stored-ZIP constructor extracted from the
model workflow test. Inline package(body, optional_family) creates bounded OPC
content types, root/document relationships, document XML and, if requested, a
document-default font style. Native tests choose Liberation Serif explicitly to
remain independent of installed fonts. The word namespace constant is shared.

Model and native DOCX tests use these bytes to trigger real file policy, not mock
callbacks. It performs no IO, imports no user file and is not an engine ZIP API.
Malformed/unsupported constructs are deliberately selected by each caller.
