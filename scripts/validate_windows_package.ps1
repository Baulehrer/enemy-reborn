param(
  [Parameter(Mandatory = $true)]
  [string]$Stage
)

$ErrorActionPreference = "Stop"
$Stage = (Resolve-Path $Stage).Path
$Required = @(
  "launcher/EnemyTempestReborn.exe",
  "run-windows.bat",
  "bin/fs-uae/BUNDLE_INFO.txt",
  "bin/fs-uae/FS-UAE/Windows/x86-64/fs-uae.exe",
  "PACKAGE_CONTENTS.sha256",
  "release-manifest.json",
  "SBOM.spdx.json",
  "docs/SOURCE_OFFER.md",
  "docs/RELEASE_ACCEPTANCE_MATRIX.md"
)

foreach ($Relative in $Required) {
  if (-not (Test-Path -LiteralPath (Join-Path $Stage $Relative))) {
    throw "Missing package entry: $Relative"
  }
}

$Manifest = Join-Path $Stage "PACKAGE_CONTENTS.sha256"
foreach ($Line in Get-Content -LiteralPath $Manifest) {
  if ($Line -notmatch '^([0-9a-fA-F]{64})  (.+)$') {
    throw "Invalid package manifest line: $Line"
  }
  $Payload = Join-Path $Stage $Matches[2]
  if (-not (Test-Path -LiteralPath $Payload)) {
    throw "Manifest payload missing: $($Matches[2])"
  }
  $Actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $Payload).Hash
  if ($Actual -ne $Matches[1]) {
    throw "Manifest hash mismatch: $($Matches[2])"
  }
}

$FsUae = Join-Path $Stage "bin/fs-uae/FS-UAE/Windows/x86-64/fs-uae.exe"
& $FsUae --version | Out-Null
if ($LASTEXITCODE -ne 0) {
  throw "Bundled FS-UAE version smoke test failed with exit $LASTEXITCODE"
}

Write-Output "Windows package validation passed: $Stage"
