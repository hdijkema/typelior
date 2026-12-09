# Installed link input and embedding hooks

Consumes only installed writer/engine APIs with a pinned font and test-owned native
window. Complete synthetic mouse fields are restored even on exceptions. Plain
click must not activate; Ctrl click and readonly activation must reach only the
mock host callback. Generic context receives canonical snapshot/hit/window-local
coordinates, and replacing/clearing callbacks must be safe. Browsing leaves source
and layout identity unchanged. No URI, system clipboard or physical input is used.
RUN_SERIAL and a bounded timeout are mandatory. This does not qualify every OS
input device, tooltip appearance or full Word navigation behavior.
