param(
    [ValidateSet('Stage', 'PrepareFcsUpload', 'RestoreDevBackup')]
    [string]$Mode = 'Stage',
    [string]$GameModDir = 'E:\steam\steamapps\common\Kenshi\mods\FloatingBaseMovementLab'
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$BuildDll = Join-Path $Root 'build\MovementLab\release\FloatingBaseMovementLab.dll'
$SourceModDir = Join-Path $Root 'mod\FloatingBaseMovementLab'
$StageDir = Join-Path $Root 'release\FloatingBaseMovementLab'
$SteamMetaDir = Join-Path $Root 'release\steam'
$PreviewPath = Join-Path $SteamMetaDir 'preview_1024.jpg'
$LastBackupMarker = Join-Path $SteamMetaDir '.last_dev_backup.txt'

function Assert-GameAndFcsClosed {
    $running = @()
    foreach ($name in @('kenshi_x64', 'forgotten construction set', 'Forgotten Construction Set')) {
        $p = Get-Process -Name $name -ErrorAction SilentlyContinue
        if ($p) { $running += $name }
    }
    if ($running.Count -gt 0) {
        throw "Game or FCS is still running ($($running -join ', ')). Please close it first."
    }
}

function Invoke-Stage {
    Write-Host '=== Step 1: Verify .mod binary records ==='
    Push-Location $Root
    try {
        python (Join-Path $Root 'build\build_vehicle_records.py') --check
        if ($LASTEXITCODE -ne 0) { throw "build_vehicle_records.py --check failed with $LASTEXITCODE" }
    } finally {
        Pop-Location
    }

    if (-not (Test-Path $BuildDll)) {
        throw "Built DLL not found: $BuildDll. Run build.ps1 -Target MovementLab first."
    }

    $SourceDll = Join-Path $SourceModDir 'FloatingBaseMovementLab.dll'
    $buildHash = (Get-FileHash $BuildDll -Algorithm SHA256).Hash
    if (-not (Test-Path $SourceDll) -or ((Get-FileHash $SourceDll -Algorithm SHA256).Hash -ne $buildHash)) {
        Copy-Item $BuildDll $SourceDll -Force
        Write-Host "Synced built DLL into mod\FloatingBaseMovementLab (SHA256=$buildHash)"
    }

    Write-Host '=== Step 2: Populate clean whitelist stage directory ==='
    if (Test-Path $StageDir) {
        Remove-Item $StageDir -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $StageDir | Out-Null
    New-Item -ItemType Directory -Force -Path (Join-Path $StageDir 'licenses') | Out-Null
    New-Item -ItemType Directory -Force -Path (Join-Path $StageDir 'buildings\SkyFortress') | Out-Null

    $rootWhitelist = @(
        'FloatingBaseMovementLab.dll',
        'FloatingBaseMovementLab.mod',
        'RE_Kenshi.json',
        'settings.ini',
        'README.txt',
        '操作说明.txt',
        'LICENSE',
        'THIRD_PARTY.md'
    )
    foreach ($f in $rootWhitelist) {
        $src = Join-Path $SourceModDir $f
        if (-not (Test-Path $src)) { throw "Missing required package file: $src" }
        Copy-Item $src (Join-Path $StageDir $f) -Force
    }
    $mitSrc = Join-Path $SourceModDir 'licenses\kenshi-modkit-MIT.txt'
    if (-not (Test-Path $mitSrc)) { throw "Missing required license file: $mitSrc" }
    Copy-Item $mitSrc (Join-Path $StageDir 'licenses\kenshi-modkit-MIT.txt') -Force

    $skySrcDir = Join-Path $SourceModDir 'buildings\SkyFortress'
    $skyDstDir = Join-Path $StageDir 'buildings\SkyFortress'
    $allowedSkyExt = @('.mesh', '.dds', '.xml', '.material')
    $forbiddenSkyNames = @('SkyFortress_COL.xml')
    Get-ChildItem $skySrcDir -File | ForEach-Object {
        if ($forbiddenSkyNames -contains $_.Name) {
            throw "Unreferenced legacy file still in source directory: $($_.FullName)"
        }
        if ($allowedSkyExt -notcontains $_.Extension.ToLowerInvariant()) {
            throw "Unexpected file extension in SkyFortress assets: $($_.FullName)"
        }
        Copy-Item $_.FullName (Join-Path $skyDstDir $_.Name) -Force
    }

    Write-Host '=== Step 3: Automated pre-flight validation ==='
    # 3.1 Verify PE64 headers & export on staged DLL
    $stagedDll = Join-Path $StageDir 'FloatingBaseMovementLab.dll'
    if ((Get-FileHash $stagedDll -Algorithm SHA256).Hash -ne $buildHash) {
        throw 'Staged DLL SHA256 mismatch against build output'
    }
    $dumpbin = Get-ChildItem 'C:\Program Files (x86)', 'C:\Program Files', 'D:\' -Filter 'dumpbin.exe' -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    if (-not $dumpbin) { throw 'dumpbin.exe not found for PE verification' }
    $dbOut = & $dumpbin /HEADERS /EXPORTS $stagedDll
    if (-not ($dbOut | Select-String -Pattern '8664 machine \(x64\)')) {
        throw 'Staged DLL is not PE64 (8664)'
    }
    if (-not ($dbOut | Select-String -Pattern '\?startPlugin@@YAXXZ')) {
        throw 'Staged DLL missing ?startPlugin@@YAXXZ export'
    }

    # 3.2 Verify RE_Kenshi.json
    $rkJson = Get-Content (Join-Path $StageDir 'RE_Kenshi.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if (-not $rkJson.Plugins -or ($rkJson.Plugins -notcontains 'FloatingBaseMovementLab.dll')) {
        throw 'RE_Kenshi.json invalid or missing FloatingBaseMovementLab.dll'
    }

    # 3.3 Verify settings.ini Diagnostics=0
    $iniText = Get-Content (Join-Path $StageDir 'settings.ini') -Raw -Encoding UTF8
    if ($iniText -notmatch '(?m)^Diagnostics=0\r?$') {
        throw 'settings.ini must ship with Diagnostics=0 for public release'
    }

    # 3.4 Forbidden file / leak guard
    $allStaged = Get-ChildItem $StageDir -Recurse
    $badPatterns = @(
        'movement-check', 'deck-recovery', '\.log$', '\.bak$', '\.pdb$',
        '\.lib$', '\.exp$', 'FlatDeck', 'SkyFortress_COL\.xml$',
        'FreeBuildTest', '\.bin$', '\.zip$', '\.dmp$'
    )
    foreach ($item in $allStaged) {
        foreach ($pat in $badPatterns) {
            if ($item.Name -match $pat -or $item.FullName -match 'FlatDeck|deck-recovery') {
                throw "Forbidden file/folder detected in stage: $($item.FullName)"
            }
        }
    }

    # 3.5 Verify preview_1024.jpg
    if (-not (Test-Path $PreviewPath)) { throw "Missing Steam preview image: $PreviewPath" }
    $prevBytes = (Get-Item $PreviewPath).Length
    if ($prevBytes -le 0 -or $prevBytes -ge 1048576) {
        throw "Steam preview image must be >0 and <1MB (got $prevBytes bytes)"
    }
    Add-Type -AssemblyName System.Drawing
    $prevImg = [System.Drawing.Image]::FromFile($PreviewPath)
    try {
        $isJpeg = ($prevImg.RawFormat.Guid.ToString() -eq 'b96b3cae-0728-11d3-9d7b-0000f81ef32e')
        if (-not $isJpeg -or $prevImg.Width -ne $prevImg.Height) {
            throw "Preview image must be square JPEG (got $($prevImg.Width)x$($prevImg.Height), format=$($prevImg.RawFormat.Guid))"
        }
        $prevDims = "$($prevImg.Width)x$($prevImg.Height)"
    } finally {
        $prevImg.Dispose()
    }

    # 3.6 Resolve version from source and package distributable .zip archive
    $cppPath = Join-Path $Root 'src\FloatingBaseMovementLab.cpp'
    $cppContent = Get-Content $cppPath -Raw -Encoding UTF8
    $verMatch = [regex]::Match($cppContent, 'FloatingBaseMovementLab (0\.0\.\d+\.\d+) loaded')
    if (-not $verMatch.Success) {
        throw "Could not extract mod version from $cppPath"
    }
    $modVersion = $verMatch.Groups[1].Value

    $stagedFiles = Get-ChildItem $StageDir -Recurse -File | Sort-Object FullName
    $totalBytes = ($stagedFiles | Measure-Object Length -Sum).Sum

    Get-ChildItem (Join-Path $Root 'release') -Filter 'FloatingBaseMovementLab-*.zip' -File -ErrorAction SilentlyContinue | Remove-Item -Force
    $zipName = "FloatingBaseMovementLab-$modVersion.zip"
    $zipPath = Join-Path $Root ("release\" + $zipName)
    python -c "
import os, sys, zipfile
stage_dir, zip_path, expected = sys.argv[1], sys.argv[2], int(sys.argv[3])
parent = os.path.dirname(stage_dir)
count = 0
with zipfile.ZipFile(zip_path, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
    for root, dirs, files in os.walk(stage_dir):
        dirs.sort()
        for fn in sorted(files):
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, parent).replace(os.sep, '/')
            zf.write(full, rel)
            count += 1
assert count == expected, f'zip count {count} != {expected}'
with zipfile.ZipFile(zip_path, 'r') as zf:
    bad = zf.testzip()
    assert bad is None, f'corrupt zip member: {bad}'
    assert len(zf.namelist()) == expected, f'zip namelist mismatch'
" $StageDir $zipPath $stagedFiles.Count
    if ($LASTEXITCODE -ne 0) { throw "Zip packaging failed with $LASTEXITCODE" }
    $zipBytes = (Get-Item $zipPath).Length
    $zipSha256 = (Get-FileHash $zipPath -Algorithm SHA256).Hash

    # 3.7 Write RELEASE_MANIFEST.json
    $manifestEntries = @()
    foreach ($sf in $stagedFiles) {
        $rel = $sf.FullName.Substring($StageDir.Length + 1).Replace('\', '/')
        $manifestEntries += [ordered]@{
            path = $rel
            bytes = $sf.Length
            sha256 = (Get-FileHash $sf.FullName -Algorithm SHA256).Hash
        }
    }
    $manifest = [ordered]@{
        modName = 'FloatingBaseMovementLab'
        version = $modVersion
        generatedAt = (Get-Date -Format 'o')
        fileCount = $stagedFiles.Count
        totalBytes = $totalBytes
        totalMB = [math]::Round($totalBytes / 1MB, 2)
        zipArchive = [ordered]@{
            file = $zipName
            bytes = $zipBytes
            sha256 = $zipSha256
        }
        previewImage = [ordered]@{
            file = 'preview_1024.jpg'
            dimensions = $prevDims
            bytes = $prevBytes
            sha256 = (Get-FileHash $PreviewPath -Algorithm SHA256).Hash
        }
        files = $manifestEntries
    }
    $manifestPath = Join-Path $SteamMetaDir 'RELEASE_MANIFEST.json'
    ($manifest | ConvertTo-Json -Depth 4) | Set-Content $manifestPath -Encoding UTF8

    Write-Host "STAGE_OK version=$modVersion files=$($stagedFiles.Count) totalMB=$([math]::Round($totalBytes / 1MB, 2)) dllSHA256=$buildHash preview=$prevDims ($prevBytes bytes)"
    Write-Host "ZIP_OK file=$zipName bytes=$zipBytes sha256=$zipSha256"
}

function Invoke-PrepareFcsUpload {
    Assert-GameAndFcsClosed
    if (-not (Test-Path (Join-Path $StageDir 'FloatingBaseMovementLab.dll'))) {
        throw 'Staged directory missing; run -Mode Stage first.'
    }
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $bakDir = Join-Path $Root "build\backups\PreSteamUpload-$stamp"
    if (Test-Path $GameModDir) {
        New-Item -ItemType Directory -Force -Path $bakDir | Out-Null
        Copy-Item (Join-Path $GameModDir '*') $bakDir -Recurse -Force
        Set-Content $LastBackupMarker $bakDir -Encoding UTF8
        Write-Host "Backed up live game mod dir (including logs & deck-recovery) to: $bakDir"
        Remove-Item $GameModDir -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $GameModDir | Out-Null
    Copy-Item (Join-Path $StageDir '*') $GameModDir -Recurse -Force
    foreach ($metaName in @('_FloatingBaseMovementLab.info', '_FloatingBaseMovementLab.img')) {
        $metaSrc = Join-Path $SteamMetaDir $metaName
        if (Test-Path $metaSrc) {
            Copy-Item $metaSrc (Join-Path $GameModDir $metaName) -Force
            Write-Host "Restored existing Workshop metadata: $metaName"
        }
    }
    Write-Host "READY_FOR_FCS_UPLOAD target=$GameModDir (clean whitelist files only)"
}

function Invoke-RestoreDevBackup {
    Assert-GameAndFcsClosed
    foreach ($metaName in @('_FloatingBaseMovementLab.info', '_FloatingBaseMovementLab.img')) {
        $metaGame = Join-Path $GameModDir $metaName
        if (Test-Path $metaGame) {
            Copy-Item $metaGame (Join-Path $SteamMetaDir $metaName) -Force
            Write-Host "Saved generated Workshop metadata to release\steam\$metaName"
        }
    }
    if (-not (Test-Path $LastBackupMarker)) {
        throw "No backup marker found at $LastBackupMarker"
    }
    $bakDir = (Get-Content $LastBackupMarker -Raw -Encoding UTF8).Trim()
    if (-not (Test-Path $bakDir)) {
        throw "Recorded backup directory not found: $bakDir"
    }
    foreach ($item in @('deck-recovery', 'movement-check.txt', 'movement-check.prev.txt', 'settings.ini')) {
        $src = Join-Path $bakDir $item
        if (Test-Path $src) {
            Copy-Item $src (Join-Path $GameModDir $item) -Recurse -Force
            Write-Host "Restored $item from $bakDir"
        }
    }
    Write-Host "RESTORE_DEV_OK target=$GameModDir"
}

switch ($Mode) {
    'Stage' { Invoke-Stage }
    'PrepareFcsUpload' { Invoke-PrepareFcsUpload }
    'RestoreDevBackup' { Invoke-RestoreDevBackup }
}
