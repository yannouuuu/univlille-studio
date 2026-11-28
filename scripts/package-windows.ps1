param(
  [string]$BuildDir = "app\build-win",
  [string]$OutDir = "app\out",
  [string]$Version = "1.0.0",
  [string]$MsysBin = ""
)

$ErrorActionPreference = "Stop"
$RootDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$BuildAbs = if ([System.IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $RootDir $BuildDir }
$OutAbs   = if ([System.IO.Path]::IsPathRooted($OutDir))   { $OutDir }   else { Join-Path $RootDir $OutDir }

$Stage = Join-Path $OutAbs "stage-windows"
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $Stage "assets") | Out-Null

Copy-Item (Join-Path $BuildAbs "ulille-studio.exe") $Stage
Copy-Item (Join-Path $BuildAbs "ulille-gen.exe") $Stage
Get-ChildItem -Path $BuildAbs -Filter "*.dll" -File -ErrorAction SilentlyContinue | ForEach-Object {
  Copy-Item $_.FullName $Stage
}

$Candidates = @()
if ($MsysBin) { $Candidates += $MsysBin }
if ($env:RUNNER_TEMP) { $Candidates += (Join-Path $env:RUNNER_TEMP "msys64\clang64\bin") }
$Candidates += "C:\msys64\clang64\bin"
$ResolvedMsysBin = $Candidates | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if ($ResolvedMsysBin) {
  foreach ($dll in @("libwinpthread-1.dll", "libc++.dll", "libunwind.dll", "libwebp-7.dll", "libsharpyuv-0.dll", "WebView2Loader.dll")) {
    $p = Join-Path $ResolvedMsysBin $dll
    if (Test-Path $p) { Copy-Item $p $Stage }
  }
}

Copy-Item -Recurse (Join-Path $RootDir "tex") (Join-Path $Stage "assets\tex")
Copy-Item -Recurse (Join-Path $RootDir "img") (Join-Path $Stage "assets\img")
Copy-Item -Recurse (Join-Path $RootDir "fonts") (Join-Path $Stage "assets\fonts")
Copy-Item (Join-Path $RootDir "LICENSE") (Join-Path $Stage "assets\LICENSE")

Copy-Item (Join-Path $RootDir "LICENSE") $Stage
Copy-Item (Join-Path $RootDir "README") $Stage
Copy-Item (Join-Path $RootDir "LISEZMOI") $Stage
if (Test-Path (Join-Path $RootDir "THIRD_PARTY.md")) {
  Copy-Item (Join-Path $RootDir "THIRD_PARTY.md") $Stage
}

New-Item -ItemType Directory -Force -Path $OutAbs | Out-Null
$Archive = Join-Path $OutAbs "ULille-Studio-$Version-windows-x64.zip"
if (Test-Path $Archive) { Remove-Item -Force $Archive }
Compress-Archive -Path "$Stage\*" -DestinationPath $Archive -CompressionLevel Optimal
Write-Host "Archive Windows generee : $Archive"
Get-Item $Archive | Format-List Name, Length
