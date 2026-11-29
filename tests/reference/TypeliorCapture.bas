Attribute VB_Name = "TypeliorReference"
' SPDX-License-Identifier: LGPL-3.0-or-later
Option Explicit

' Execute only on the generated synthetic case directory, never on active user files.
Public Sub TypeliorCapture()
    Dim root As String, target As String, entry As Variant
    Dim doc As Document, logFile As Integer
    root = "C:\devel\zc5\FLTK\typelior\build\reference-inputs\"
    target = "C:\devel\zc5\FLTK\typelior\build\word-macro-output\"
    If Dir(target, vbDirectory) <> "" Then Err.Raise 5, , "Choose a fresh macro output directory"
    MkDir target
    logFile = FreeFile
    Open target & "progress.txt" For Output As #logFile
    On Error GoTo Failed
    For Each entry In Array("paragraph-spacing", "tabs", "page-break", "character-format", "unicode", "soft-break")
        Print #logFile, "Opening " & entry
        Set doc = Documents.Open(FileName:=root & entry & ".docx", ReadOnly:=True, AddToRecentFiles:=False, Visible:=False)
        doc.Repaginate
        Print #logFile, "Pages " & doc.ComputeStatistics(wdStatisticPages)
        Print #logFile, "Saving DOCX " & entry
        doc.SaveAs2 FileName:=target & entry & "-word.docx", FileFormat:=wdFormatXMLDocument, AddToRecentFiles:=False
        Print #logFile, "Exporting PDF " & entry
        doc.ExportAsFixedFormat OutputFileName:=target & entry & ".pdf", ExportFormat:=wdExportFormatPDF, OpenAfterExport:=False, IncludeDocProps:=False
        doc.Close SaveChanges:=wdDoNotSaveChanges
        Set doc = Nothing
        Print #logFile, "Complete " & entry
    Next entry
    Close #logFile
    Exit Sub
Failed:
    Print #logFile, "Error " & Err.Number & ": " & Err.Description
    Close #logFile
    If Not doc Is Nothing Then doc.Close SaveChanges:=wdDoNotSaveChanges
End Sub
