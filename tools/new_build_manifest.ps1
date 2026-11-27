param(
    [string]$RepositoryRoot = "",

    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release",

    [ValidateSet("d3d9_forwarding", "d3d9_readback", "d3d9_openvr_flat", "d3d9_camera_probe", "d3d9_hmd_camera", "d3d9_native_stereo", "d3d9_pool_probe")]
    [string]$DiagnosticMode = "d3d9_forwarding",

    [string]$ProxyPath = "",
    [string]$OpenVrDllPath = "",
    [string]$OutputPath = "",
    [switch]$PublicRelease,
    [switch]$AllowDirty
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "openvr_input_manifest.ps1")

function Get-UpperSha256([string]$Path) {
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant()
}

function Get-TextSha256([string]$Text) {
    $Algorithm = [System.Security.Cryptography.SHA256]::Create()
    try {
        $Bytes = [System.Text.Encoding]::UTF8.GetBytes($Text)
        return ([BitConverter]::ToString($Algorithm.ComputeHash($Bytes))).Replace("-", "")
    } finally {
        $Algorithm.Dispose()
    }
}

function Invoke-Git([string[]]$Arguments) {
    $Output = & git -C $RepositoryRoot @Arguments 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "git $($Arguments -join ' ') failed: $($Output -join [Environment]::NewLine)"
    }
    return @($Output)
}

if ([string]::IsNullOrWhiteSpace($RepositoryRoot)) {
    $RepositoryRoot = Join-Path $PSScriptRoot ".."
}
$RepositoryRoot = [System.IO.Path]::GetFullPath($RepositoryRoot)

$DefaultProxyNames = @{
    d3d9_forwarding = "d3d9.dll"
    d3d9_readback = "d3d9_readback.dll"
    d3d9_openvr_flat = "d3d9_openvr_flat.dll"
    d3d9_camera_probe = "d3d9_camera_probe.dll"
    d3d9_hmd_camera = "d3d9_hmd_camera.dll"
    d3d9_native_stereo = "d3d9_native_stereo.dll"
    d3d9_pool_probe = "d3d9_pool_probe.dll"
}
if ([string]::IsNullOrWhiteSpace($ProxyPath)) {
    $ProxyPath = Join-Path $RepositoryRoot "build\win32-debug\$Configuration\$($DefaultProxyNames[$DiagnosticMode])"
}
$ProxyPath = [System.IO.Path]::GetFullPath($ProxyPath)
if (-not (Test-Path -LiteralPath $ProxyPath -PathType Leaf)) {
    throw "Proxy artifact was not found at '$ProxyPath'. Build $Configuration first."
}

if ($DiagnosticMode -in @("d3d9_openvr_flat", "d3d9_hmd_camera", "d3d9_native_stereo")) {
    if ([string]::IsNullOrWhiteSpace($OpenVrDllPath)) {
        $OpenVrDllPath = Join-Path ([System.IO.Path]::GetDirectoryName($ProxyPath)) "openvr_api.dll"
    }
    $OpenVrDllPath = [System.IO.Path]::GetFullPath($OpenVrDllPath)
    if (-not (Test-Path -LiteralPath $OpenVrDllPath -PathType Leaf)) {
        throw "OpenVR runtime artifact was not found at '$OpenVrDllPath'. Build $Configuration first."
    }
}

$OpenVrInputManifest = $null
if ($DiagnosticMode -eq "d3d9_native_stereo") {
    $OpenVrInputDirectory = Join-Path ([IO.Path]::GetDirectoryName($ProxyPath)) 'cojvr_openvr_input'
    $OpenVrInputManifest = Get-CojvrOpenVrInputManifest $OpenVrInputDirectory
}

if ([string]::IsNullOrWhiteSpace($OutputPath)) {
    $OutputPath = Join-Path `
        ([System.IO.Path]::GetDirectoryName($ProxyPath)) `
        "$([System.IO.Path]::GetFileNameWithoutExtension($ProxyPath)).build-manifest.json"
}
$OutputPath = [System.IO.Path]::GetFullPath($OutputPath)

