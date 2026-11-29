# Owned image resource contract

The core-only synthetic executable adds a 2x2 RGBA image at a canonical bookmark.
Its pixels include opaque, half-alpha and fully transparent colors. Mutating the
caller buffer must not change authored bytes. Unrelated edits retain the same
immutable resource allocation; deletion/undo/redo and old snapshots preserve its
lifetime. Checkpoint import independently copies pixels across the trust boundary.

Zero, extreme/oversized dimensions, multiplication limits and truncated byte arrays
reject without publishing state. A forged non-image owner rejects on import.
No file decoder, image painting, clipboard, GUI, font or recovery store is used;
resource ownership is the scope, not a claim of inline-image editor support.
