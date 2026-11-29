# SPDX-License-Identifier: LGPL-3.0-or-later
param(
    [string]$InputDirectory = (Join-Path $PSScriptRoot '../../build/reference-inputs'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '../../build/word-capture'),
    [string]$PythonExecutable = (Join-Path $PSScriptRoot '../../../../../dependencies/build-tools/Scripts/python.exe'),
    [int]$TimeoutSeconds = 55,
    [switch]$SkipPdf,
    [switch]$ObserveOnly
)
$ErrorActionPreference = 'Stop'
# COM marshalling belongs to the existing pywin32 binding, not PowerShell variants.
if (-not (Test-Path -LiteralPath $PythonExecutable)) {
    throw 'Provide PythonExecutable with pywin32 installed; normal app builds do not need it.'
}
$captureArguments = @('-u', (Join-Path $PSScriptRoot 'run-word-capture.py'),
    [System.IO.Path]::GetFullPath($InputDirectory), [System.IO.Path]::GetFullPath($OutputDirectory),
    '--timeout', [string]$TimeoutSeconds)
if ($SkipPdf) { $captureArguments += '--skip-pdf' }
if ($ObserveOnly) { $captureArguments += '--observe-only' }
& $PythonExecutable @captureArguments
if ($LASTEXITCODE -ne 0) { throw "Word reference capture failed with exit code $LASTEXITCODE" }
