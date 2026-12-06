# Native connected-span editing and resize proof

Owns one synthetic Document/LayoutSession and two native paged views. Six
insert/Undo cycles on a continued spanning paragraph verify exact UTF-8 source
bytes, line conservation, current second-view geometry and the visual occurrence.
Column drags at .75/1/1.5 zoom must preserve the complete 6600-twip table extent;
a spanning owner's off-page start row must not shrink that extent. Edits occur only
on release and Undo restores automatic widths. A visible flowed row-edge drag
must not author a physical height. Repeated headers and readonly retain their
existing behavior. Captures owned windows and restores borrowed FLTK event fields.
These injected events do not certify OS/DPI transitions or sustained stress.

The exact bottom edge of the continued owner is also dragged at .75 zoom. The
logical-row lookup includes that boundary, preserving the complete width there.
