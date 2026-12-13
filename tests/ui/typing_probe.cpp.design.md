# Actual Typelior typing qualification

Test-build-only `--typing-probe INPUT OUTPUT` requires an explicit read-only DOCX
and a fresh output directory. The smoke constructor suppresses user preferences,
uses system fonts and writes automatic recovery only to that new directory.
The real application opens the input, shows its ribbon/style dock, receives complete
process-local text/Backspace events, publishes current layout and flushes painting.
No physical input, clipboard, existing user recovery or Word session is accessed.

Top/middle/end controls include twelve insert/deletion pairs and a 48-character
burst. Exact source order is asserted. CSV and summary report event handling,
event-to-flush, immediate publication, median, p95/p99/p99.9/p99.99, maximum and count below 10 ms.
This includes host status, ribbon, style selection and recovery scheduling;
physical keyboard/compositor time is outside scope. After timing, the published
geometry is compared with the independent cold paginator. Endurance also verifies
all original paragraph identities/text and the object ID frontier. DOCX roundtrip
qualification remains in the independent format suites.


Optional final CLI argument is an explicit 1,000..1,000,000-event endurance budget.
Balanced 64-character insert/delete bursts cycle through top/middle/end source
paragraphs and restore their original text. The actual count is even and may be
one below an odd request. CSV flushes by block and progress prints every 1,024
events, outside timed intervals. Nearest-rank p95/p99/p99.9/p99.99 are reported;
100,000 or more samples are needed for meaningful tail observations. The agreed
targets are p90 <10 ms, p99 <30 ms, p99.9 <50 ms and p99.99 <150 ms. Native test
safety/source assertions remain separate from machine-dependent performance goals.


The first accepted threshold was revised from p95 to p90 on 2026-12-13. The CLI
keeps its diagnostic p95 output; retained CSV supplies nearest-rank p90, and the
exact count below 10 ms independently proves the requested 90% condition. Do not
attribute the rejected rendering experiment to the qualified binary.

After cached structural preflight was introduced, the final independent reference
explicitly calls public layout_document with retained session fonts. It must not
use session.preview, which may legitimately reuse natural measurements.
