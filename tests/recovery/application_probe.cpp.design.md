# Isolated application recovery probe

Application::recovery_test implements the existing explicit-path restart probe,
separated from normal main.cpp. It requires the caller to have constructed an
isolated RecoveryStore; otherwise it rejects. It authors synthetic Unicode text,
a linked Normal definition and a direct bold span, flushes the actual worker and
compares reopened checkpoint bytes with the current document.

The private Application owns all state; this method creates no alternate model.
The diagnostic main entrypoint supplies the explicit path. It never falls back to
normal user recovery/preferences and does not interact with patient/key files.