$HeadCommitOutput = @(Invoke-Git @("rev-parse", "HEAD"))
$HeadTreeOutput = @(Invoke-Git @("rev-parse", "HEAD^{tree}"))
$BranchOutput = @(Invoke-Git @("branch", "--show-current"))
$HeadCommit = ([string]$HeadCommitOutput[0]).Trim()
$HeadTree = ([string]$HeadTreeOutput[0]).Trim()
$Branch = if ($BranchOutput.Count -gt 0) { ([string]$BranchOutput[0]).Trim() } else { "" }
$StatusLines = @(@(Invoke-Git @("status", "--porcelain=v1", "--untracked-files=all")) |
    Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
$Dirty = $StatusLines.Count -ne 0
if ($Dirty -and -not $AllowDirty) {
    throw "The source tree is dirty. Commit/stash changes or pass -AllowDirty to create a non-commit-reproducible manifest."
}

$DiffText = (& git -c core.autocrlf=false -c core.safecrlf=false `
    -C $RepositoryRoot diff --binary HEAD 2>&1 | Out-String)
if ($LASTEXITCODE -ne 0) {
    throw "git diff --binary HEAD failed."
}
$Untracked = @($StatusLines | Where-Object { $_.StartsWith("?? ") } | ForEach-Object {
    $RelativePath = $_.Substring(3)
    $AbsolutePath = Join-Path $RepositoryRoot $RelativePath
    if (Test-Path -LiteralPath $AbsolutePath -PathType Leaf) {
        [ordered]@{
            path = $RelativePath.Replace("\", "/")
            sha256 = Get-UpperSha256 $AbsolutePath
            size = (Get-Item -LiteralPath $AbsolutePath).Length
        }
    }
})

$Artifacts = @(
    [ordered]@{
        role = "proxy"
        fileName = [System.IO.Path]::GetFileName($ProxyPath)
        sourcePath = $ProxyPath
        sha256 = Get-UpperSha256 $ProxyPath
        size = (Get-Item -LiteralPath $ProxyPath).Length
    }
)
if ($DiagnosticMode -in @("d3d9_openvr_flat", "d3d9_hmd_camera", "d3d9_native_stereo")) {
    $Artifacts += [ordered]@{
        role = "openvr_runtime"
        fileName = [System.IO.Path]::GetFileName($OpenVrDllPath)
        sourcePath = $OpenVrDllPath
        sha256 = Get-UpperSha256 $OpenVrDllPath
        size = (Get-Item -LiteralPath $OpenVrDllPath).Length
    }
}
if ($DiagnosticMode -eq "d3d9_native_stereo") {
    foreach ($Name in @('cojvr_openvr_resolution_query.exe','cojvr_d3d9_resolution_limits.exe')) {
        $HelperPath=Join-Path ([IO.Path]::GetDirectoryName($ProxyPath)) $Name
        if (Test-Path -LiteralPath $HelperPath -PathType Leaf) {
            $Artifacts += [ordered]@{role='resolution_helper';fileName=$Name;sourcePath=$HelperPath;
                sha256=Get-UpperSha256 $HelperPath;size=(Get-Item -LiteralPath $HelperPath).Length}
        }
    }
    foreach ($File in $OpenVrInputManifest.files) {
        $Role = if ($File.path -eq 'actions.json') { 'openvr_action_manifest' }
            elseif ($File.path -eq 'bindings/psvr2_sense.json') { 'openvr_binding_psvr2_sense' }
            else { 'openvr_binding' }
        $Path = Join-Path $OpenVrInputDirectory $File.path
        $Artifacts += [ordered]@{
            role = $Role; fileName = 'cojvr_openvr_input/' + $File.path
            sourcePath = $Path; sha256 = $File.sha256; size = (Get-Item -LiteralPath $Path).Length
        }
    }
}

$ArtifactIdentity = @($Artifacts | ForEach-Object {
    [ordered]@{
        role = $_.role
        fileName = $_.fileName
        sha256 = $_.sha256
        size = $_.size
    }
})

$BuildIdentity = [ordered]@{
    configuration = $Configuration
    platform = "Win32"
    configurePreset = "win32-debug"
    diagnosticMode = $DiagnosticMode
}
$RebuildCommands = @(
    "tools/bootstrap_openvr.ps1",
    "tools/bootstrap_openxr.ps1",
    "cmake --preset win32-debug",
    "cmake --build --preset $($Configuration.ToLowerInvariant())"
)
if ($PublicRelease) {
    if ($Configuration -ne 'Release' -or $DiagnosticMode -ne 'd3d9_native_stereo') {
        throw 'Public release provenance requires Release/native stereo.'
    }
    $LinkFlags = '/INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%_PDB%'
    $ExpectedCache = [ordered]@{
        CMAKE_GENERATOR = 'Visual Studio 17 2022'
        CMAKE_GENERATOR_PLATFORM = 'Win32'
        CMAKE_HOME_DIRECTORY = $RepositoryRoot.Replace('\', '/')
        COJVR_BUILD_TESTS = 'ON'
        COJVR_ENABLE_OPENVR = 'ON'
        COJVR_ENABLE_OPENXR = 'OFF'
        CMAKE_SHARED_LINKER_FLAGS_RELEASE = $LinkFlags
    }
    $BuildDirectory = Split-Path -Parent (Split-Path -Parent $ProxyPath)
    $CachePath = Join-Path $BuildDirectory 'CMakeCache.txt'
    $Cache = @{}
    foreach ($Line in (Get-Content -LiteralPath $CachePath)) {
        if ($Line -match '^([A-Z0-9_]+):[^=]+=(.*)$' -and $ExpectedCache.Contains($Matches[1])) {
            $Key = $Matches[1]
            if ($Cache.ContainsKey($Key)) { throw "Duplicate public build cache entry: $Key" }
            $Cache[$Key] = $Matches[2]
        }
    }
    foreach ($Key in $ExpectedCache.Keys) {
        if (-not $Cache.ContainsKey($Key) -or $Cache[$Key] -cne $ExpectedCache[$Key]) {
            throw "Public build cache does not match the release recipe: $Key"
        }
    }
    $BuildIdentity.configurePreset = $null
    $BuildIdentity['cmake'] = [ordered]@{
        generator = $Cache.CMAKE_GENERATOR
        enableOpenVr = $true
        enableOpenXr = $false
        buildTests = $true
        sharedLinkerFlagsRelease = $LinkFlags
    }
    $RebuildCommands = @(
        'tools/bootstrap_openvr.ps1',
        ('cmake -S . -B build/win32-public-release -G "Visual Studio 17 2022" -A Win32 -DCOJVR_BUILD_TESTS=ON -DCOJVR_ENABLE_OPENVR=ON -DCOJVR_ENABLE_OPENXR=OFF "-DCMAKE_SHARED_LINKER_FLAGS_RELEASE=' + $LinkFlags + '"'),
        'cmake --build build/win32-public-release --config Release --parallel',
        'ctest --test-dir build/win32-public-release -C Release --output-on-failure'
    )
}

$Identity = [ordered]@{
    schemaVersion = 1
    manifestType = "cojvr-build"
    source = [ordered]@{
        headCommit = $HeadCommit
        headTree = $HeadTree
        branch = $Branch
        dirty = $Dirty
        reproducibleFromCommit = -not $Dirty
        statusPorcelain = @($StatusLines)
        trackedDiffSha256 = Get-TextSha256 $DiffText
        untrackedFiles = @($Untracked)
    }
    build = $BuildIdentity
    openVrInputManifest = $OpenVrInputManifest
    artifacts = @($ArtifactIdentity)
    rebuild = [ordered]@{
        commands = $RebuildCommands
    }
}
$IdentityJson = $Identity | ConvertTo-Json -Depth 10 -Compress
$ManifestId = Get-TextSha256 $IdentityJson

$Manifest = [ordered]@{
    schemaVersion = 1
    manifestType = "cojvr-build"
    manifestId = $ManifestId
    createdUtc = [DateTime]::UtcNow.ToString("o")
    repositoryRoot = $RepositoryRoot
    source = $Identity.source
    build = $Identity.build
    openVrInputManifest = $Identity.openVrInputManifest
    artifacts = $Identity.artifacts
    rebuild = $Identity.rebuild
}

$OutputDirectory = [System.IO.Path]::GetDirectoryName($OutputPath)
if (-not (Test-Path -LiteralPath $OutputDirectory -PathType Container)) {
    New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
}
$Json = $Manifest | ConvertTo-Json -Depth 10
[System.IO.File]::WriteAllText(
    $OutputPath,
    $Json + [Environment]::NewLine,
    [System.Text.UTF8Encoding]::new($false))

Write-Host "Build manifest: $OutputPath"
Write-Host "Manifest ID: $ManifestId"
Write-Host "Source: $HeadCommit (dirty=$($Dirty.ToString().ToLowerInvariant()))"
Write-Host "Proxy SHA-256: $($Artifacts[0].sha256)"
