# Scientific DOCX fixture

This standalone Python test constructs synthetic OMML fractions, scripts, indexed
roots, nested arrays with empty rows, and display equations. Its external image
uses example.invalid and no embedded media; fixtures never download it. Alternate
prefixes and independent ElementTree/ZIP inspection verify three standard saves.

The fixture checks the exact semantic math tree, display container, original URI,
External image relationship, square/largest wrapping and retained hyphen policy.
Negative cases cover unknown structures, missing/duplicate scripts, active forms,
nonidentity cropping and an unsupported wrap side. run() requires explicit return
codes; malformed input cannot count as a successful unsupported-feature notice.
`fixture DIRECTORY` creates only synthetic input for the native/layout consumers.
Private acceptance documents are never loaded by this committed script.

The fixture also declares an unavailable synthetic family with an explicit bundled alternative, verifies standard fontTable export, and rejects duplicate/cyclic alternative policy. Run family identity must remain authored, independently of actual fallback bytes.
