# text_columns.cpp design

Installed-contract style model/layout qualification over the independent column
OPC fixture. It checks physical page count, balanced final column heights, separator
geometry and second-column source hits. Existing Edit::set_page exercises column
history; TextEditor whole-document replacement/Undo preserves the full source.
Hard page breaks and page-before must allocate physical pages rather than merely
advance a column. Exact checkpoint recovery and three standard DOCX saves retain
page metadata and line/border geometry. A longer synthetic route verifies physical
page continuation. The PDF artifact is isolated under an explicit output directory.
FontCatalog uses explicit qualified test resources; no Word, OS clipboard, user
recovery state or private filename is part of this test.

Selection rectangles must cover both physical columns. An independent single-column section with a different inactive gap remains one physical page; this guards against treating unused metadata as a flow change.

Independent kept-line and three-line widow cases verify that final-page balancing does not relax constraints which fit at full physical height.

## Word reference correction

The ordinary fixture must have unequal final column heights: left fills before right. A separate continuous-tail document checks balancing and three strict geometry roundtrips. Keep/widow cases opt into the continuous-tail profile explicitly; ordinary flow must not pass merely because a balanced layout is self-consistent.
