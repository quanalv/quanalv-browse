param(
    [string]$QtDir = "C:\Qt\6.12.1\msvc2022_64",
    [string]$BuildDir = "build",
    [string]$OutDir = "dist"
)

$ErrorActionPreference = "Stop"
$repoRoot = (Resolve-Path "$PSScriptRoot\..\..").Path
$exePath = Join-Path $repoRoot "$BuildDir\quanalv-browse.exe"
$stageDir = Join-Path $repoRoot $OutDir

if (-not (Test-Path $exePath)) {
    throw "Missing binary at $exePath. Build Release first."
}

if (Test-Path $stageDir) {
    Remove-Item $stageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $stageDir -Force | Out-Null

Copy-Item $exePath $stageDir -Force
& "$QtDir\bin\windeployqt.exe" --release --no-translations "$stageDir\quanalv-browse.exe"

$redistDir = Join-Path $stageDir "redist"
New-Item -ItemType Directory -Path $redistDir -Force | Out-Null
$vcRedist = Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022" -Recurse -Filter "vc_redist.x64.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
if ($vcRedist) {
    Copy-Item $vcRedist.FullName (Join-Path $redistDir "vc_redist.x64.exe") -Force
    Write-Host "Bundled vc_redist.x64.exe"
} else {
    Write-Warning "vc_redist.x64.exe not found locally; install without it or place it in dist\redist\."
}

$iscc = @(
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if ($iscc) {
    & $iscc (Join-Path $PSScriptRoot "installer.iss")
    $setupExe = Join-Path $repoRoot "dist-installer\QuanalvBrowse-Setup.exe"
    if (Test-Path $setupExe) {
        $hash = (Get-FileHash -Path $setupExe -Algorithm SHA256).Hash.ToLowerInvariant()
        $sumFile = "$setupExe.sha256"
        "$hash  QuanalvBrowse-Setup.exe" | Set-Content -Path $sumFile -Encoding Ascii
        Write-Host "SHA-256 written to $sumFile ($hash)"
    }
} else {
    Write-Host "Staged clean app files at $stageDir (install Inno Setup 6 to compile QuanalvBrowse-Setup.exe)."
}