# By BigDutchy. Builds Lock-On Range and its download zip; with -Publish, creates the GitHub release.
#   .\release.ps1              build dist\LockOnRange-<version>.zip
#   .\release.ps1 -Publish     also create the release and upload the zip (needs $env:GITHUB_TOKEN)
# -Sdk points at VISE's sdk\include; without it, VISE v0.9.10 is fetched into .sdk\ once.
param([switch]$Publish, [string]$Sdk)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$repo = 'https://api.github.com/repos/big-dutchy/lockon-range'

$source = Get-Content source\lockon_range.cpp -Raw
if ($source -notmatch 'kVersion = "([\d.]+)"') { throw 'No kVersion in source\lockon_range.cpp' }
$version = $Matches[1]
if ($source -notmatch [regex]::Escape("`"loaded $version`"")) { throw "The 'loaded' log line does not say $version" }

if (-not $Sdk) {
    $Sdk = "$PSScriptRoot\.sdk\sdk\include"
    if (-not (Test-Path "$Sdk\vise.h")) {
        git -c advice.detachedHead=false clone --quiet --depth 1 --branch v0.9.10 https://github.com/letilav0/VISE "$PSScriptRoot\.sdk"
        if ($LASTEXITCODE) { throw 'Could not fetch the VISE SDK' }
    }
}
$Sdk = (Resolve-Path $Sdk).Path

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$studio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $studio) { throw 'Visual Studio C++ build tools not found' }

New-Item -ItemType Directory -Force build, dist | Out-Null
$batch = @"
@echo off
call "$studio\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /std:c++20 /O2 /EHsc /MT /W3 /D_CRT_SECURE_NO_WARNINGS /LD /I "$Sdk" ..\source\lockon_range.cpp /Fe:lockon-range.asi /link user32.lib kernel32.lib
"@
Set-Content build\build.cmd $batch -Encoding ascii
Push-Location build
try { & cmd /c .\build.cmd; if ($LASTEXITCODE) { throw 'Build failed' } } finally { Pop-Location }

$zip = "$PSScriptRoot\dist\LockOnRange-$version.zip"
if (Test-Path $zip) { Remove-Item $zip }
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$archive = [System.IO.Compression.ZipFile]::Open($zip, 'Create')
try {
    $files = @{
        'plugins/lockon-range.asi' = 'build\lockon-range.asi'
        'README.md' = 'README.md'
        'LICENSE' = 'LICENSE'
    }
    foreach ($name in $files.Keys) {
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, "$PSScriptRoot\$($files[$name])", $name) | Out-Null
    }
} finally { $archive.Dispose() }
Write-Host "Built $zip"

if (-not $Publish) { return }

if (-not $env:GITHUB_TOKEN) { throw 'Set $env:GITHUB_TOKEN first' }
if ((git branch --show-current) -ne 'main') { throw 'Publish from main' }
if (git status --porcelain) { throw 'Commit your changes first' }
if ((git remote get-url origin) -notmatch 'github\.com/big-dutchy/lockon-range') { throw 'origin is not the GitHub repository' }
git fetch --quiet origin
if ($LASTEXITCODE) { throw 'Could not fetch from GitHub' }
if ((git rev-parse HEAD) -ne (git rev-parse origin/main)) { throw 'Local main and origin/main differ: push or pull first' }

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$headers = @{ Authorization = "Bearer $env:GITHUB_TOKEN"; Accept = 'application/vnd.github+json' }
$body = @{
    tag_name = $version; target_commitish = 'main'; name = "Lock-On Range $version"
    body = [string](Get-Content RELEASE_NOTES.md -Raw -Encoding UTF8); draft = $true
} | ConvertTo-Json
$release = Invoke-RestMethod "$repo/releases" -Method Post -Headers $headers -ContentType 'application/json; charset=utf-8' -Body ([Text.Encoding]::UTF8.GetBytes($body))
# Stays a draft until the zip is really there.
$upload = ($release.upload_url -replace '\{.*$', '') + "?name=$(Split-Path $zip -Leaf)"
try {
    Invoke-RestMethod $upload -Method Post -Headers $headers -ContentType 'application/zip' -InFile $zip | Out-Null
} catch { throw "Upload failed. The draft release $version is still on GitHub: delete it and retry. $_" }
$done = Invoke-RestMethod "$repo/releases/$($release.id)" -Method Patch -Headers $headers -ContentType 'application/json' -Body '{"draft":false}'
Write-Host "Published $($done.html_url)"
