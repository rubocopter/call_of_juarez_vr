param(
    [Parameter(Mandatory = $true)]
    [string]$GameDirectory,

    [string]$ProxyPath = "",
    [string]$BuildManifestPath = "",
    [string]$RunId = "",
    [string]$PythonExecutable = 'python',
    [string]$NeuralHostPath = '',
    [string]$NeuralRuntimeDirectory = '',

    [ValidateSet("full", "performance", "transport", "startup")]
    [string]$ValidationProfile = "full",
    [switch]$InteractionRegression,
    [switch]$IndependentHands,
    [switch]$LargeAddressAware,
    [switch]$ExperimentalGog,
    [switch]$ReloadWaitProbe,
    [switch]$ManualReload,
    [switch]$SchofieldMotion,
    [switch]$WinchesterReceiver,
    [switch]$RenderResourceProbe,
    [switch]$DynamiteMotion,
    [switch]$SampledSceneDepth,
    [switch]$TemporalSequence,
    [switch]$HeadTrackedAudio,
    [switch]$FrameLumaProbe,
    [ValidateSet('off','2560x1440','2560x1920')]
    [string]$IndependentEyeResolution = 'off',
    [switch]$RevolverFlourish
)

$ErrorActionPreference = "Stop"
if ($TemporalSequence) { $SampledSceneDepth = [switch]$true }
if ($SchofieldMotion -and (-not $ManualReload -or -not $IndependentHands)) {
    throw 'SchofieldMotion requires ManualReload and IndependentHands.'
}
if ($WinchesterReceiver -and (-not $ManualReload -or -not $IndependentHands)) {
    throw 'WinchesterReceiver requires ManualReload and IndependentHands.'
}
if ($InteractionRegression -and $ValidationProfile -ne 'full') {
    throw 'InteractionRegression requires the full validation profile.'
}
if ($HeadTrackedAudio) {
    throw 'HeadTrackedAudio is unavailable until a listener-only boundary is verified.'
}
. (Join-Path $PSScriptRoot "deployment_transaction.ps1")
. (Join-Path $PSScriptRoot "openvr_input_manifest.ps1")
. (Join-Path $PSScriptRoot "coj_executable_identity.ps1")

function Get-PeMachine([string]$Path) {
    $Stream = [System.IO.File]::Open($Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::Read)
    try {
        $Reader = [System.IO.BinaryReader]::new($Stream)
        try {
            if ($Stream.Length -lt 64 -or $Reader.ReadUInt16() -ne 0x5A4D) {
                throw "'$Path' is not a valid PE image (missing MZ header)."
            }
            $Stream.Position = 0x3C
            $PeOffset = $Reader.ReadUInt32()
            if ($PeOffset -gt ($Stream.Length - 6)) {
                throw "'$Path' has an invalid PE header offset."
            }
            $Stream.Position = $PeOffset
            if ($Reader.ReadUInt32() -ne 0x00004550) {
                throw "'$Path' is not a valid PE image (missing PE signature)."
            }
            return $Reader.ReadUInt16()
        } finally {
            $Reader.Dispose()
        }
    } finally {
        $Stream.Dispose()
    }
}

function Assert-Win32Pe([string]$Path, [string]$Role) {
    $Machine = Get-PeMachine $Path
    if ($Machine -ne 0x014C) {
        throw "$Role '$Path' is not Win32/x86 PE (machine=0x$($Machine.ToString('X4')))."
    }
}

function New-CojvrNeuralCandidate([string]$HostPath, [string]$RuntimeDirectory) {
    if ($HostPath.Length -eq 0 -and $RuntimeDirectory.Length -eq 0) { return $null }
    foreach ($Path in @($HostPath, $RuntimeDirectory)) {
        # Local drive-qualified paths only. INI metacharacters, control characters
        # and whitespace trimming must never change the path read by Win32.
        if ([string]::IsNullOrWhiteSpace($Path) -or $Path -ne $Path.Trim() -or
            $Path -notmatch '^[A-Za-z]:[\\/]' -or $Path -match '[\x00-\x1f\x7f";#=\[\]<>|?*]') {
            throw 'NeuralHostPath and NeuralRuntimeDirectory must both be absolute local paths safe for INI values.'
        }
    }
    $HostPath = [IO.Path]::GetFullPath($HostPath)
    $RuntimeDirectory = [IO.Path]::GetFullPath($RuntimeDirectory)
    if (-not (Test-Path -LiteralPath $HostPath -PathType Leaf) -or
        -not (Test-Path -LiteralPath $RuntimeDirectory -PathType Container)) {
        throw 'Neural helper file or runtime directory is missing.'
    }
    $Dependencies = @(
        [ordered]@{role='neural_host'; path=$HostPath},
        [ordered]@{role='neural_model'; path=(Join-Path $RuntimeDirectory 'nvngx_dlssnr.dll')},
        [ordered]@{role='neural_forwarder'; path=(Join-Path $RuntimeDirectory 'nvngx.dll_nr_bridge.dll')}
    )
    foreach ($Dependency in $Dependencies) {
        if (-not (Test-Path -LiteralPath $Dependency.path -PathType Leaf) -or
            (Get-PeMachine $Dependency.path) -ne 0x8664) {
            throw "Neural dependency '$($Dependency.path)' must be an existing x64 PE file."
        }
        $Dependency.sha256 = Get-CojvrFileSha256 $Dependency.path
        $Dependency.size = (Get-Item -LiteralPath $Dependency.path).Length
    }
    $Text = "[Neural]`r`nEnabled=1`r`nHostPath=$HostPath`r`nRuntimeDirectory=$RuntimeDirectory`r`nStageHeight=384`r`nTimeoutMs=8`r`n"
    # Set-Content -Encoding Unicode emits this BOM and UTF16LE payload.
    $Bytes = [byte[]]([Text.Encoding]::Unicode.GetPreamble() + [Text.Encoding]::Unicode.GetBytes($Text))
    $Hasher = [Security.Cryptography.SHA256]::Create()
    try { $Hash = [BitConverter]::ToString($Hasher.ComputeHash($Bytes)).Replace('-', '') }
    finally { $Hasher.Dispose() }
    return [pscustomobject]@{
        configText = $Text; configSha256 = $Hash
        evidence = [ordered]@{
            schemaVersion=1; manifestType='cojvr-neural-dependencies'; runId=$null
            externalDeveloperDependencies=$true; enabled=$true
            hostPath=$HostPath; runtimeDirectory=$RuntimeDirectory
            stageHeight=384; timeoutMs=8; configSha256=$Hash
            dependencies=$Dependencies
        }
    }
}

function New-CojvrNeuralConfigAsset([string]$Directory, $Candidate) {
    $Destination = Join-Path $Directory 'cojvr-neural.ini'
    if ($null -eq $Candidate) {
        if (Test-Path -LiteralPath $Destination) {
            throw 'Existing cojvr-neural.ini requires explicit Neural opt-in or removal before preparing a default-off candidate.'
        }
        return $null
    }
    foreach ($Name in @('cojvr-neural.cojvr-backup.ini', 'cojvr-neural.cojvr-installing.ini')) {
        if (Test-Path -LiteralPath (Join-Path $Directory $Name)) {
            throw "Unrecorded Neural deployment path '$Name' already exists; refusing to overwrite it."
        }
    }
    $HadOriginal = Test-Path -LiteralPath $Destination
    if ($HadOriginal -and -not (Test-Path -LiteralPath $Destination -PathType Leaf)) {
        throw 'Neural config destination must be a file.'
    }
    return [ordered]@{
        role='neural_config'; kind='file'; destination='cojvr-neural.ini'
        backup='cojvr-neural.cojvr-backup.ini'; temporary='cojvr-neural.cojvr-installing.ini'
        hadOriginal=$HadOriginal
        originalSha256=if ($HadOriginal) { Get-CojvrFileSha256 $Destination } else { $null }
        stagedSha256=$Candidate.configSha256
    }
}

