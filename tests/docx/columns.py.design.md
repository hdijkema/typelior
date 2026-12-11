# columns.py design

Independent standard-library OPC fixture containing ordinary paragraphs and two
equal-width columns with explicit gap and separator. Source text and dimensions
are synthetic and unrelated to private input. CTest can generate the fixture for
model/native tests, or run the installed converter through three strict saves.
ElementTree inspection checks standard column attributes and paragraph inventory.
Zero count, unusable gap and unequal widths are negative cases with explicit exit
codes. It neither requires Word nor reads private documents or normal preferences.
