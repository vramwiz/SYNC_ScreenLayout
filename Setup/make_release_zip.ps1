param([string]$PluginDir = (Join-Path $env:ProgramData 'aviutl2\Plugin\SYNC_ScreenLayout'))

$ErrorActionPreference = 'Stop'
$packageName = 'SYNC_ScreenLayout'
$projectDir = Split-Path -Parent $PSScriptRoot
$zipFile = Join-Path $PSScriptRoot "$packageName.zip"

$packageFiles = @(
  @{ Base = $PluginDir;  Name = 'SYNC_ScreenLayout_Filter.aux2' },
  @{ Base = $PluginDir;  Name = 'sk4d.dll' },
  @{ Base = $projectDir; Name = 'README.md' },
  @{ Base = $projectDir; Name = 'CODEX_AUTOMATION.md' },
  @{ Base = $projectDir; Name = 'LICENSES\README.md' },
  @{ Base = $projectDir; Name = 'LICENSES\Skia4Delphi.txt' },
  @{ Base = $projectDir; Name = 'LICENSES\Skia.txt' },
  @{ Base = $projectDir; Name = 'LICENSES\ColorPicker.txt' }
)

foreach ($item in $packageFiles) {
  $source = Join-Path $item.Base $item.Name
  if (-not (Test-Path -LiteralPath $source -PathType Leaf) -or
      (Get-Item -LiteralPath $source).Length -eq 0) {
    throw "Package input is missing or empty: $source"
  }
}

# The catalog expects one top-level plugin folder in an archive with a stable name.
$stagingRoot = Join-Path $PSScriptRoot ('.package-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stagingRoot | Out-Null
try {
  $workDir = Join-Path $stagingRoot $packageName
  $stagingZip = Join-Path $stagingRoot "$packageName.zip"
  New-Item -ItemType Directory -Path (Join-Path $workDir 'LICENSES') | Out-Null
  foreach ($item in $packageFiles) {
    Copy-Item -LiteralPath (Join-Path $item.Base $item.Name) -Destination (Join-Path $workDir $item.Name)
  }

  Compress-Archive -Path $workDir -DestinationPath $stagingZip
  if (Test-Path -LiteralPath $zipFile) {
    [IO.File]::Replace($stagingZip, $zipFile, (Join-Path $stagingRoot 'previous.zip'))
  }
  else {
    [IO.File]::Move($stagingZip, $zipFile)
  }
}
finally {
  # Only remove the unique staging directory created by this invocation.
  $stagingItem = Get-Item -LiteralPath $stagingRoot
  if ($stagingItem.FullName -eq [IO.Path]::GetFullPath($stagingRoot) -and
      -not ($stagingItem.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    Remove-Item -LiteralPath $stagingItem.FullName -Recurse -Force
  }
}

Write-Output "Created $zipFile"
