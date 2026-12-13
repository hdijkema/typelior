# Independent complete geometry comparison

Shared qualification helper for the headless phase probe and owned native latency
campaign. It compares all pages and line source ranges, font/style/glyph geometry,
carets, clusters, images/rules, cell/frame/border geometry and clipping. Performance
counters and resource addresses are not appearance. Mismatches throw to fail the
calling test. The public uncached paginator supplies the independent reference;
this helper neither computes expected layout nor changes canonical inputs.
