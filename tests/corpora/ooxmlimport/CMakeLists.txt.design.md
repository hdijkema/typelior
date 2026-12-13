# Separate compatibility-target registration

A script-only optional CMake project requires Python 3.10, explicit existing cache
and native DOCX consumer. It enumerates the inventory into 164 individually named
CTest cases plus the synthetic harness guard. Every native reject remains a real
failure; there is no WILL_FAIL/skip/xfail translation. Cases write separate reports,
so headless parallel CTest runs do not overwrite each other's summaries. Each test
has a 110-second budget for five bounded native stages. Configuration and tests
never fetch bytes or build a replacement engine. The ordinary host suite can stay
independent of corpus setup, while this campaign honestly reports unfinished work.