function Install-CojvrNeuralCandidate([string]$Directory, [string]$RunDirectory,
    [string]$RunId, $Candidate, $Asset) {
    # The full stage journal must already own this exact asset before any write.
    $Journal = Get-Content -LiteralPath (Join-Path $Directory '.cojvr-deployment-transaction.json') -Raw | ConvertFrom-Json
    $Recorded = @($Journal.assets | Where-Object { $_.role -eq 'neural_config' })
    if ($Journal.operation -ne 'stage' -or $Journal.runId -cne $RunId -or $Recorded.Count -ne 1) {
        throw 'Neural staging requires its recorded stage transaction and fresh run identity.'
    }
    foreach ($Key in @('kind','destination','backup','temporary','hadOriginal','originalSha256','stagedSha256')) {
        if ($Recorded[0].$Key -cne $Asset[$Key]) { throw 'Neural asset differs from its transaction inventory.' }
    }
    foreach ($Dependency in $Candidate.evidence.dependencies) {
        if ((Get-CojvrFileSha256 $Dependency.path) -ne $Dependency.sha256) {
            throw "Neural dependency '$($Dependency.path)' changed before staging."
        }
    }
    $Source = Join-Path $RunDirectory 'cojvr-neural.ini'
    $EvidencePath = Join-Path $RunDirectory 'neural-dependencies.json'
    if ((Test-Path -LiteralPath $Source) -or (Test-Path -LiteralPath $EvidencePath)) {
        throw 'Neural run evidence already exists; use a fresh run.'
    }
    Set-Content -LiteralPath $Source -Value $Candidate.configText -Encoding Unicode -NoNewline
    $Candidate.evidence.runId = $RunId
    [IO.File]::WriteAllText($EvidencePath, ($Candidate.evidence | ConvertTo-Json -Depth 8) + [Environment]::NewLine,
        [Text.UTF8Encoding]::new($false))
    $Destination = Join-Path $Directory $Asset.destination
    $Backup = Join-Path $Directory $Asset.backup
    $Temporary = Join-Path $Directory $Asset.temporary
    if ((Test-Path -LiteralPath $Backup) -or (Test-Path -LiteralPath $Temporary)) {
        throw 'Neural backup/temporary appeared after inventory; refusing to overwrite it.'
    }
    if ($Asset.hadOriginal) {
        if ((Get-CojvrFileSha256 $Destination) -ne $Asset.originalSha256) {
            throw 'Original Neural config changed after inventory.'
        }
        Move-Item -LiteralPath $Destination -Destination $Backup
        Invoke-CojvrDeploymentCheckpoint 'stage_neural_backup_created'
    } elseif (Test-Path -LiteralPath $Destination) {
        throw 'Unrecorded Neural config appeared after inventory.'
    }
    Install-CojvrVerifiedFile $Source $Destination $Temporary $Asset.stagedSha256 'stage_neural_published'
}

$NeuralCandidate = New-CojvrNeuralCandidate $NeuralHostPath $NeuralRuntimeDirectory

if ([string]::IsNullOrWhiteSpace($ProxyPath)) {
    $ProxyPath = Join-Path $PSScriptRoot "..\build\win32-debug\Release\d3d9.dll"
}

$ExpectedChromeEngineHash = "DB69BC35919FE57187766771A2452ACA11090474F6D63DF1A85A80EDED131EC8"
$GameDirectory = [System.IO.Path]::GetFullPath($GameDirectory)
$ProxyPath = [System.IO.Path]::GetFullPath($ProxyPath)
$Executable = Join-Path $GameDirectory "CoJ.exe"
$ExecutableBackup = Join-Path $GameDirectory "CoJ.cojvr-backup.exe"
$ExecutableTemporary = Join-Path $GameDirectory "CoJ.cojvr-installing.exe"
$PatchedExecutableSource = $null
$ChromeEngine = Join-Path $GameDirectory "ChromeEngine3.dll"
$Destination = Join-Path $GameDirectory "d3d9.dll"
$Backup = Join-Path $GameDirectory "d3d9.cojvr-backup.dll"
$Log = Join-Path $GameDirectory "cojvr.log"
$PoolProbeLog = Join-Path $GameDirectory "cojvr-d3d9-pool-probe.csv"
$State = Join-Path $GameDirectory ".cojvr-d3d9-stage.json"
$CurrentRun = Join-Path $GameDirectory ".cojvr-run.json"
$EvidenceRoot = Join-Path $GameDirectory ".cojvr-evidence"
$D3D9ExMarker = Join-Path $GameDirectory ".cojvr-d3d9-ex-bridge"
$CameraControl = Join-Path $GameDirectory "cojvr-camera-control.json"
$CameraControlBackup = Join-Path $GameDirectory "cojvr-camera-control.cojvr-backup.json"
$NativeStereoSummary = Join-Path $GameDirectory "cojvr-native-stereo-summary.json"
$MovementSummary = Join-Path $GameDirectory "cojvr-movement-summary.json"
$OpenVrDestination = Join-Path $GameDirectory "openvr_api.dll"
$OpenVrBackup = Join-Path $GameDirectory "openvr_api.cojvr-backup.dll"
$OpenVrInputDestination = Join-Path $GameDirectory "cojvr_openvr_input"
$OpenVrInputBackup = Join-Path $GameDirectory "cojvr_openvr_input.cojvr-backup"
$ProxyTemporary = Join-Path $GameDirectory "d3d9.cojvr-installing.dll"
$CameraControlTemporary = Join-Path $GameDirectory "cojvr-camera-control.cojvr-installing.json"
$OpenVrTemporary = Join-Path $GameDirectory "openvr_api.cojvr-installing.dll"
$OpenVrInputTemporary = Join-Path $GameDirectory "cojvr_openvr_input.cojvr-installing"
$TransactionJournal = Join-Path $GameDirectory ".cojvr-deployment-transaction.json"
$CodeArchive = Join-Path $GameDirectory "code.pak"
$CodeBackup = Join-Path $GameDirectory "code.cojvr-backup.pak"
$CodeTemporary = Join-Path $GameDirectory "code.cojvr-installing.pak"
$PatchedCodeSource = $null
$PlayerArchive = Join-Path $GameDirectory "Data0.pak"
$PlayerBackup = Join-Path $GameDirectory "Data0.cojvr-backup.pak"
$PlayerTemporary = Join-Path $GameDirectory "Data0.cojvr-installing.pak"
$PatchedPlayerSource = $null

if (Get-Process -Name CoJ -ErrorAction SilentlyContinue) {
    throw "Call of Juarez is running. Close it before staging a candidate."
}
if (Test-Path -LiteralPath $TransactionJournal -PathType Leaf) {
    [void](Complete-CojvrDeploymentRecovery $GameDirectory)
    Write-Host "Recovered the previous interrupted CoJ VR deployment transaction."
}

