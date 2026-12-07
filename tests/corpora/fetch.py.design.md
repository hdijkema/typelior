# Explicit fixture acquisition

The developer invokes this script before offline tests. It reads the pinned
manifest, restricts HTTPS raw-content URLs to the selected upstream revision,
bounds each response and checks exact size/SHA256 before exclusive file creation.
Already cached files are verified; mismatching files are never silently replaced.
The upstream notice is handled through the same identity path.

The only owned output is the explicit cache. No binary is installed into the
application or committed by the script. It does not run upstream programs, follow
OOXML relationships or grant document-redistribution rights. CMake/tests never
call this script. Failed downloads leave no unverified target file.
