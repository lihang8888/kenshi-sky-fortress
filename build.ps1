param(
    [ValidateSet('Probe', 'MovementLab', 'FreeBuildTest')]
    [string]$Target = 'Probe',
    [switch]$RunTests
)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$vcHeaders = Join-Path $projectRoot 'toolchain\vs100\Program Files\Microsoft Visual Studio 10.0\VC\include'
$vcRoot64 = Join-Path $projectRoot 'toolchain\vs100\Program Files(64)\Microsoft Visual Studio 10.0\VC'
$compilerDir = Join-Path $vcRoot64 'bin\amd64'
$compiler = Join-Path $compilerDir 'cl.exe'
$sdkRoot = Join-Path $projectRoot 'toolchain\winsdk71\Program Files\Microsoft SDKs\Windows\v7.1'
$kenshiLibRoot = Join-Path $projectRoot 'deps\KenshiLib'
$pluginName = if ($Target -eq 'FreeBuildTest') { 'FreeBuildTest' } else { 'FloatingBase' + $Target }
$outputDir = Join-Path $projectRoot ('build\' + $Target + '\release')
$modDir = if ($Target -eq 'FreeBuildTest') { Join-Path $projectRoot 'mod\FreeBuildTestMod' } else { Join-Path $projectRoot ('mod\' + $pluginName) }

foreach ($requiredPath in @($compiler, (Join-Path $vcHeaders 'string'),
    (Join-Path $sdkRoot 'Include\Windows.h'),
    (Join-Path $kenshiLibRoot 'Libraries\KenshiLib.lib'))) {
    if (-not (Test-Path -LiteralPath $requiredPath)) {
        throw "Missing build dependency: $requiredPath"
    }
}
if ((Get-Item -LiteralPath (Join-Path $kenshiLibRoot 'Libraries\KenshiLib.lib')).Length -lt 1024) {
    throw 'KenshiLib.lib appears to be a Git LFS pointer. Download the real library first.'
}
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
# The generated KenshiLib NavMesh declaration omits required dependent-type
# keywords. Build a syntax-only overlay; preserve the vendored dependency/layout.
$compatRoot = Join-Path $projectRoot 'build\include'
$compatKenshi = Join-Path $compatRoot 'kenshi'
New-Item -ItemType Directory -Path $compatKenshi -Force | Out-Null
$navHeader = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\NavMesh.h'))
$navHeader = $navHeader -replace '(?<!typename )MessageQueue<T>::Node\*', 'typename MessageQueue<T>::Node*'
[IO.File]::WriteAllText((Join-Path $compatKenshi 'NavMesh.h'), $navHeader, [Text.Encoding]::ASCII)
# Generated forward declarations use class for two native structs, changing
# decorated import names. Match the installed DLL without changing any layout.
$generatorHeader = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\NavMeshGenerator.h'))
$generatorHeader = $generatorHeader -replace 'class hkGeometry;', 'struct hkGeometry;'
$generatorHeader = $generatorHeader -replace 'class hkaiNavMeshGenerationSettings;', 'struct hkaiNavMeshGenerationSettings;'
[IO.File]::WriteAllText((Join-Path $compatKenshi 'NavMeshGenerator.h'), $generatorHeader, [Text.Encoding]::ASCII)
# KenshiLib describes the two NxMat33 storage views at the same offset.
# Restore their union before compiling PreviewBuilding::Footprint.
$physics = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\PhysicsActual.h'))
$physics = $physics.Replace('#include "ThreadClass.h"', '#include <kenshi/ThreadClass.h>')
$physics = $physics -replace 'S s; // 0x0 Member\r?\n    float m\[0x3\]\[0x3\]; // 0x0 Member', 'union { S s; float m[3][3]; }; // native overlapping36-byte views'
[IO.File]::WriteAllText((Join-Path $compatKenshi 'PhysicsActual.h'), $physics, [Text.Encoding]::ASCII)
# Platoon.h repeats the exact BuildingDesignation enum from Building.h.
# Consumers include Building.h first; remove only the duplicate definition.
$platoonHeader = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\Platoon.h'))
$platoonHeader = [Text.RegularExpressions.Regex]::Replace($platoonHeader, 'enum BuildingDesignation\s*\{[^}]*\};', '// BuildingDesignation is declared by Building.h.')
$platoonHeader = $platoonHeader -replace '#include "([^"]+)"', '#include <kenshi/$1>'
[IO.File]::WriteAllText((Join-Path $compatKenshi 'Platoon.h'), $platoonHeader, [Text.Encoding]::ASCII)
# Tasker and AITaskSystem repeat taskPriority. Include AITaskSystem first and
# remove only the duplicate enum in this syntax overlay, preserving layouts.
$taskerHeader = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\Tasker.h'))
$taskerHeader = [Text.RegularExpressions.Regex]::Replace($taskerHeader, 'enum taskPriority\s*\{[^}]*\};', '// taskPriority is declared by AI/AITaskSystem.h.')
$taskerHeader = $taskerHeader -replace '#include "([^"]+)"', '#include <kenshi/$1>'
[IO.File]::WriteAllText((Join-Path $compatKenshi 'Tasker.h'), $taskerHeader, [Text.Encoding]::ASCII)
# AI.h forward-declares CharacterMessage as a class although Character.h
# defines it as an enum. Preserve every field and method in a syntax overlay.
$compatAI = Join-Path $compatKenshi 'AI'
New-Item -ItemType Directory -Path $compatAI -Force | Out-Null
$aiHeader = [IO.File]::ReadAllText((Join-Path $kenshiLibRoot 'Include\kenshi\AI\AI.h'))
$aiHeader = $aiHeader -replace 'class CharacterMessage;', '// CharacterMessage enum is declared by Character.h.'
$aiHeader = $aiHeader -replace '#include "([^"]+)"', '#include <kenshi/AI/$1>'
[IO.File]::WriteAllText((Join-Path $compatAI 'AI.h'), $aiHeader, [Text.Encoding]::ASCII)

$savedPath = $env:PATH
$savedInclude = $env:INCLUDE
$savedLib = $env:LIB
try {
    $env:PATH = $compilerDir + ';' + $savedPath
    $env:INCLUDE = $compatRoot + ';' + $vcHeaders + ';' + (Join-Path $sdkRoot 'Include') + ';' + (Join-Path $kenshiLibRoot 'Include') + ';' + (Join-Path $kenshiLibRoot 'Include\ogre') + ';' + (Join-Path $projectRoot 'deps\boost_1_60_0')
    $env:LIB = (Join-Path $vcRoot64 'lib\amd64') + ';' + (Join-Path $sdkRoot 'Lib\x64') + ';' + (Join-Path $kenshiLibRoot 'Libraries') + ';' + (Join-Path $projectRoot 'deps\boost_1_60_0\stage\lib')
    $dll = Join-Path $outputDir ($pluginName + '.dll')
    $linkLibraries = @('KenshiLib.lib', 'kernel32.lib')
    if ($Target -eq 'MovementLab') { $linkLibraries += @('OgreMain_x64.lib', 'MyGUIEngine_x64.lib', 'user32.lib') }
    # Keep the PhysX API in a separate translation unit from KenshiLib.
    if ($Target -eq 'MovementLab') {
        $probeObject = Join-Path $outputDir 'DeckSceneProbe.obj'
        & $compiler /nologo /c /MD /EHsc /O2 /W3 /DNDEBUG /DNX_USE_SDK_STATICLIBS `
            ('/I' + (Join-Path $projectRoot 'build\research\physx284-headers')) `
            ('/Fo' + $probeObject) (Join-Path $projectRoot 'src\DeckSceneProbe.cpp')
        if ($LASTEXITCODE -ne 0) { throw "Deck scene compilation failed: $LASTEXITCODE" }
        $linkLibraries += $probeObject
    }
    # KenshiLib's imported member-function stubs require whole-program optimization.
    & $compiler /nologo /LD /MD /EHsc /O2 /GL /W3 /wd4819 /DNDEBUG /DWIN32 /D_WINDOWS /DUNICODE /D_UNICODE `
        ('/Fo' + (Join-Path $outputDir ($pluginName + '.obj'))) `
        ('/Fd' + (Join-Path $outputDir 'compiler.pdb')) `
        (Join-Path $projectRoot ('src\' + $pluginName + '.cpp')) `
        /link /NOLOGO /MACHINE:X64 /INCREMENTAL:NO /LTCG `
        ('/OUT:' + $dll) `
        ('/IMPLIB:' + (Join-Path $outputDir ($pluginName + '.lib'))) `
        ('/MAP:' + (Join-Path $outputDir ($pluginName + '.map'))) `
        @linkLibraries
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $LASTEXITCODE" }
    Copy-Item -LiteralPath $dll -Destination (Join-Path $modDir ($pluginName + '.dll')) -Force
    Write-Output "Built: $dll"
    Write-Output "Mod package: $modDir"
    if ($RunTests) {
        $testsDir = Join-Path $projectRoot 'build\tests'
        New-Item -ItemType Directory -Path $testsDir -Force | Out-Null
        foreach ($testName in @('DeckPlacementSnapTests', 'DeckZoneSaveTests', 'DeckCrewRecoveryTests', 'DeckImportTests', 'VehicleStationTests', 'MovementControlsTests', 'StationarySyncTests', 'PassengerTransferTests', 'AutoSyncTests', 'TransientSeedsTests', 'DeckGeometryDiagnosticsTests', 'DeckSaveTests', 'PassengerFollowTests', 'DeckMoveIntentTests', 'TrialFlightTests', 'DeckCoverageTests', 'IndependentDeckTests', 'NavigationScratchTests', 'IndependentGenerationTests', 'DeckProbeTests', 'DeckCharacterPolicyTests', 'NativeReferenceTests', 'NativeAlignedStorageTests', 'DeckTranslationTests', 'NativeColliderStateTests', 'NavigationRebuildTests', 'DeckGroupTests', 'DeckDriveTests', 'VehicleDiscoveryTests', 'VehicleVisualUpdatesTests', 'VehicleSelectionTests', 'VehicleAnchorsTests', 'VehicleInteractionTests', 'VehicleViewportTests', 'DeckCruiseTests', 'VehicleGroundTests', 'DeckRigidTests', 'DeckYawTests', 'VehicleStreamingTests', 'VehicleCollisionTests', 'VehicleHullRefinementTests', 'VehicleAltitudeTests', 'VehicleAvoidanceTests', 'VehicleLevelTests', 'DeckGroundCoherenceTests', 'LandingGeometryTests', 'NativeTerrainAbiTests', 'NavigationFrameTests', 'VehicleDeckTerrainTests', 'SafeMooringTests', 'FlightSceneCoordinatesTests', 'FlightAltitudePolicyTests', 'FlightReferenceControlsTests', 'ColliderLifetimeTests', 'PointerIndexTests', 'DeckOccupantTests', 'DeckChildMotionTests', 'DeckInteractionFrameTests', 'DeckLocalMotionTests', 'DeckCrewFrameTests', 'DeckSpaceTests', 'DeckIntegratedTests', 'DeckOrientationTests', 'DeckQueryWorldTests', 'DeckWorkPolicyTests', 'DeckWorkRouteTests', 'DeckMountRuntimeTests', 'DeckReadBatchTests', 'ContentGeometryTests', 'TurbineDynamicsTests', 'SkyBatteryTests', 'VehicleHudPolicyTests', 'DeckDiagnosticsPolicyTests', 'VehicleTerrainFollowTests', 'VehicleHotkeysTests', 'VehicleStairTowerTests', 'VehicleFreeCameraTests', 'DeckFlightDeferralTests', 'VehicleBatteryTests', 'DeckCombatTests', 'DeckAirShadowTests', 'FreeBuildPolicyTests')) {
            $testsExe = Join-Path $testsDir ($testName + '.exe')
            & $compiler /nologo /MD /EHsc /O2 /GL /W4 /DNDEBUG `
                ('/I' + (Join-Path $projectRoot 'src')) `
                ('/Fo' + (Join-Path $testsDir ($testName + '.obj'))) `
                ('/Fe' + $testsExe) `
                (Join-Path $projectRoot ('tests\' + $testName + '.cpp')) `
                /link /NOLOGO /MACHINE:X64 /LTCG
            if ($LASTEXITCODE -ne 0) { throw "$testName build failed." }
            & $testsExe
            if ($LASTEXITCODE -ne 0) { throw "$testName failed." }
        }
    }
} finally {
    $env:PATH = $savedPath
    $env:INCLUDE = $savedInclude
    $env:LIB = $savedLib
}
