# Actual Font Advanced selector probe

The test-owned DOCX Application opens the real Font modal, switches to its Advanced
tab and chooses standard/contextual or explicit none through the Ligature policy
control. Cancel must preserve the snapshot; OK must change selected source character
formatting. Three final Undos restore the synthetic text/runs/selection. Layout waits
separate source publication from geometry. The outer NativeEvents boundary isolates
physical input. The probe never uses user recovery, clipboard or a Word process.
