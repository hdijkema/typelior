# Compiled presentation resource template

Embed the two maintained Office CSS files as named raw string arrays in a generated
private header. CMake reads the source files and tracks them for reconfiguration.
Runtime presentation has no working-directory or stylesheet-file dependency. This
header does not contain authored document style/font data. The input CSS files have
separate adjacent designs; generated build headers require no independent source doc.
