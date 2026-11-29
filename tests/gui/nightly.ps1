[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PythonPath,
    [Parameter(Mandatory)][string]$Fixtures,
    [string]$Baseline,
    [string[]]$Case = @(),
    [switch]$ReuseRuntime
)

$ErrorActionPreference = 'Stop'
$qaRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$qaPython = (Resolve-Path -LiteralPath $PythonPath).Path
$qaManifest = [IO.Path]::GetFullPath($Fixtures, (Get-Location).ProviderPath)
$qaTimestamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$qaOutput = Join-Path $qaRoot ".tmp/dev/evidence/windows-gui-nightly-$qaTimestamp"
$qaArguments = @('-B', (Join-Path $PSScriptRoot 'qa.py'), 'run', $qaOutput, '--fixtures', $qaManifest)
if (-not $ReuseRuntime) { $qaArguments += '--build' }
if ($Baseline) { $qaArguments += @('--baseline', (Resolve-Path -LiteralPath $Baseline).Path) }
foreach ($qaId in $Case) { $qaArguments += @('--case', $qaId) }
& $qaPython @qaArguments
exit $LASTEXITCODE
