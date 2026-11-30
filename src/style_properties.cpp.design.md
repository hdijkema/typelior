# Focused nested native style dialogs

Dialog owns one native modal window, OK/Cancel actions and a simple wait/validation
loop. Its window owns heap controls. Stack callback functions/borrowed contexts
live through the nested event loop; none are retained by a document or worker.
The parent style manager passes a copied NamedStyle, so nested cancellation never
partially modifies the main draft. OK changes one property group only.

Font uses a legitimate family choice, optional point size, reusable tri-state Bold/
Italic and an illustrative native preview. Off/on/mixed map exactly to false/true/
absence. Gray dash plus translated tooltip/legend means inherit; inherited false
is never confused with explicit false. Preview uses native Times/Helvetica/Courier;
canonical document/PDF fonts still come from Turjan.

Paragraph edits inherited alignment, before/after spacing and side/first indents,
plus tri-state page break. Empty values inherit. Pure draft resolution validates
styles before OK. Advanced pagination/line spacing are not represented by inert
controls. Tabs uses a native browser, position field and Set/Delete/Clear all;
positive values are sorted/unique. A separate native inheritance checkbox preserves
the distinction between absent and explicitly empty stops. Current scope is left
stops in points, not decimal/right/center/bar tabs or leaders.

Ordinary momentary buttons notify on release, avoiding double Set/Delete actions.
Inputs/choices update draft previews on change. Validation errors retain the nested
draft and show a translated alert. Main/child Cancel, all three editors and actual
optional engine values are qualified in Typelior's synthetic native app smoke.
Light/dark captures visually qualify gray states, labels and placement; no engine,
ABI or payload version changes are introduced by this UI refinement.
