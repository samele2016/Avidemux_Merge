param(
    [string]$MxeRoot = "/opt/mxe",
    [switch]$NoPackage,
    [switch]$Rebuild
)

$ErrorActionPreference = "Stop"

function Fail($message) {
    Write-Error $message
    exit 1
}

$sourceRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$script = Join-Path $sourceRoot "bootStrapCrossMingwQt6_2026.sh"

if (!(Test-Path $script)) {
    Fail "Cannot find $script"
}

$wsl = Get-Command wsl.exe -ErrorAction SilentlyContinue
if (!$wsl) {
    Fail "WSL is required to build the Windows package. Install a Linux distro with: wsl --install Ubuntu"
}

$wslList = & $wsl.Source -l -v 2>&1
if ($LASTEXITCODE -ne 0) {
    Fail "WSL is installed but no Linux distro is available. Install one with: wsl --install Ubuntu"
}

& $wsl.Source bash -lc "test -x '$MxeRoot/usr/bin/x86_64-w64-mingw32.shared-cmake'"
if ($LASTEXITCODE -ne 0) {
    Fail "MXE Qt6 toolchain was not found at $MxeRoot. Build it first using mxe/mxe-setup.sh from a Linux directory outside the source tree."
}

if ($sourceRoot -notmatch "^([A-Za-z]):\\(.*)$") {
    Fail "Cannot convert source path to a WSL path: $sourceRoot"
}
$drive = $Matches[1].ToLower()
$pathPart = $Matches[2] -replace "\\", "/"
$wslSource = "/mnt/$drive/$pathPart"

$args = @("--mxe-root=$MxeRoot")
if ($NoPackage) {
    $args += "--nopkg"
}
if ($Rebuild) {
    $args += "--rebuild"
}

$quotedArgs = ($args | ForEach-Object { "'" + ($_ -replace "'", "'\''") + "'" }) -join " "
$cmd = "cd '$wslSource' && bash ./bootStrapCrossMingwQt6_2026.sh $quotedArgs"

Write-Host "Building Avidemux Windows package via WSL/MXE..."
Write-Host $cmd
& $wsl.Source bash -lc $cmd
if ($LASTEXITCODE -ne 0) {
    Fail "Windows package build failed."
}

$packages = Get-ChildItem -Path $sourceRoot -Recurse -File -Include "avidemux*_win64Qt6*.zip" |
    Sort-Object LastWriteTime -Descending

if ($packages.Count) {
    Write-Host "Package created:"
    Write-Host $packages[0].FullName
} else {
    Write-Host "Build completed, but no win64 Qt6 zip package was found under $sourceRoot."
}
