# SPDX-License-Identifier: LGPL-3.0-or-later
$ErrorActionPreference = 'Stop'
if (Get-Process WINWORD -ErrorAction SilentlyContinue) { throw 'Existing Word session; skip macro probe.' }
$word = $null
$document = $null
try {
    Write-Output 'Creating isolated Word for the local synthetic macro probe...'
    $word = New-Object -ComObject Word.Application
    $word.Visible = $false
    $word.DisplayAlerts = 0
    $document = $word.Documents.Add()
    Write-Output 'Attempting to import the local test macro under existing Word policy...'
    # Do not enable Trust Access or change macro policy. Refusal is a real result.
    $project = $document.VBProject
    if ($null -eq $project) { throw 'This Word binding did not expose a usable VBProject; no policy was changed.' }
    $component = $project.VBComponents.Import((Join-Path $PSScriptRoot 'TypeliorCapture.bas'))
    Write-Output 'Running TypeliorCapture inside Word...'
    $word.Run('TypeliorCapture')
    Write-Output 'Macro returned.'
} finally {
    $discard = 0
    if ($null -ne $document) {
        $document.Close([ref]$discard)
        [void][System.Runtime.InteropServices.Marshal]::FinalReleaseComObject($document)
    }
    if ($null -ne $word) {
        $word.Quit([ref]$discard)
        [void][System.Runtime.InteropServices.Marshal]::FinalReleaseComObject($word)
    }
}
