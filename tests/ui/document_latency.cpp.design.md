# Owned native event-to-flush measurements

Two fixture-owned windows share one document/session. Complete process-local text-event payloads exercise typing while normal widget polling publishes current geometry. The harness measures until both views hold the exact current revision and flushes owned painting; visible tile storage, exact text order and grouped Undo are asserted. Output goes to an explicit fresh directory, or a fresh child for repeatable CTest. No normal application preferences/recovery, system clipboard/input, user Word session or desktop screenshot is accessed. Results include widget timers/painting but exclude physical keyboard and display compositor latency and host ribbon/status work. Five samples are descriptive, not a p95 service-level claim.

The ordinary typing target excludes paragraphs with object-replacement atoms, so the latency samples cannot accidentally measure only an image-only paragraph. The independent native document-input probe retains its object-adjacent burst and whole-document selection/replacement/Undo coverage.


## Extended large-input campaign

`--campaign` selects ordinary body text at the beginning, middle and end of an
explicit read-only input. Each location receives twelve insert/backspace pairs
and a 48-character burst, including spaces that can change wrapping. Exact source
text, two current views, retained paint tiles and grouped Undo are asserted.
The final geometry after each phase is compared with an independent cold layout
using `tests/layout/layout_compare.h`, outside the measured interval. CSV records
event-to-flush and event handling separately, immediate publication and shaping
counters; the summary gives median, p95, maximum and count strictly below 10 ms.
The default CTest path retains a five-event control. Host ribbon/recovery work is
not included and must be qualified separately before an application-wide claim.

Observer timestamps separate canonical commit, layout publication and view refresh.
Undo restores the pre-burst source across all groups if a slow fallback legitimately
crossed the editor's one-second typing-group timeout; the group count is reported.