$ProxyLeaf = [System.IO.Path]::GetFileName($ProxyPath)
$IsReadbackDiagnostic = $ProxyLeaf -ieq "d3d9_readback.dll"
$IsOpenVrFlatDiagnostic = $ProxyLeaf -ieq "d3d9_openvr_flat.dll"
$IsCameraProbe = $ProxyLeaf -ieq "d3d9_camera_probe.dll"
$IsHmdCamera = $ProxyLeaf -ieq "d3d9_hmd_camera.dll"
$IsNativeStereo = $ProxyLeaf -ieq "d3d9_native_stereo.dll"
if ($InteractionRegression -and -not $IsNativeStereo) {
    throw 'InteractionRegression requires the native-stereo candidate.'
}
if ($null -ne $NeuralCandidate -and -not $IsNativeStereo) {
    throw 'Neural opt-in requires the native-stereo candidate.'
}
$NeuralConfigAsset = if ($IsNativeStereo) { New-CojvrNeuralConfigAsset $GameDirectory $NeuralCandidate } else { $null }
$ManagePlayerArchive = $IsNativeStereo
if ($RevolverFlourish -and (-not $IsNativeStereo -or -not $IndependentHands)) {
    throw 'RevolverFlourish requires native stereo with independent hands.'
}
if ($IndependentHands -and -not $IsNativeStereo) { throw "Independent hands require the native-stereo candidate." }
if ($ReloadWaitProbe -and (-not $IsNativeStereo -or -not $IndependentHands)) {
    throw "ReloadWaitProbe requires native stereo with independent hands."
}
if ($RenderResourceProbe -and (-not $IsNativeStereo -or -not $IndependentHands)) {
    throw 'RenderResourceProbe requires native stereo with independent hands.'
}
if ($DynamiteMotion -and (-not $IsNativeStereo -or -not $IndependentHands)) {
    throw 'DynamiteMotion requires native stereo with independent hands.'
}
if ($SampledSceneDepth -and (-not $IsNativeStereo -or -not $IndependentHands -or
    $IndependentEyeResolution -ne 'off' -or $RenderResourceProbe)) {
    throw 'SampledSceneDepth requires ordinary native stereo with independent hands and no resource census.'
}
if ($ManualReload -and ($ReloadWaitProbe -or -not $IsNativeStereo -or -not $IndependentHands)) {
    throw 'ManualReload requires native stereo with independent hands and cannot combine with ReloadWaitProbe.'
}
if ($LargeAddressAware -and (-not $IsNativeStereo -or -not [Environment]::Is64BitOperatingSystem -or
    [Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT)) {
    throw "LargeAddressAware requires the exact native-stereo candidate on 64-bit Windows."
}
$IsPoolProbe = $ProxyLeaf -ieq "d3d9_pool_probe.dll"
$IsCameraIntegration = $IsCameraProbe -or $IsHmdCamera -or $IsNativeStereo
$IsOpenVrIntegration = $IsHmdCamera -or $IsNativeStereo
$DiagnosticMode = if ($IsReadbackDiagnostic) {
    "d3d9_readback"
} elseif ($IsOpenVrFlatDiagnostic) {
    "d3d9_openvr_flat"
} elseif ($IsCameraProbe) {
    "d3d9_camera_probe"
} elseif ($IsHmdCamera) {
    "d3d9_hmd_camera"
} elseif ($IsNativeStereo) {
    "d3d9_native_stereo"
} elseif ($IsPoolProbe) {
    "d3d9_pool_probe"
} else {
    "d3d9_forwarding"
}

$D3D9ExEnvironmentRequested = $env:COJVR_D3D9_EX_BRIDGE -match "^(1|true|on)$"
if ($D3D9ExEnvironmentRequested -or (Test-Path -LiteralPath $D3D9ExMarker -PathType Leaf)) {
    throw "D3D9Ex is a laboratory-only path and must be disabled before classic diagnostic staging. Remove the marker/unset COJVR_D3D9_EX_BRIDGE explicitly."
}

if ([string]::IsNullOrWhiteSpace($BuildManifestPath)) {
    $BuildManifestPath = Join-Path `
        ([System.IO.Path]::GetDirectoryName($ProxyPath)) `
        "$([System.IO.Path]::GetFileNameWithoutExtension($ProxyPath)).build-manifest.json"
}
$BuildManifestPath = [System.IO.Path]::GetFullPath($BuildManifestPath)

if (-not (Test-Path -LiteralPath $Executable -PathType Leaf)) {
    throw "CoJ.exe was not found in '$GameDirectory'."
}

if (-not (Test-Path -LiteralPath $ProxyPath -PathType Leaf)) {
    throw "Release proxy was not found at '$ProxyPath'. Build the Release preset first."
}

if (-not (Test-Path -LiteralPath $BuildManifestPath -PathType Leaf)) {
    throw "Build manifest was not found at '$BuildManifestPath'. Run tools\new_build_manifest.ps1 for this exact proxy first."
}

$BuildManifest = Get-Content -LiteralPath $BuildManifestPath -Raw | ConvertFrom-Json
if ([string]$BuildManifest.manifestType -ne "cojvr-build" -or
    [int]$BuildManifest.schemaVersion -ne 1) {
    throw "Build manifest '$BuildManifestPath' has an unsupported schema."
}
if ([string]$BuildManifest.build.platform -ne "Win32") {
    throw "Build manifest platform '$($BuildManifest.build.platform)' is not the required Win32 target."
}
if ([string]$BuildManifest.build.diagnosticMode -ne $DiagnosticMode) {
    throw "Build manifest diagnostic mode '$($BuildManifest.build.diagnosticMode)' does not match '$DiagnosticMode'."
}
$ProxyArtifact = @($BuildManifest.artifacts | Where-Object { [string]$_.role -eq "proxy" })
if ($ProxyArtifact.Count -ne 1) {
    throw "Build manifest must contain exactly one proxy artifact."
}
$ProxyHash = (Get-FileHash -LiteralPath $ProxyPath -Algorithm SHA256).Hash.ToUpperInvariant()
if ($ProxyHash -ne ([string]$ProxyArtifact[0].sha256).ToUpperInvariant()) {
    throw "Proxy SHA-256 does not match the selected build manifest."
}
$OpenVrArtifact = @($BuildManifest.artifacts | Where-Object { [string]$_.role -eq "openvr_runtime" })
$OpenVrSource = $null
if ($IsOpenVrIntegration) {
    if ($OpenVrArtifact.Count -ne 1) {
        throw "OpenVR camera/stereo manifest must contain exactly one OpenVR runtime artifact."
    }
    $OpenVrSource = Join-Path ([System.IO.Path]::GetDirectoryName($ProxyPath)) ([string]$OpenVrArtifact[0].fileName)
    if (-not (Test-Path -LiteralPath $OpenVrSource -PathType Leaf)) {
        throw "OpenVR runtime artifact was not found at '$OpenVrSource'."
    }
    $OpenVrHash = (Get-FileHash -LiteralPath $OpenVrSource -Algorithm SHA256).Hash.ToUpperInvariant()
    if ($OpenVrHash -ne ([string]$OpenVrArtifact[0].sha256).ToUpperInvariant()) {
        throw "OpenVR runtime SHA-256 does not match the selected build manifest."
    }
}
$StagedOpenVrInputManifest = $null
if ($IsNativeStereo) {
    $ProxyDirectory = [IO.Path]::GetDirectoryName($ProxyPath)
    $OpenVrInputSource = Join-Path $ProxyDirectory 'cojvr_openvr_input'
    $StagedOpenVrInputManifest = Get-CojvrOpenVrInputManifest $OpenVrInputSource
    if ($null -ne $BuildManifest.PSObject.Properties['openVrInputManifest']) {
        Assert-CojvrOpenVrInputManifest $BuildManifest.openVrInputManifest
        $Recorded = @($BuildManifest.openVrInputManifest.files | Sort-Object { [string]$_.path })
        $Discovered = @($StagedOpenVrInputManifest.files)
        if ($Recorded.Count -ne $Discovered.Count) { throw 'OpenVR input inventory count does not match the selected build manifest.' }
        for ($Index = 0; $Index -lt $Recorded.Count; ++$Index) {
            if ([string]$Recorded[$Index].path -cne [string]$Discovered[$Index].path -or
                ([string]$Recorded[$Index].sha256).ToUpperInvariant() -cne [string]$Discovered[$Index].sha256) {
                throw 'OpenVR input inventory does not match the selected build manifest.'
            }
        }
    }
    $InputArtifacts = @($BuildManifest.artifacts | Where-Object {
        [string]$_.role -eq 'openvr_action_manifest' -or [string]$_.role -like 'openvr_binding*' -or
        [string]$_.fileName -like 'cojvr_openvr_input*'
    })
    if ($InputArtifacts.Count -ne $StagedOpenVrInputManifest.files.Count) { throw 'OpenVR input artifact inventory is incomplete or duplicated.' }
    foreach ($File in $StagedOpenVrInputManifest.files) {
        $ExpectedRole = if ($File.path -eq 'actions.json') { 'openvr_action_manifest' }
            elseif ($File.path -eq 'bindings/psvr2_sense.json') { 'openvr_binding_psvr2_sense' } else { 'openvr_binding' }
        $InputMatches = @($InputArtifacts | Where-Object { [string]$_.fileName -ceq ('cojvr_openvr_input/' + $File.path) })
        if ($InputMatches.Count -ne 1 -or [string]$InputMatches[0].role -cne $ExpectedRole -or
            [string]$InputMatches[0].sha256 -notmatch '^[0-9A-Fa-f]{64}$' -or
            ([string]$InputMatches[0].sha256).ToUpperInvariant() -cne $File.sha256) {
            throw "OpenVR input artifact path/role/SHA-256 mismatch for '$($File.path)'."
        }
    }
}

$ActualHash = (Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash.ToUpperInvariant()
$ExactBuild = Get-CoJExactExecutableBuild $ActualHash
if ($null -eq $ExactBuild) {
    throw "CoJ.exe SHA-256 is not a recognized exact original build: $ActualHash."
}
if (($ExactBuild.Edition -eq 'gog') -ne $ExperimentalGog.IsPresent) {
    throw 'GOG requires the explicit -ExperimentalGog switch; Steam must not use that switch.'
}
$ExpectedCoJHash = $ExactBuild.Original
$ExpectedLaaCoJHash = $ExactBuild.Derived
Assert-Win32Pe $Executable "Game executable"
Assert-Win32Pe $ProxyPath "Proxy artifact"
if ($IsOpenVrIntegration) {
    Assert-Win32Pe $OpenVrSource "OpenVR runtime artifact"
}

$ChromeEngineHash = if (Test-Path -LiteralPath $ChromeEngine -PathType Leaf) {
    (Get-FileHash -LiteralPath $ChromeEngine -Algorithm SHA256).Hash.ToUpperInvariant()
} else {
    $null
}

if (($IsCameraIntegration -or $IsPoolProbe) -and $ChromeEngineHash -ne $ExpectedChromeEngineHash) {
    throw "Diagnostic requires the exact inspected ChromeEngine3.dll. Expected $ExpectedChromeEngineHash, got '$ChromeEngineHash'."
}
if ($IsCameraIntegration -or $IsPoolProbe) {
    Assert-Win32Pe $ChromeEngine "ChromeEngine3.dll"
}

if (Test-Path -LiteralPath $Backup) {
    throw "Backup '$Backup' already exists. Restore or remove it before staging another proxy."
}
if (Test-Path -LiteralPath $ExecutableBackup) {
    throw "Original CoJ.exe backup already exists; refusing to overwrite it."
}

if (Test-Path -LiteralPath $State) {
    throw "A previous CoJ VR staging state already exists at '$State'. Unstage it first."
}
if ($IsCameraIntegration -and (Test-Path -LiteralPath $CameraControlBackup)) {
    throw "Camera-control backup '$CameraControlBackup' already exists. Restore or remove it before staging the camera probe."
}
if ($IsOpenVrIntegration -and (Test-Path -LiteralPath $OpenVrBackup)) {
    throw "OpenVR backup '$OpenVrBackup' already exists. Restore or remove it before staging the OpenVR candidate."
}
if ($IsNativeStereo -and (Test-Path -LiteralPath $OpenVrInputBackup)) {
    throw "OpenVR input backup '$OpenVrInputBackup' already exists. Restore or remove it before staging the native-stereo candidate."
}
foreach ($TemporaryPath in @($ProxyTemporary, $CameraControlTemporary, $OpenVrTemporary, $OpenVrInputTemporary, $CodeTemporary, $PlayerTemporary, $ExecutableTemporary)) {
    if (Test-Path -LiteralPath $TemporaryPath) {
        throw "Temporary deployment path '$TemporaryPath' already exists without a recovery journal. Refusing to overwrite it."
    }
}

if ($IsNativeStereo) {
    if (Test-Path -LiteralPath $CodeBackup) { throw "An original code.pak backup already exists; refusing to overwrite it." }
    $OriginalCodeHash = Get-CojvrFileSha256 $CodeArchive
    if ($OriginalCodeHash -ne "F9DB47C166E03F23E37CBCDFD5344E4AD4C5C9134F35E8F6DCDF66DB7E71CE12") {
        throw "Unknown code.pak SHA-256; refusing game-specific shot mutation."
    }
}
if ($ManagePlayerArchive) {
    if (Test-Path -LiteralPath $PlayerBackup) { throw "An original Data0.pak backup already exists; refusing to overwrite it." }
    $OriginalPlayerHash = Get-CojvrFileSha256 $PlayerArchive
    if ($OriginalPlayerHash -ne $ExactBuild.Data0) {
        throw "Unknown Data0.pak SHA-256; refusing player geometry mutation."
    }
}

if ([string]::IsNullOrWhiteSpace($RunId)) {
    $RunId = "{0}-{1}" -f [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ"), ([Guid]::NewGuid().ToString("N").Substring(0, 12))
}
if ($RunId -notmatch "^[A-Za-z0-9._-]+$") {
    throw "RunId may contain only letters, digits, '.', '_' and '-'."
}

$RunDirectory = Join-Path (Join-Path $EvidenceRoot "runs") $RunId
if (Test-Path -LiteralPath $RunDirectory) {
    throw "Run evidence directory '$RunDirectory' already exists. Choose a unique RunId."
}
$HadOriginal = Test-Path -LiteralPath $Destination -PathType Leaf
$HadOriginalCameraControl = $IsCameraIntegration -and (Test-Path -LiteralPath $CameraControl -PathType Leaf)
$HadOriginalOpenVr = $IsOpenVrIntegration -and (Test-Path -LiteralPath $OpenVrDestination -PathType Leaf)
$HadOriginalOpenVrInput = $IsNativeStereo -and (Test-Path -LiteralPath $OpenVrInputDestination -PathType Container)
$CameraControlText = "{`n  `"enabled`": false,`n  `"trackingEnabled`": false,`n  `"bodyIkEnabled`": false,`n  `"recenter`": false,`n  `"yawDegrees`": 0,`n  `"pitchDegrees`": 0,`n  `"movementTraceEnabled`": false,`n  `"movementTracePhase`": `"off`",`n  `"vrGameplayInputEnabled`": true,`n  `"captureReadbackEnabled`": true,`n  `"secondEyeRenderEnabled`": true`n}`n"
if ($RenderResourceProbe) {
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true', '"secondEyeRenderEnabled": true, "renderResourceProbeEnabled": true')
}
if ($DynamiteMotion) {
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true', '"secondEyeRenderEnabled": true, "dynamiteMotion": true')
}
$RevolverFlourishJson = $RevolverFlourish.IsPresent.ToString().ToLowerInvariant()
$CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true',
    ('"secondEyeRenderEnabled": true, "revolverFlourish": ' + $RevolverFlourishJson))
if ($SampledSceneDepth) {
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true', '"secondEyeRenderEnabled": true, "sampledSceneDepthEnabled": true')
}
if ($TemporalSequence) {
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true', '"secondEyeRenderEnabled": true, "sampledTemporalSequenceEnabled": true')
}
if ($FrameLumaProbe) {
    if (-not $IsNativeStereo -or -not $IndependentHands -or $IndependentEyeResolution -ne 'off') {
        throw 'FrameLumaProbe requires ordinary native stereo with independent hands and the private bank off.'
    }
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true', '"secondEyeRenderEnabled": true, "frameLumaProbeEnabled": true')
}
if ($IndependentEyeResolution -ne 'off') {
    if (-not $IsNativeStereo -or -not $IndependentHands -or -not $LargeAddressAware) {
        throw 'IndependentEyeResolution requires the native stereo independent-hands LAA prototype.'
    }
    $CameraControlText = $CameraControlText.Replace('"secondEyeRenderEnabled": true',
        ('"secondEyeRenderEnabled": true, "independentEyeResolution": "' + $IndependentEyeResolution + '"'))
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
$CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
if ($IndependentHands) {
    $CameraControlText = $CameraControlText.Replace('"bodyIkEnabled": false,', '"bodyIkEnabled": false, "independentHandsEnabled": true,')
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
if ($ReloadWaitProbe) {
    $CameraControlText = $CameraControlText.Replace('"movementTraceEnabled": false,',
        '"movementTraceEnabled": false, "reloadTraceEnabled": true, "reloadWaitProbeInstalled": true,')
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
if ($ManualReload) {
    $CameraControlText = $CameraControlText.Replace('"movementTraceEnabled": false,',
        '"movementTraceEnabled": false, "reloadTraceEnabled": true, "manualReloadInstalled": true,')
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
if ($SchofieldMotion) {
    $CameraControlText = $CameraControlText.Replace('"manualReloadInstalled": true,',
        '"manualReloadInstalled": true, "schofieldMotion": true,')
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
if ($WinchesterReceiver) {
    $CameraControlText = $CameraControlText.Replace('"manualReloadInstalled": true,',
        '"manualReloadInstalled": true, "winchesterReceiver": true,')
    $CameraControlBytes = [System.Text.UTF8Encoding]::new($false).GetBytes($CameraControlText)
}
$CameraControlHashBytes = [System.Security.Cryptography.SHA256]::Create().ComputeHash($CameraControlBytes)
$CameraControlStagedHash = -join ($CameraControlHashBytes | ForEach-Object { $_.ToString("X2") })
$JournalAssets = @(
    [ordered]@{
        role = "proxy"; kind = "file"; destination = "d3d9.dll"; backup = "d3d9.cojvr-backup.dll"
        temporary = "d3d9.cojvr-installing.dll"
        hadOriginal = $HadOriginal
        originalSha256 = if ($HadOriginal) { Get-CojvrFileSha256 $Destination } else { $null }
        stagedSha256 = $ProxyHash
    }
)
$StagedExecutableHash = if ($LargeAddressAware) { $ExpectedLaaCoJHash } else { $ActualHash }
if ($null -ne $NeuralConfigAsset) { $JournalAssets += $NeuralConfigAsset }
if ($LargeAddressAware) {
    $JournalAssets += [ordered]@{
        role = "game_executable"; kind = "file"; destination = "CoJ.exe"; backup = "CoJ.cojvr-backup.exe"
        temporary = "CoJ.cojvr-installing.exe"; hadOriginal = $true
        originalSha256 = $ActualHash; stagedSha256 = $StagedExecutableHash
    }
}
if ($IsCameraIntegration) {
    $JournalAssets += [ordered]@{
        role = "camera_control"; kind = "file"; destination = "cojvr-camera-control.json"; backup = "cojvr-camera-control.cojvr-backup.json"
        temporary = "cojvr-camera-control.cojvr-installing.json"
        hadOriginal = $HadOriginalCameraControl
        originalSha256 = if ($HadOriginalCameraControl) { Get-CojvrFileSha256 $CameraControl } else { $null }
        stagedSha256 = $CameraControlStagedHash
    }
}
if ($IsOpenVrIntegration) {
    $JournalAssets += [ordered]@{
        role = "openvr_runtime"; kind = "file"; destination = "openvr_api.dll"; backup = "openvr_api.cojvr-backup.dll"
        temporary = "openvr_api.cojvr-installing.dll"
        hadOriginal = $HadOriginalOpenVr
        originalSha256 = if ($HadOriginalOpenVr) { Get-CojvrFileSha256 $OpenVrDestination } else { $null }
        stagedSha256 = $OpenVrHash
    }
}
$OriginalInputManifest = @()
if ($IsNativeStereo) {
    $OriginalInputManifest = @(if ($HadOriginalOpenVrInput) {
        @(Get-CojvrDirectoryManifest $OpenVrInputDestination)
    })
    $JournalAssets += [ordered]@{
        role = "openvr_input"; kind = "directory"; destination = "cojvr_openvr_input"; backup = "cojvr_openvr_input.cojvr-backup"
        temporary = "cojvr_openvr_input.cojvr-installing"
        hadOriginal = $HadOriginalOpenVrInput
        originalManifest = @($OriginalInputManifest)
        stagedManifest = @($StagedOpenVrInputManifest.files)
    }
}
if ($IsNativeStereo) {
    $PatchedCodeSource = Join-Path ([System.IO.Path]::GetTempPath()) ("cojvr-code-" + [Guid]::NewGuid().ToString("N") + ".pak")
    try {
        $PatchArguments = @($CodeArchive, $PatchedCodeSource)
        if ($ReloadWaitProbe) { $PatchArguments += '--reload-wait-probe' }
        if ($ManualReload) { $PatchArguments += '--manual-reload' }
        if ($RenderResourceProbe) { $PatchArguments += '--dynamite-trace' }
        if ($DynamiteMotion) { $PatchArguments += '--dynamite-motion' }
        $TutorialDataEn = Join-Path $GameDirectory 'DataEn.pak'
        if (Test-Path -LiteralPath $TutorialDataEn -PathType Leaf) {
            $PatchArguments += @('--tutorial-data-en', $TutorialDataEn)
        }
        & $PythonExecutable -B (Join-Path $PSScriptRoot "patch_coj_weapon_consumers.py") @PatchArguments
        if ($LASTEXITCODE -ne 0) { throw "Exact weapon consumer patch failed." }
        $PatchedCodeHash = Get-CojvrFileSha256 $PatchedCodeSource
    } catch {
        if (Test-Path -LiteralPath $PatchedCodeSource -PathType Leaf) { Remove-Item -LiteralPath $PatchedCodeSource -Force }
        throw
    }
    $JournalAssets += [ordered]@{
        role = "game_weapon_consumers"; kind = "file"; destination = "code.pak"; backup = "code.cojvr-backup.pak"
        temporary = "code.cojvr-installing.pak"; hadOriginal = $true
        originalSha256 = $OriginalCodeHash; stagedSha256 = $PatchedCodeHash
    }
}

if ($ManagePlayerArchive) {
    $PatchedPlayerSource = Join-Path ([System.IO.Path]::GetTempPath()) ("cojvr-player-" + [Guid]::NewGuid().ToString("N") + ".pak")
    try {
        $PlayerArguments = @($PlayerArchive, $PatchedPlayerSource, '--native-settings')
        if (-not $IndependentHands) { $PlayerArguments += '--settings-only' }
        & $PythonExecutable -B (Join-Path $PSScriptRoot "split_coj_player_mesh.py") @PlayerArguments
        if ($LASTEXITCODE -ne 0) { throw "Exact player geometry split failed." }
        $PatchedPlayerHash = Get-CojvrFileSha256 $PatchedPlayerSource
    } catch {
        if (Test-Path -LiteralPath $PatchedCodeSource -PathType Leaf) { Remove-Item -LiteralPath $PatchedCodeSource -Force }
        if (Test-Path -LiteralPath $PatchedPlayerSource -PathType Leaf) { Remove-Item -LiteralPath $PatchedPlayerSource -Force }
        throw
    }
    $JournalAssets += [ordered]@{
        role = "game_player_geometry"; kind = "file"; destination = "Data0.pak"; backup = "Data0.cojvr-backup.pak"
        temporary = "Data0.cojvr-installing.pak"; hadOriginal = $true
        originalSha256 = $OriginalPlayerHash; stagedSha256 = $PatchedPlayerHash
    }
}

try {
    [void](Write-CojvrDeploymentJournal $GameDirectory "stage" $RunId $DiagnosticMode $JournalAssets)
    if ($LargeAddressAware) {
        $PatchedExecutableSource = Join-Path ([IO.Path]::GetTempPath()) ("cojvr-executable-" + [Guid]::NewGuid().ToString("N") + ".exe")
        & $PythonExecutable -B (Join-Path $PSScriptRoot "patch_coj_large_address.py") $Executable $PatchedExecutableSource
        if ($LASTEXITCODE -ne 0 -or (Get-CojvrFileSha256 $PatchedExecutableSource) -ne $StagedExecutableHash) {
            throw "Exact CoJ LargeAddressAware patch failed verification."
        }
        # Recheck the original immediately before taking ownership of it.
        if ((Get-CojvrFileSha256 $Executable) -ne $ExpectedCoJHash) { throw "Original CoJ.exe changed before staging." }
        Move-Item -LiteralPath $Executable -Destination $ExecutableBackup
        Invoke-CojvrDeploymentCheckpoint "stage_executable_backup_created"
        Install-CojvrVerifiedFile $PatchedExecutableSource $Executable $ExecutableTemporary $StagedExecutableHash "stage_executable_published"
    }
$HistoricalDirectory = Join-Path `
    (Join-Path $EvidenceRoot "historical") `
    ("{0}-{1}" -f [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ"), ([Guid]::NewGuid().ToString("N").Substring(0, 8)))
New-Item -ItemType Directory -Path $RunDirectory -Force | Out-Null
Copy-Item -LiteralPath $BuildManifestPath -Destination (Join-Path $RunDirectory "build-manifest.json")

$HistoricalFiles = @(
    $Log,
    (Join-Path $GameDirectory "callstack.txt"),
    $CurrentRun,
    $NativeStereoSummary,
    $MovementSummary
)
if ($IsPoolProbe) { $HistoricalFiles += $PoolProbeLog }
foreach ($HistoricalFile in $HistoricalFiles) {
    if (Test-Path -LiteralPath $HistoricalFile -PathType Leaf) {
        New-Item -ItemType Directory -Path $HistoricalDirectory -Force | Out-Null
        Move-Item -LiteralPath $HistoricalFile -Destination `
            (Join-Path $HistoricalDirectory ([System.IO.Path]::GetFileName($HistoricalFile)))
    }
}

if ($HadOriginal) {
    Move-Item -LiteralPath $Destination -Destination $Backup
    Invoke-CojvrDeploymentCheckpoint "stage_proxy_backup_created"
    Write-Host "Backed up existing d3d9.dll to d3d9.cojvr-backup.dll"
}

    Install-CojvrVerifiedFile `
        $ProxyPath $Destination $ProxyTemporary $ProxyHash "stage_proxy_published"
    if ($ManagePlayerArchive) {
        Move-Item -LiteralPath $PlayerArchive -Destination $PlayerBackup
        Invoke-CojvrDeploymentCheckpoint "stage_player_backup_created"
        Install-CojvrVerifiedFile $PatchedPlayerSource $PlayerArchive $PlayerTemporary $PatchedPlayerHash "stage_player_published"
    }
    if ($IsNativeStereo) {
        Move-Item -LiteralPath $CodeArchive -Destination $CodeBackup
        Invoke-CojvrDeploymentCheckpoint "stage_code_backup_created"
        Install-CojvrVerifiedFile $PatchedCodeSource $CodeArchive $CodeTemporary $PatchedCodeHash "stage_code_published"
    }
    if ($IsOpenVrIntegration) {
        if ($HadOriginalOpenVr) {
            Move-Item -LiteralPath $OpenVrDestination -Destination $OpenVrBackup
            Invoke-CojvrDeploymentCheckpoint "stage_openvr_backup_created"
        }
        Install-CojvrVerifiedFile `
            $OpenVrSource $OpenVrDestination $OpenVrTemporary $OpenVrHash `
            "stage_openvr_published"
    }
    if ($IsNativeStereo) {
        if ($HadOriginalOpenVrInput) {
            Move-Item -LiteralPath $OpenVrInputDestination -Destination $OpenVrInputBackup
            Invoke-CojvrDeploymentCheckpoint "stage_openvr_input_backup_created"
        }
        New-Item -ItemType Directory -Path (Join-Path $OpenVrInputTemporary "bindings") -Force | Out-Null
        Invoke-CojvrDeploymentCheckpoint "stage_openvr_input_temporary_created"
        foreach ($File in $StagedOpenVrInputManifest.files) {
            $Target = Join-Path $OpenVrInputTemporary $File.path
            New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($Target)) -Force | Out-Null
            Copy-Item -LiteralPath (Join-Path $OpenVrInputSource $File.path) -Destination $Target
            if ($File.path -eq 'actions.json') { Invoke-CojvrDeploymentCheckpoint "stage_openvr_action_copied" }
            else { Invoke-CojvrDeploymentCheckpoint "stage_openvr_binding_copied" }
        }
        $OpenVrInputAssets = @(
            $JournalAssets | Where-Object { [string]$_.role -eq "openvr_input" }
        )
        if ($OpenVrInputAssets.Count -ne 1) {
            throw "Deployment journal does not contain exactly one OpenVR input asset."
        }
        $ExpectedInputManifest = @($OpenVrInputAssets[0].stagedManifest)
        if (-not (Test-CojvrDirectoryMatchesManifest $OpenVrInputTemporary $ExpectedInputManifest)) {
            throw "Temporary OpenVR input deployment failed manifest verification."
        }
        Move-Item -LiteralPath $OpenVrInputTemporary -Destination $OpenVrInputDestination
        Invoke-CojvrDeploymentCheckpoint "stage_openvr_input_published"
        if (-not (Test-CojvrDirectoryMatchesManifest $OpenVrInputDestination $ExpectedInputManifest)) {
            throw "Installed OpenVR input deployment failed manifest verification."
        }
    }
    if ($IsCameraIntegration) {
        if ($HadOriginalCameraControl) {
            Move-Item -LiteralPath $CameraControl -Destination $CameraControlBackup
            Invoke-CojvrDeploymentCheckpoint "stage_camera_control_backup_created"
        }
        Install-CojvrVerifiedBytes `
            $CameraControlBytes $CameraControl $CameraControlTemporary $CameraControlStagedHash `
            "stage_camera_control_published"
    }
    if ((Get-CojvrFileSha256 $Executable) -ne $StagedExecutableHash) {
        throw "CoJ.exe changed during staging; refusing to publish candidate provenance."
    }
    if ($null -ne $NeuralCandidate) {
        Install-CojvrNeuralCandidate $GameDirectory $RunDirectory $RunId $NeuralCandidate $NeuralConfigAsset
    }
    @{
        schemaVersion = 2
        executableManaged = $LargeAddressAware.IsPresent
        originalExecutableSha256 = $ActualHash
        stagedExecutableSha256 = $StagedExecutableHash
        hadOriginalD3D9 = $HadOriginal
        originalProxySha256 = ($JournalAssets | Where-Object role -eq "proxy").originalSha256
        runId = $RunId
        diagnosticMode = $DiagnosticMode
        buildManifestId = [string]$BuildManifest.manifestId
        buildManifestSha256 = (Get-FileHash -LiteralPath $BuildManifestPath -Algorithm SHA256).Hash.ToUpperInvariant()
        stagedProxySha256 = (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash.ToUpperInvariant()
        cameraControlManaged = $IsCameraIntegration
        hadOriginalCameraControl = $HadOriginalCameraControl
        originalCameraControlSha256 = ($JournalAssets | Where-Object role -eq "camera_control").originalSha256
        openVrRuntimeManaged = $IsOpenVrIntegration
        hadOriginalOpenVr = $HadOriginalOpenVr
        originalOpenVrSha256 = ($JournalAssets | Where-Object role -eq "openvr_runtime").originalSha256
        stagedOpenVrSha256 = if ($IsOpenVrIntegration) {
            (Get-FileHash -LiteralPath $OpenVrDestination -Algorithm SHA256).Hash.ToUpperInvariant()
        } else { $null }
        openVrInputManaged = $IsNativeStereo
        codeArchiveManaged = $IsNativeStereo
        reloadWaitProbeInstalled = $ReloadWaitProbe.IsPresent
        manualReloadInstalled = $ManualReload.IsPresent
        schofieldMotion = $SchofieldMotion.IsPresent
        winchesterReceiver = $WinchesterReceiver.IsPresent
        renderResourceProbeEnabled = $RenderResourceProbe.IsPresent
        dynamiteMotion = $DynamiteMotion.IsPresent
        revolverFlourish = $RevolverFlourish.IsPresent
        sampledSceneDepthEnabled = $SampledSceneDepth.IsPresent
        sampledTemporalSequenceEnabled = $TemporalSequence.IsPresent
        frameLumaProbeEnabled = $FrameLumaProbe.IsPresent
        independentEyeResolution = $IndependentEyeResolution
        neuralConfigAsset = $NeuralConfigAsset
        neuralCandidate = if ($null -ne $NeuralCandidate) { $NeuralCandidate.evidence } else { $null }
        playerArchiveManaged = [bool]$ManagePlayerArchive
        originalPlayerSha256 = if ($ManagePlayerArchive) { $OriginalPlayerHash } else { $null }
        stagedPlayerSha256 = if ($ManagePlayerArchive) { $PatchedPlayerHash } else { $null }
        originalCodeSha256 = if ($IsNativeStereo) { $OriginalCodeHash } else { $null }
        stagedCodeSha256 = if ($IsNativeStereo) { $PatchedCodeHash } else { $null }
        hadOriginalOpenVrInput = $HadOriginalOpenVrInput
        originalOpenVrInputManifest = @($OriginalInputManifest)
        stagedOpenVrInputManifest = $StagedOpenVrInputManifest
        stagedOpenVrActionManifestSha256 = if ($IsNativeStereo) {
            (Get-FileHash -LiteralPath (Join-Path $OpenVrInputDestination "actions.json") -Algorithm SHA256).Hash.ToUpperInvariant()
        } else { $null }
        stagedOpenVrSenseBindingSha256 = if ($IsNativeStereo) {
            (Get-FileHash -LiteralPath (Join-Path $OpenVrInputDestination "bindings\psvr2_sense.json") -Algorithm SHA256).Hash.ToUpperInvariant()
        } else { $null }
    } | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $State -Encoding UTF8
    Invoke-CojvrDeploymentCheckpoint "stage_state_written"

    $Deployment = @(
        [ordered]@{
            role = "proxy"
            destination = "d3d9.dll"
            sha256 = (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash.ToUpperInvariant()
        }
    )
    if ($LargeAddressAware) {
        $Deployment += [ordered]@{
            role = "game_executable"; destination = "CoJ.exe"
            sha256 = (Get-CojvrFileSha256 $Executable); originalSha256 = $ActualHash
        }
    }
    if ($IsOpenVrIntegration) {
        $Deployment += [ordered]@{
            role = "openvr_runtime"
            destination = "openvr_api.dll"
            sha256 = (Get-FileHash -LiteralPath $OpenVrDestination -Algorithm SHA256).Hash.ToUpperInvariant()
        }
    }
    if ($IsNativeStereo) {
        $Deployment += [ordered]@{
            role = "game_weapon_consumers"; destination = "code.pak"; sha256 = $PatchedCodeHash
        }
        if ($ManagePlayerArchive) {
            $Deployment += [ordered]@{
                role = "game_player_geometry"; destination = "Data0.pak"; sha256 = $PatchedPlayerHash
            }
        }
        foreach ($File in $StagedOpenVrInputManifest.files) {
            $Role = if ($File.path -eq 'actions.json') { 'openvr_action_manifest' }
                elseif ($File.path -eq 'bindings/psvr2_sense.json') { 'openvr_binding_psvr2_sense' } else { 'openvr_binding' }
            $Deployment += [ordered]@{
                role = $Role; destination = 'cojvr_openvr_input/' + $File.path
                sha256 = Get-CojvrFileSha256 (Join-Path $OpenVrInputDestination $File.path)
            }
        }
    }

    $RequireBodyValidation = $IsNativeStereo -and $ValidationProfile -eq "full"
    if ($null -ne $NeuralConfigAsset) {
        $Deployment += [ordered]@{role='neural_config'; destination=$NeuralConfigAsset.destination; sha256=$NeuralConfigAsset.stagedSha256}
    }
    $RunManifest = [ordered]@{
        schemaVersion = 1
        manifestType = "cojvr-run"
        runId = $RunId
        createdUtc = [DateTime]::UtcNow.ToString("o")
        status = "staged"
        diagnosticMode = $DiagnosticMode
        buildManifestId = [string]$BuildManifest.manifestId
        buildManifestSha256 = (Get-FileHash -LiteralPath $BuildManifestPath -Algorithm SHA256).Hash.ToUpperInvariant()
        source = $BuildManifest.source
        neuralCandidate = if ($null -ne $NeuralCandidate) { $NeuralCandidate.evidence } else { $null }
        game = [ordered]@{
            executable = [ordered]@{
                fileName = "CoJ.exe"
                sha256 = (Get-CojvrFileSha256 $Executable)
                originalSha256 = $ActualHash
                largeAddressAware = $LargeAddressAware.IsPresent
                knownExactBuild = (Get-CojvrFileSha256 $Executable) -eq $StagedExecutableHash
            }
            engine = [ordered]@{
                fileName = "ChromeEngine3.dll"
                sha256 = $ChromeEngineHash
                knownInspectedBuild = $ChromeEngineHash -eq $ExpectedChromeEngineHash
            }
        }
        validation = [ordered]@{
            reloadWaitProbeInstalled = $ReloadWaitProbe.IsPresent
            manualReloadInstalled = $ManualReload.IsPresent
            schofieldMotion = $SchofieldMotion.IsPresent
            winchesterReceiver = $WinchesterReceiver.IsPresent
            renderResourceProbeEnabled = $RenderResourceProbe.IsPresent
            dynamiteMotion = $DynamiteMotion.IsPresent
            revolverFlourish = $RevolverFlourish.IsPresent
            sampledSceneDepthEnabled = $SampledSceneDepth.IsPresent
            sampledTemporalSequenceEnabled = $TemporalSequence.IsPresent
            frameLumaProbeEnabled = $FrameLumaProbe.IsPresent
            independentEyeResolution = $IndependentEyeResolution
            profile = if ($IsNativeStereo) { $ValidationProfile } else { "default" }
            requireInteractionRegression = $IsNativeStereo -and $InteractionRegression.IsPresent
            requireExactChromeEngine = $IsCameraIntegration
            requireOpenVrRuntimeState = $IsNativeStereo -and $ValidationProfile -ne "startup"
            requireOpenVrFocusCycle = $false
            # The full/body profile is intentionally isolated from the SteamVR
            # dashboard. Dashboard focus is a presentation/lifecycle gate and
            # has already been exercised independently; requiring it during a
            # body-composition run can make the scene non-interactive and
            # contaminate the IK evidence. Keep it on the performance profile.
            requireOpenVrDashboardCycle = $IsNativeStereo -and $ValidationProfile -eq "performance"
            requireProductionGpuSyncNone = $IsNativeStereo -and $ValidationProfile -ne "startup"
            requirePerformanceSummary = $IsNativeStereo -and $ValidationProfile -ne "startup"
            requireRepeatedPresentation = $IsNativeStereo -and $ValidationProfile -ne "startup"
            requireFlatTheaterUi = $IsNativeStereo -and $ValidationProfile -ne "transport" -and $ValidationProfile -ne "startup"
            requireExplicitPassthroughDisable = $IsNativeStereo -and $InteractionRegression.IsPresent
            requireSubtitleState = $IsNativeStereo -and $ValidationProfile -ne "transport" -and $ValidationProfile -ne "startup"
            requireRecenter = $IsNativeStereo -and $ValidationProfile -ne "transport" -and $ValidationProfile -ne "startup"
            requireHmdTracking = $IsNativeStereo -and $ValidationProfile -ne "startup"
            requireStereoGeometry = $IsNativeStereo -and $ValidationProfile -ne "transport" -and $ValidationProfile -ne "startup"
            requirePositional6Dof = $RequireBodyValidation
            requireBodyIk = $RequireBodyValidation
            handPresentation = if ($IndependentHands) { "independent_native_hands" } else { "native_arm_ik" }
            handRigidElements = if ($IndependentHands) { 20 } else { 0 }
            requireWeaponPoseAfterHand = [bool]$IndependentHands
            requireFireAfterMuzzle = $RequireBodyValidation
            requireGameplayInput = $RequireBodyValidation
        }
        deployment = @($Deployment)
    }
    $RunJson = $RunManifest | ConvertTo-Json -Depth 10
    [System.IO.File]::WriteAllText(
        $CurrentRun,
        $RunJson + [Environment]::NewLine,
        [System.Text.UTF8Encoding]::new($false))
    Invoke-CojvrDeploymentCheckpoint "stage_run_manifest_written"
    Copy-Item -LiteralPath $CurrentRun -Destination (Join-Path $RunDirectory "run-manifest.json") -Force
    Invoke-CojvrDeploymentCheckpoint "stage_evidence_manifest_written"
    Remove-Item -LiteralPath $TransactionJournal -Force
} catch {
    if (Test-Path -LiteralPath $CurrentRun) {
        Remove-Item -LiteralPath $CurrentRun -Force
    }
    if (Test-Path -LiteralPath $TransactionJournal -PathType Leaf) {
        [void](Complete-CojvrDeploymentRecovery $GameDirectory)
    }
    throw
} finally {
    if ($PatchedExecutableSource -and (Test-Path -LiteralPath $PatchedExecutableSource -PathType Leaf)) {
        Remove-Item -LiteralPath $PatchedExecutableSource -Force
    }
      if ($PatchedPlayerSource -and (Test-Path -LiteralPath $PatchedPlayerSource -PathType Leaf)) {
          Remove-Item -LiteralPath $PatchedPlayerSource -Force
      }
    if ($PatchedCodeSource -and (Test-Path -LiteralPath $PatchedCodeSource -PathType Leaf)) {
        Remove-Item -LiteralPath $PatchedCodeSource -Force
    }
}

if ($IsReadbackDiagnostic) {
    Write-Host "Staged CoJ VR classic-D3D9 readback diagnostic proxy."
} elseif ($IsOpenVrFlatDiagnostic) {
    Write-Host "Staged CoJ VR EndScene-driven OpenVR flat diagnostic proxy."
} elseif ($IsCameraProbe) {
    Write-Host "Staged exact-build ChromeEngine3 camera-control probe with D3D9 forwarding only."
} elseif ($IsHmdCamera) {
    Write-Host "Staged exact-build ChromeEngine3 HMD camera candidate with OpenVR pose input and D3D9 forwarding only."
} elseif ($IsNativeStereo) {
    Write-Host "Staged exact-build ChromeEngine3 native-stereo candidate with OpenVR pose/optics, PS VR2 Sense recenter and two engine view passes."
} elseif ($IsPoolProbe) {
    Write-Host "Staged exact-build classic D3D9 pool probe. Capture: '$PoolProbeLog'."
} else {
    Write-Host "Staged CoJ VR D3D9 forwarding proxy with Present/Reset observation hooks."
}
Write-Host "Build identity: $StagedExecutableHash"
Write-Host "Build manifest ID: $($BuildManifest.manifestId)"
Write-Host "Run ID: $RunId"
if (-not $IsCameraIntegration -and -not $IsPoolProbe -and $ChromeEngineHash -ne $ExpectedChromeEngineHash) {
    Write-Warning "ChromeEngine3.dll is missing or differs from the inspected baseline; its identity was recorded as '$ChromeEngineHash'."
}
if ($ValidationProfile -eq "startup") {
    Write-Host "Next: launch Call of Juarez manually, observe startup videos and the main menu, then exit normally."
} else {
    Write-Host "Next: launch Call of Juarez manually, load a save, confirm normal rendering, then exit normally."
}
if ($IsReadbackDiagnostic) {
    Write-Host "After exit run tools\verify_d3d9_readback_live_test.ps1 -GameDirectory '$GameDirectory'."
} elseif ($IsOpenVrFlatDiagnostic) {
    Write-Host "After exit run tools\verify_d3d9_openvr_flat_live_test.ps1 -GameDirectory '$GameDirectory'."
} elseif ($IsCameraProbe) {
    Write-Host "Control file: '$CameraControl'."
    Write-Host "While gameplay is visible, run tools\set_camera_probe_control.ps1 to apply FOV/yaw/pitch."
    Write-Host "Movement baseline: tools\set_movement_diagnostic.ps1 -GameDirectory '$GameDirectory' -Mode vanilla"
    Write-Host "After exit run tools\verify_camera_probe_live_test.ps1 -GameDirectory '$GameDirectory'."
} elseif ($IsHmdCamera) {
    Write-Host "Start SteamVR manually before launching the game so the OpenVR pose source can initialize."
    Write-Host "Control file: '$CameraControl'."
    Write-Host "While gameplay is visible, use tools\set_hmd_camera_control.ps1 to enable/recenter/disable tracking."
    Write-Host "After exit run tools\verify_hmd_camera_live_test.ps1 -GameDirectory '$GameDirectory'."
} elseif ($IsNativeStereo) {
    Write-Host "Start SteamVR manually before launching the game so the native-stereo runtime can initialize."
    Write-Host "Control file: '$CameraControl'."
    if ($ValidationProfile -ne "startup") {
        Write-Host "In-headset recenter: hold Create on the left PS VR2 Sense controller for 800 ms. A short tap requests Objectives on release."
        Write-Host "Terminal recenter remains available through tools\set_hmd_camera_control.ps1 as a diagnostic fallback."
        Write-Host "Movement phases: tools\set_movement_diagnostic.ps1 -GameDirectory '$GameDirectory' -Mode vr-full|vr-input-off|vr-readback-off|vr-single-eye"
    }
    Write-Host "After exit run tools\verify_native_stereo_live_test.ps1 -GameDirectory '$GameDirectory'."
} elseif ($IsPoolProbe) {
    Write-Host "After exit run tools\d3d9_pool_probe.ps1 finish -GameDirectory '$GameDirectory'."
} else {
    Write-Host "After exit run tools\verify_d3d9_live_test.ps1 -GameDirectory '$GameDirectory'."
}
