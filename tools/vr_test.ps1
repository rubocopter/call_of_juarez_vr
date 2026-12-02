param(
    [ValidateSet("prepare", "enable", "recenter", "disable", "body-enable", "body-disable", "status", "finish")]
    [string]$Action = "prepare",

    [string]$GameDirectory = "",

    [switch]$BodyIkAtStart,

    [switch]$StartupOnly,
    [switch]$TransportOnly,
    [switch]$InteractionRegression,

    [switch]$KeepVideoSettings,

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
    [switch]$PhysicalWalkPose,
    [string]$NeuralHostPath = '',
    [string]$NeuralRuntimeDirectory = '',
    [switch]$MenuPresentationCheck,
    [ValidateSet('off','2560x1440','2560x1920')]
    [string]$IndependentEyeResolution = 'off',
    [ValidateSet('preserve','2804x2860')]
    [string]$NativeResolution = 'preserve',
    [ValidateSet('Preserve','Auto','75%','100%','125%','150%','200%','Manual')]
    [string]$ResolutionProfile = 'Preserve',
    [object]$ResolutionWidth = 0,
    [object]$ResolutionHeight = 0,
    [switch]$ExperimentalResolutionProfile,
    [switch]$UseSavedResolutionProfile,
    [string]$ResolutionSettingsPath = '',
    [switch]$RevolverFlourish
)

$ErrorActionPreference = "Stop"
if ($RevolverFlourish -and ($Action -ne 'prepare' -or $StartupOnly -or -not $BodyIkAtStart)) {
    throw 'RevolverFlourish requires native stereo prepare with BodyIkAtStart.'
}
if ($TemporalSequence) {
    if ($Action -ne 'prepare') { throw 'TemporalSequence is a startup option for prepare.' }
    $SampledSceneDepth = [switch]$true
}
if ($HeadTrackedAudio) {
    throw 'HeadTrackedAudio is unavailable until a listener-only boundary is verified.'
}
if($TransportOnly -and ($Action -ne 'prepare' -or $StartupOnly)) {
    throw 'TransportOnly selects the short prepare validation scope and cannot combine with StartupOnly.'
}
if ($InteractionRegression -and ($Action -ne 'prepare' -or -not $BodyIkAtStart -or $StartupOnly -or $TransportOnly)) {
    throw 'InteractionRegression requires prepare with BodyIkAtStart and the full validation profile.'
}
if ($SampledSceneDepth -and $Action -ne 'prepare') {
    throw 'SampledSceneDepth is a startup option for prepare.'
}
if ($NeuralHostPath.Length -ne 0 -or $NeuralRuntimeDirectory.Length -ne 0) {
    if ($Action -ne 'prepare' -or [string]::IsNullOrWhiteSpace($NeuralHostPath) -or
        [string]::IsNullOrWhiteSpace($NeuralRuntimeDirectory)) {
        throw 'NeuralHostPath and NeuralRuntimeDirectory must be supplied together for prepare only.'
    }
}

$RepositoryRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot ".."))
if ($PhysicalWalkPose -and ($Action -ne 'prepare' -or -not $BodyIkAtStart -or
    $StartupOnly -or $TransportOnly -or $FrameLumaProbe -or $MenuPresentationCheck -or
    $IndependentEyeResolution -ne 'off')) {
    throw 'PhysicalWalkPose requires ordinary native stereo prepare with BodyIkAtStart.'
}
$PhysicalWalkProfile = Join-Path $RepositoryRoot 'work/physical-walk-local-v1.bin'
$PhysicalWalkTests = '^(vr_math|ui_cursor_jni|flat_menu_composition|frame_mailbox|player_mesh_split|body_adapter|camera_probe|independent_hand|vr_video_profile|native_resolution_analysis|render_resource_analysis|movement_diagnostic_tools|lower_body_profiles|lower_body_render_analysis|body_restore_pelvis|body_restore_arm|body_lower_render_probe|body_lower_restore|body_physical_walk_phase|body_physical_walk_pose|mounted_body_yaw|mounted_player_reference|mounted_trace_entry|revolver_flourish)$'
if ($PhysicalWalkPose -and -not (Test-Path -LiteralPath $PhysicalWalkProfile -PathType Leaf)) {
    throw "Missing local physical walk profile: $PhysicalWalkProfile"
}
$LocalStateDirectory = Join-Path $RepositoryRoot "work"
$LocalConfigPath = Join-Path $LocalStateDirectory "vr-test.json"
$VideoProfileStatePath = Join-Path $LocalStateDirectory "vr-video-profile.json"
$VideoProfileBackupPath = Join-Path $LocalStateDirectory "vr-video-profile.backup"
. (Join-Path $PSScriptRoot "coj_video_profile.ps1")
. (Join-Path $PSScriptRoot "coj_resolution_session.ps1")

function Get-CoJVideoSettingsPath {
    $Documents = [Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments)
    if ([string]::IsNullOrWhiteSpace($Documents)) {
        throw "The Windows Documents folder could not be resolved."
    }
    return Join-Path $Documents "call of juarez\out\Settings\Video.scr"
}

function Restore-VrVideoProfile {
    return Restore-CoJVrVideoProfile -StatePath $VideoProfileStatePath -BackupPath $VideoProfileBackupPath
}

function Apply-VrVideoProfile {
    param([ValidateSet('preserve','2804x2860')] [string]$NativeResolution = 'preserve',
          [object]$ExperimentalWidth=0,[object]$ExperimentalHeight=0)
    if (-not (Test-Path -LiteralPath $LocalStateDirectory -PathType Container)) {
        New-Item -ItemType Directory -Path $LocalStateDirectory -Force | Out-Null
    }
    return Apply-CoJVrVideoProfile -VideoPath (Get-CoJVideoSettingsPath) `
        -StatePath $VideoProfileStatePath -BackupPath $VideoProfileBackupPath -NativeResolution $NativeResolution `
        -ExperimentalWidth $ExperimentalWidth -ExperimentalHeight $ExperimentalHeight
}

function Invoke-VrResolutionObservation {
    $PreparationId='resolution-'+[guid]::NewGuid().ToString('N')
    $Helper=Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_openvr_resolution_query.exe'
    $Raw=& $Helper --preparation-id $PreparationId
    $ExitCode=$LASTEXITCODE
    if ($ExitCode -notin @(0,2)) {throw 'Resolution observation helper failed.'}
    try {$Record=ConvertFrom-CoJResolutionJson ($Raw -join "`n")} catch {throw 'Resolution helper did not return a valid observation.'}
    return [pscustomobject]@{PreparationId=$PreparationId;Record=$Record}
}

function Invoke-VrNativeResolutionLimits {
    param([int]$Width,[int]$Height)
    $Helper=Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_d3d9_resolution_limits.exe'
    $Raw=& $Helper --width $Width --height $Height
    $ExitCode=$LASTEXITCODE
    try {$Record=($Raw -join "`n") | ConvertFrom-Json} catch {throw 'Invalid native resolution limits report.'}
    if ($ExitCode -notin @(0,2) -or $Record.schemaVersion -ne 1 -or
        $Record.recordType -ne 'cojvr-native-resolution-limits' -or $Record.adapterIndex -ne 0 -or
        $Record.requestedWidth -ne $Width -or $Record.requestedHeight -ne $Height -or
        $Record.status -notin @('caps_compatible','incompatible','unavailable') -or
        (($ExitCode -eq 0) -ne ($Record.status -eq 'caps_compatible'))) {
        throw 'Native resolution limits report is inconsistent.'
    }
    return $Record
}

function Resolve-VrResolutionProfile {
    param([ValidateSet('Preserve','Auto','75%','100%','125%','150%','200%','Manual')][string]$Profile='Preserve',
          [object]$Width=0,[object]$Height=0,[switch]$Experimental)
    $Width=ConvertTo-CoJNativeDimension $Width
    $Height=ConvertTo-CoJNativeDimension $Height
    if ($Profile -eq 'Preserve') {
        if ($Width -or $Height -or $Experimental) {throw 'Explicit dimensions/experimental opt-in require a resolution profile.'}
        return [pscustomobject]@{Status='preserve';Width=0;Height=0;Experimental=$false;Profile=$Profile;Proposal=$null}
    }
    if (-not $Experimental) {throw 'Resolution profiles require ExperimentalResolutionProfile until release qualification is complete.'}
    $Resolver=Join-Path $RepositoryRoot 'tools/coj_resolution_profiles.py'
    if ($Profile -eq 'Manual') {
        $Raw=python $Resolver --profile Manual --width $Width --height $Height
    } else {
        if ($Width -or $Height) {throw 'Only Manual accepts explicit dimensions.'}
        $Observation=Invoke-VrResolutionObservation
        $Raw=$Observation.Record | ConvertTo-Json -Depth 6 -Compress |
            python $Resolver --profile $Profile --observation - --preparation-id $Observation.PreparationId
    }
    $ExitCode=$LASTEXITCODE
    try {$Proposal=ConvertFrom-CoJResolutionJson ($Raw -join "`n")} catch {throw 'Invalid resolution proposal report.'}
    if ($ExitCode -ne 0 -or $Proposal.status -eq 'rejected') {throw ('Resolution request rejected: '+($Proposal.errors -join '; '))}
    if ($Proposal.status -eq 'unavailable') {
        return [pscustomobject]@{Status='preserve_unavailable';Width=0;Height=0;Experimental=$false;Profile=$Profile;Proposal=$Proposal}
    }
    if ($Proposal.status -ne 'proposal_only' -or @($Proposal.candidateDimensions).Count -ne 2 -or $Proposal.applyAllowed) {
        throw 'Unexpected resolution proposal admission state.'
    }
    # This bounded trial checks only the native default adapter. DXGI and D3D9
    # ordinals are not an adapter-identity proof; multi-GPU remains unqualified.
    if ($Profile -ne 'Manual' -and $Observation.Record.adapterIndex -ne 0) {
        return [pscustomobject]@{Status='preserve_adapter_unqualified';Width=0;Height=0;
            Experimental=$false;Profile=$Profile;Proposal=$Proposal}
    }
    $Limits=Invoke-VrNativeResolutionLimits -Width $Proposal.candidateDimensions[0] -Height $Proposal.candidateDimensions[1]
    if ($Limits.status -ne 'caps_compatible') {
        return [pscustomobject]@{Status='preserve_incompatible';Width=0;Height=0;Experimental=$false;
            Profile=$Profile;Proposal=$Proposal;Limits=$Limits}
    }
    # Explicit controlled native-video trial, not public automatic admission.
    # Native allocation, x86 memory and actual raster quality remain physical gates.
    return [pscustomobject]@{Status='experimental_trial';Width=[int]$Proposal.candidateDimensions[0];
        Height=[int]$Proposal.candidateDimensions[1];Experimental=$true;Profile=$Profile;Proposal=$Proposal;Limits=$Limits}
}

function Write-LocalConfig([string]$ResolvedGameDirectory) {
    if (-not (Test-Path -LiteralPath $LocalStateDirectory -PathType Container)) {
        New-Item -ItemType Directory -Path $LocalStateDirectory -Force | Out-Null
    }
    $Config = [ordered]@{
        schemaVersion = 1
        gameDirectory = $ResolvedGameDirectory
    }
    [System.IO.File]::WriteAllText(
        $LocalConfigPath,
        ($Config | ConvertTo-Json) + [Environment]::NewLine,
        [System.Text.UTF8Encoding]::new($false))
}

function Resolve-GameDirectory {
    if (-not [string]::IsNullOrWhiteSpace($GameDirectory)) {
        $Resolved = [System.IO.Path]::GetFullPath($GameDirectory)
        Write-LocalConfig $Resolved
        return $Resolved
    }
    if (Test-Path -LiteralPath $LocalConfigPath -PathType Leaf) {
        $Config = Get-Content -LiteralPath $LocalConfigPath -Raw | ConvertFrom-Json
        if (-not [string]::IsNullOrWhiteSpace([string]$Config.gameDirectory)) {
            return [System.IO.Path]::GetFullPath([string]$Config.gameDirectory)
        }
    }
    throw "GameDirectory is required the first time. Example: pwsh -File tools\vr_test.ps1 prepare -GameDirectory 'C:\path\to\Call of Juarez'"
}

function Assert-GameClosed {
    if (Get-Process -Name CoJ -ErrorAction SilentlyContinue) {
        throw "Call of Juarez is running. Close it before preparing or finalizing a candidate."
    }
}

function Invoke-Checked([scriptblock]$Command, [string]$FailureMessage) {
    & $Command
    if ($LASTEXITCODE -ne 0) {
        throw $FailureMessage
    }
}

$ResolvedGameDirectory = Resolve-GameDirectory
$StageStatePath = Join-Path $ResolvedGameDirectory ".cojvr-d3d9-stage.json"
$CurrentRunPath = Join-Path $ResolvedGameDirectory ".cojvr-run.json"
$ControlPath = Join-Path $ResolvedGameDirectory "cojvr-camera-control.json"
$ExBridgeMarkerPath = Join-Path $ResolvedGameDirectory ".cojvr-d3d9-ex-bridge"

function Resolve-VrValidationProfile {
    param([switch]$BodyIkAtStart,[switch]$StartupOnly,[switch]$TransportOnly)
    if($StartupOnly -and $TransportOnly){throw 'StartupOnly and TransportOnly are distinct validation scopes.'}
    $ValidationProfile = if ($StartupOnly) { "startup" } elseif ($BodyIkAtStart) { "full" } else { "transport" }
    if($TransportOnly){return 'transport'}
    return $ValidationProfile
}

function Resolve-VrLargeAddressAware {
    param([switch]$BodyIkAtStart,[switch]$StartupOnly,
          [switch]$ExplicitChoice,[switch]$Requested)
    if ($ExplicitChoice) { return [bool]$Requested }
    # Match the established full gameplay recipe. A caller can still explicitly
    # request the original 2 GiB image for a controlled diagnostic candidate.
    return [bool]($BodyIkAtStart -and -not $StartupOnly)
}

function Resolve-VrResolutionCensus {
    param([string]$NativeResolution,[switch]$Requested,[switch]$TemporalSequence,
          [switch]$FrameLumaProbe,[switch]$MenuPresentationCheck)
    # The pinned native extent already has a qualified binding census. A
    # temporal run there selects the separate depth hooks for source capture.
    return [bool]($Requested -or (-not ($FrameLumaProbe -or $MenuPresentationCheck -or
        ($TemporalSequence -and $NativeResolution -eq '2804x2860'))))
}

function Enter-VrWorkflowLock([string]$Directory) {
    [void][IO.Directory]::CreateDirectory($Directory)
    try {
        return [IO.File]::Open((Join-Path $Directory 'vr-test.workflow.lock'),
            [IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    } catch [IO.IOException] {
        if(($_.Exception.HResult -band 0xffff) -in @(32,33)) {
            throw 'Another VR prepare/finish operation is running. Wait for it to finish before trying again.'
        }
        throw
    }
}

$WorkflowLease=$null
if($Action -in @('prepare','finish')) {$WorkflowLease=Enter-VrWorkflowLock $LocalStateDirectory}
try {
switch ($Action) {
    "prepare" {
        $LargeAddressAware = [switch](Resolve-VrLargeAddressAware `
            -BodyIkAtStart:$BodyIkAtStart -StartupOnly:$StartupOnly `
            -ExplicitChoice:($PSBoundParameters.ContainsKey('LargeAddressAware')) `
            -Requested:$LargeAddressAware)
        $MenuResolutionDefault=$BodyIkAtStart -and -not $StartupOnly -and $LargeAddressAware -and
            -not $KeepVideoSettings -and $IndependentEyeResolution -eq 'off' -and
            -not $UseSavedResolutionProfile -and -not $PSBoundParameters.ContainsKey('ResolutionProfile') -and
            $NativeResolution -eq 'preserve' -and -not $ResolutionWidth -and -not $ResolutionHeight -and
            -not $ExperimentalResolutionProfile
        if ($UseSavedResolutionProfile) {
            if ($PSBoundParameters.ContainsKey('ResolutionProfile') -or $ResolutionWidth -or $ResolutionHeight -or
                $ExperimentalResolutionProfile -or $NativeResolution -ne 'preserve') {
                throw 'Saved resolution selection cannot be combined with an explicit override.'
            }
            . (Join-Path $PSScriptRoot 'coj_resolution_settings.ps1')
            . (Join-Path $PSScriptRoot 'coj_resolution_session.ps1')
            if ([string]::IsNullOrWhiteSpace($ResolutionSettingsPath)) {$ResolutionSettingsPath=Get-CoJResolutionSettingsPath}
            $SavedResolution=Read-CoJResolutionSettings -Path $ResolutionSettingsPath
            $ResolutionProfile=$SavedResolution.profile
            $ResolutionWidth=$SavedResolution.width;$ResolutionHeight=$SavedResolution.height
            $ExperimentalResolutionProfile=[switch]($ResolutionProfile -ne 'Preserve')
        }
        Assert-GameClosed
        $ResolutionWidth=ConvertTo-CoJNativeDimension $ResolutionWidth
        $ResolutionHeight=ConvertTo-CoJNativeDimension $ResolutionHeight
        $ProfileRequested=$ResolutionProfile -ne 'Preserve'
        if (($ResolutionWidth -or $ResolutionHeight -or $ExperimentalResolutionProfile) -and -not $ProfileRequested) {
            throw 'Explicit dimensions/experimental opt-in require ResolutionProfile.'
        }
        if ($ProfileRequested -and ($NativeResolution -ne 'preserve' -or -not $ExperimentalResolutionProfile -or
                $KeepVideoSettings -or $StartupOnly -or -not $BodyIkAtStart -or -not $LargeAddressAware -or $IndependentEyeResolution -ne 'off')) {
            throw 'Experimental profiles require full LAA BodyIkAtStart, reversible video, bank off, and no legacy NativeResolution override.'
        }
        if ($ResolutionProfile -ne 'Manual' -and ($ResolutionWidth -or $ResolutionHeight)) {throw 'Only Manual accepts explicit dimensions.'}
        if ($MenuPresentationCheck -and $NativeResolution -ne '2804x2860' -and
                -not ($ResolutionProfile -eq 'Manual' -and $ResolutionWidth -eq 2804 -and $ResolutionHeight -eq 2860)) {
            throw 'MenuPresentationCheck requires the explicit 2804x2860 native trial.'
        }
        if ($NativeResolution -ne 'preserve' -or $ProfileRequested) {
            if ($KeepVideoSettings -or $StartupOnly -or -not $BodyIkAtStart -or -not $LargeAddressAware -or $IndependentEyeResolution -ne 'off') {
                throw 'NativeResolution requires full BodyIkAtStart, LargeAddressAware, video-profile restoration and independent resolution off.'
            }
            $RenderResourceProbe = [switch](Resolve-VrResolutionCensus -NativeResolution $NativeResolution `
                -Requested:$RenderResourceProbe -TemporalSequence:$TemporalSequence `
                -FrameLumaProbe:$FrameLumaProbe -MenuPresentationCheck:$MenuPresentationCheck)
        }
        if ($FrameLumaProbe -and ($StartupOnly -or -not $BodyIkAtStart -or $IndependentEyeResolution -ne 'off')) {
            throw 'FrameLumaProbe requires ordinary native stereo with BodyIkAtStart and independent resolution off.'
        }
        if ($IndependentEyeResolution -ne 'off' -and ($StartupOnly -or -not $BodyIkAtStart -or -not $LargeAddressAware)) {
            throw 'IndependentEyeResolution requires full BodyIkAtStart and LargeAddressAware.'
        }
        if ($RenderResourceProbe -and ($StartupOnly -or -not $BodyIkAtStart)) {
            throw "RenderResourceProbe requires the full BodyIkAtStart candidate."
        }
        if ($DynamiteMotion -and ($StartupOnly -or -not $BodyIkAtStart)) {
            throw 'DynamiteMotion requires the full BodyIkAtStart candidate.'
        }
        if ($SampledSceneDepth -and ($StartupOnly -or -not $BodyIkAtStart -or
            $IndependentEyeResolution -ne 'off' -or $RenderResourceProbe)) {
            throw 'SampledSceneDepth requires BodyIkAtStart and the ordinary native stereo path, without the separate resource census.'
        }
        if ($BodyIkAtStart -and $StartupOnly) {
            throw "StartupOnly and BodyIkAtStart cannot be combined."
        }
        if ($ReloadWaitProbe -and ($StartupOnly -or -not $BodyIkAtStart)) {
            throw "ReloadWaitProbe requires the full BodyIkAtStart gameplay candidate."
        }
        if ($ManualReload -and ($ReloadWaitProbe -or $StartupOnly -or -not $BodyIkAtStart)) {
            throw 'ManualReload requires full BodyIkAtStart and cannot combine with ReloadWaitProbe.'
        }
        if ($SchofieldMotion -and -not $ManualReload) {
            throw 'SchofieldMotion requires ManualReload.'
        }
        if ($WinchesterReceiver -and -not $ManualReload) {
            throw 'WinchesterReceiver requires ManualReload.'
        }
        if (Test-Path -LiteralPath $StageStatePath -PathType Leaf) {
            $Existing = Get-Content -LiteralPath $StageStatePath -Raw | ConvertFrom-Json
            throw "A candidate is already staged (run '$($Existing.runId)'). Run 'tools\vr_test.ps1 finish' after closing the game before preparing another one."
        }
        if (Test-Path -LiteralPath $VideoProfileStatePath -PathType Leaf) {
            [void](Restore-VrVideoProfile)
        }

        Push-Location $RepositoryRoot
        try {
            Invoke-Checked { cmake --preset win32-debug } "Win32 configure failed."
            if ($PhysicalWalkPose) {
                Invoke-Checked { cmake --build --preset release --target cojvr_d3d9_native_stereo_proxy cojvr_vr_math_test cojvr_ui_cursor_jni_test cojvr_flat_menu_composition_test cojvr_frame_mailbox_test cojvr_body_adapter_test cojvr_camera_probe_test cojvr_independent_hand_test cojvr_body_restore_ownership_test cojvr_revolver_flourish_test } "Physical walk candidate build failed."
                Invoke-Checked { ctest --preset release -R $PhysicalWalkTests } "Physical walk host tests failed."
                Invoke-Checked { & (Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_body_restore_ownership_test.exe') physical_walk_pose $PhysicalWalkProfile } "Local physical walk profile verification failed."
            } elseif ($MenuPresentationCheck -or $FrameLumaProbe) {
                Invoke-Checked { cmake --build --preset release --target cojvr_d3d9_native_stereo_proxy cojvr_vr_math_test cojvr_ui_cursor_jni_test cojvr_flat_menu_composition_test cojvr_frame_mailbox_test cojvr_body_adapter_test cojvr_camera_probe_test cojvr_independent_hand_test } "Focused candidate build failed."
                Invoke-Checked { ctest --preset release -R '^(vr_math|ui_cursor_jni|flat_menu_composition|frame_mailbox|player_mesh_split|body_adapter|camera_probe|independent_hand|vr_video_profile|native_resolution_analysis|render_resource_analysis)$' } "Focused host tests failed."
                if ($FrameLumaProbe) {
                    Invoke-Checked { cmake --build --preset release --target cojvr_frame_luma_probe_test cojvr_camera_probe_test } "Luma probe build failed."
                    Invoke-Checked { ctest --preset release -R '^(frame_luma_probe|frame_luma_probe_ex|camera_probe|render_resource_controls|frame_luma_analysis)$' } "Luma probe host tests failed."
                }
            } else {
                Invoke-Checked { cmake --build --preset release } "Release build failed."
                Invoke-Checked { ctest --preset release } "Release host tests failed."
            }
            if ($ProfileRequested -or $MenuResolutionDefault) {
                Invoke-Checked { cmake --build --preset release --target cojvr_graphics_startup cojvr_openvr_resolution_query cojvr_d3d9_resolution_limits } "Resolution helper build failed."
                Invoke-Checked { ctest --preset release -R '^(resolution_profiles|resolution_profile_workflow|openvr_resolution_query_cli|d3d9_resolution_limits_cli)$' } "Resolution profile host tests failed."
            }
        } finally {
            Pop-Location
        }

        # Provenance must bind the exact artifact produced by the build/test tree
        # above. Do not stage a similarly named DLL from another build directory.
        if($MenuResolutionDefault) {
            $MenuProfile=& (Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_graphics_startup.exe')
            if($LASTEXITCODE -eq 0 -and @('Auto','75%','100%','125%','150%','200%') -ccontains [string]$MenuProfile) {
                $ResolutionProfile=[string]$MenuProfile
                $ExperimentalResolutionProfile=[switch]$true;$ProfileRequested=$true
                Write-Host "Native VR menu startup resolution: $ResolutionProfile (fresh headset query for automatic scales)."
            } else {Write-Warning 'Native graphics startup preferences unavailable; preserving native resolution.'}
        }
        $ProxyPath = Join-Path $RepositoryRoot "build\win32-debug\Release\d3d9_native_stereo.dll"
        $ManifestPath = Join-Path $RepositoryRoot "build\win32-debug\Release\d3d9_native_stereo.build-manifest.json"
        & (Join-Path $PSScriptRoot "new_build_manifest.ps1") `
            -RepositoryRoot $RepositoryRoot `
            -Configuration Release `
            -DiagnosticMode d3d9_native_stereo `
            -ProxyPath $ProxyPath `
            -OutputPath $ManifestPath `
            -AllowDirty
        if ($LASTEXITCODE -ne 0) { throw "Build-manifest generation failed." }

        $ResolutionDecision=if ($UseSavedResolutionProfile) {
            Resolve-CoJLaunchResolution -Settings $SavedResolution -PythonExecutable 'python' `
                -ResolverPath (Join-Path $PSScriptRoot 'coj_resolution_profiles.py') `
                -QueryHelperPath (Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_openvr_resolution_query.exe') `
                -LimitsHelperPath (Join-Path $RepositoryRoot 'build/win32-debug/Release/cojvr_d3d9_resolution_limits.exe')
        } else {Resolve-VrResolutionProfile -Profile $ResolutionProfile -Width $ResolutionWidth -Height $ResolutionHeight -Experimental:$ExperimentalResolutionProfile}
        $ValidationProfile = Resolve-VrValidationProfile -BodyIkAtStart:$BodyIkAtStart -StartupOnly:$StartupOnly -TransportOnly:$TransportOnly
        try {
            & (Join-Path $PSScriptRoot "stage_d3d9_proxy.ps1") `
                -GameDirectory $ResolvedGameDirectory `
                -ProxyPath $ProxyPath `
                -BuildManifestPath $ManifestPath `
                -ValidationProfile $ValidationProfile `
                -InteractionRegression:$InteractionRegression `
                -IndependentHands:$BodyIkAtStart `
                -LargeAddressAware:$LargeAddressAware `
                -ExperimentalGog:$ExperimentalGog `
                -ReloadWaitProbe:$ReloadWaitProbe -ManualReload:$ManualReload -SchofieldMotion:$SchofieldMotion -WinchesterReceiver:$WinchesterReceiver -RenderResourceProbe:$RenderResourceProbe -FrameLumaProbe:$FrameLumaProbe -SampledSceneDepth:$SampledSceneDepth -TemporalSequence:$TemporalSequence `
                -DynamiteMotion:$DynamiteMotion -RevolverFlourish:$RevolverFlourish `
                -IndependentEyeResolution $IndependentEyeResolution `
                -NeuralHostPath $NeuralHostPath -NeuralRuntimeDirectory $NeuralRuntimeDirectory
            if ($LASTEXITCODE -ne 0) { throw "Native-stereo staging failed." }

            & (Join-Path $PSScriptRoot "set_hmd_camera_control.ps1") `
                -GameDirectory $ResolvedGameDirectory `
                -Mode $(if ($StartupOnly) { "disable" } else { "enable" })

            if ($BodyIkAtStart) {
                & (Join-Path $PSScriptRoot "set_hmd_camera_control.ps1") `
                    -GameDirectory $ResolvedGameDirectory `
                    -Mode body-enable
            }

            if ($PhysicalWalkPose) {
                & (Join-Path $PSScriptRoot 'set_movement_diagnostic.ps1') `
                    -GameDirectory $ResolvedGameDirectory -Mode vr-physical-walk-pose `
                    -PhysicalWalkProfile $PhysicalWalkProfile
                $WalkRun = Get-Content -LiteralPath $CurrentRunPath -Raw | ConvertFrom-Json
                $WalkRun.validation | Add-Member -NotePropertyName operatorScope -NotePropertyValue 'physical_walk_pose' -Force
                $WalkRun.validation | Add-Member -NotePropertyName hostTestScope -NotePropertyValue $PhysicalWalkTests -Force
                $WalkRun.validation | Add-Member -NotePropertyName physicalWalkProfileSha256 -NotePropertyValue (Get-FileHash -LiteralPath $PhysicalWalkProfile -Algorithm SHA256).Hash -Force
                [System.IO.File]::WriteAllText($CurrentRunPath, ($WalkRun | ConvertTo-Json -Depth 10) + [Environment]::NewLine, [System.Text.UTF8Encoding]::new($false))
            }

            $VideoProfile = $null
            if (-not $KeepVideoSettings) {
                if ($ResolutionDecision.Experimental -and $ResolutionProfile -ne 'Manual') {
                    $ObservationAge=([DateTimeOffset]::UtcNow-[DateTimeOffset]::Parse(
                        $ResolutionDecision.Proposal.observation.observedUtc,[Globalization.CultureInfo]::InvariantCulture)).TotalSeconds
                    if ($ObservationAge -lt 0 -or $ObservationAge -gt 120) {throw 'Resolution observation expired before video apply; prepare a fresh session.'}
                }
                $VideoProfile = Apply-VrVideoProfile -NativeResolution $NativeResolution `
                    -ExperimentalWidth $ResolutionDecision.Width -ExperimentalHeight $ResolutionDecision.Height
                $RunForProfile = Get-Content -LiteralPath $CurrentRunPath -Raw | ConvertFrom-Json
                if ($MenuPresentationCheck) {
                    $RunForProfile.validation | Add-Member -NotePropertyName operatorScope -NotePropertyValue 'main_menu_presentation' -Force
                    $RunForProfile.validation | Add-Member -NotePropertyName hostTestScope -NotePropertyValue 'vr_math,ui_cursor_jni,flat_menu_composition,frame_mailbox,player_mesh_split,body_adapter,camera_probe,independent_hand,vr_video_profile,native_resolution_analysis,render_resource_analysis' -Force
                }
                $RunForProfile.validation | Add-Member -NotePropertyName videoProfile -NotePropertyValue ([ordered]@{
                    resolution = $VideoProfile.resolution
                    nativeResolution = $VideoProfile.nativeResolution
                    originalResolution = $VideoProfile.originalResolution
                    windowed = $VideoProfile.windowed
                    fsaa = $VideoProfile.fsaa
                    originalSha256 = $VideoProfile.originalSha256
                    appliedSha256 = $VideoProfile.appliedSha256
                    resolutionProfile = $ResolutionProfile
                    experimentalResolution = $ResolutionDecision.Experimental
                    resolutionDecision = $ResolutionDecision
                }) -Force
                [System.IO.File]::WriteAllText(
                    $CurrentRunPath,
                    ($RunForProfile | ConvertTo-Json -Depth 10) + [Environment]::NewLine,
                    [System.Text.UTF8Encoding]::new($false))
            }

            # Native stereo owns its D3D9Ex-primary shared-texture transport and
            # a classic CreateDevice fallback internally. Remove the obsolete
            # marker so the generic proxy cannot alter the factory policy.
            if (Test-Path -LiteralPath $ExBridgeMarkerPath -PathType Leaf) {
                Remove-Item -LiteralPath $ExBridgeMarkerPath -Force
            }
            Write-Host "D3D9 transport: integrated D3D9Ex shared-texture primary (classic creation fallback)"
        } catch {
            $PrepareError = $_.Exception.Message
            try { [void](Restore-VrVideoProfile) } catch { $PrepareError += " Video profile rollback failed: $($_.Exception.Message)" }
            if (Test-Path -LiteralPath $StageStatePath -PathType Leaf) {
                try {
                    & (Join-Path $PSScriptRoot "unstage_d3d9_proxy.ps1") -GameDirectory $ResolvedGameDirectory
                } catch {
                    $PrepareError += " Candidate rollback failed: $($_.Exception.Message)"
                }
            }
            throw $PrepareError
        }

        $Run = Get-Content -LiteralPath $CurrentRunPath -Raw | ConvertFrom-Json
        Write-Host ""
        Write-Host "Native-stereo VR test candidate ready."
        Write-Host "Run ID: $($Run.runId)"
        if ($null -ne $Run.neuralCandidate) {
            Write-Host 'Neural developer capability ready: use the separate Neural Off/On selector in Options > Game; actual status/count appears there. Default Off; stage height 384.'
            Write-Host 'External helper/model/forwarder SHA-256 identities are recorded in this run; finish restores the previous Neural config.'
        }
        if ($ProfileRequested) {
            Write-Host "Startup resolution profile: $ResolutionProfile; decision=$($ResolutionDecision.Status); actual requested native size=$($VideoProfile.resolution)."
            Write-Host 'Experimental application is separate from release qualification; native memory, per-eye raster size and headset performance remain unqualified at new dimensions.'
        }
        if ($FrameLumaProbe) {
            Write-Host 'White-flash diagnostic: fixed 16x16 samples of each native eye and desktop before Present; no image correction, effect edits or resolution transitions.'
            Write-Host 'Start manually, play in one gameplay area and note any visible flash. Close normally and run finish.'
            Write-Host 'Pixel sampling/readback perturbs timing; this run diagnoses content, not performance acceptance.'
            break
        }
        if ($PhysicalWalkPose) {
            Write-Host 'Physical walking pose candidate ready with focused host validation. Start SteamVR and CoJ manually.'
            Write-Host 'Walk forward, backward and sideways, stop, reverse, then use the stick and crouch. Close normally and run finish.'
        }
        if ($MenuPresentationCheck) {
            Write-Host 'Focused menu presentation candidate: native 2804x2860; independent bank off; original video restored by finish.'
            Write-Host 'Only the existing visible global MenuMain receives the aspect-preserving reference rectangle; output allocations remain source-owned.'
            Write-Host 'Start SteamVR/game manually. Check main menu size, ray/hover/L2/R2 selection and mouse priority; enter gameplay; open/close pause; return to main menu.'
            Write-Host 'No campaign segment or naturally unavailable cinematic is required. New menu comfort/navigation remain unvalidated until this check.'
            Write-Host 'Report the exercised menu behavior separately from the routine telemetry verdict.'
            Write-Host 'Close normally, then run: pwsh -File tools/vr_test.ps1 finish'
            break
        }
        Write-Host "Validation profile: $ValidationProfile"
        Write-Host "Tracking/stereo: $(if ($StartupOnly) { 'disabled for startup diagnosis' } else { 'enabled; first valid HMD pose becomes the base orientation' })."
        Write-Host "Read-only render resource probe: $($RenderResourceProbe.IsPresent). Diagnostic overhead excludes performance qualification."
        if ($SampledSceneDepth) {
            if ($TemporalSequence) {
                Write-Host 'Temporal source preview enabled. Two bursts of four adjacent frame attempts retain per-eye native optics, depth and final color.'
            } else {
                Write-Host 'Bounded scene color/depth, final native eye color and worker copy audit enabled. Visor output stays native.'
            }
            if ($TransportOnly) {
                Write-Host 'Start SteamVR and CoJ manually. Play normally in a single gameplay area for 25 to 30 seconds so the bounded audit can capture both eyes.'
                Write-Host 'In the same session, take one desktop capture, then use zoom and open/resume pause. If convenient, try one ordinary manual reload.'
                Write-Host 'Close the game normally, then run pwsh -File tools/vr_test.ps1 finish.'
                break
            }
        }
        Write-Host "Independent eye prototype: $IndependentEyeResolution (startup only; desktop dimensions preserved; unsupported context falls back to native theater)."
        Write-Host "Body IK at game start: $($BodyIkAtStart.IsPresent.ToString().ToLowerInvariant())"
        Write-Host "LargeAddressAware executable: $($LargeAddressAware.IsPresent.ToString().ToLowerInvariant()) (original restored by finish)"
        Write-Host "Bounded reload wait/zero-transfer probe: $($ReloadWaitProbe.IsPresent.ToString().ToLowerInvariant()) (gesture route; Square remains native)"
        Write-Host "Persistent manual reload candidate: $($ManualReload.IsPresent.ToString().ToLowerInvariant()) (Square opens/closes; free trigger inserts one native round)"
        Write-Host "VR video profile: $(if ($KeepVideoSettings) { 'unchanged' } else { "$($VideoProfile.resolution), FSAA 0, native override=$NativeResolution (restored by finish)" })"
        Write-Host "Start SteamVR manually, then launch Call of Juarez normally."
        Write-Host "Consolidated remaining headset checks: docs/VALIDATION.md#pending-headset-checks. Development work: docs/ROADMAP.md#development-backlog. Use naturally available scenes; no separate session is requested for each item."
        Write-Host "Preserve scoped operator acceptance of continuous body following, ordinary menus/native options, the correct physical duel gesture, earlier unit reload, cinematic recovery and the established local resolution. New candidates do not make those features untested again."
        Write-Host "Scripted interaction regression checks: $($InteractionRegression.IsPresent). Routine verification covers the exercised runtime and restoration."
        Write-Host "Menu pointer: point without L1/R1; same-hand L2/R2 selects and chooses that ray. Mouse motion/drag gets temporary priority. Cross accepts; Circle goes back."
        Write-Host "Gameplay: Options pauses, Cross jumps, Square reloads, Circle toggles alternate fire, L1 performs Action, R1 kicks on foot / holds gallop mounted, L3 toggles crouch and R3 toggles Focus. The sole default table is docs/research/COJ_PC_CONTROLS_AND_HUD.md#default-sense-controls."
        if ($ManualReload) {
            Write-Host "Manual reload source candidate: exact revolvers, Winchester/Scope/Henry1863/Volcanic, Remington/SawOff, Derringer and Lemant use an empty support hand. Schofield base/A/B also support optional chest loading while dual-wielding with Schofield motion enabled. Fresh Square prepares; wait for MANUAL_LOAD, pick up with the free trigger at waist, carry to the provisional grip zone and release. Units load once; indexed weapons retain the pickup index/reserve; Schofield loads its shown bundle once. Native per-unit body replay must finish before another unit. Square or armed trigger closes early; release before firing/regripping. Optional Weapon Guides mark the current provisional target for every admitted manual profile, including Schofield/Henry; no precise mechanical mouth is claimed. Henry is right-owned only. Base Schofield and ordinary Winchester have scoped functional acceptance; new visual/motion variants and other families remain physically pending. Integrated acceptance: docs/VALIDATION.md#persistent-manual-reload-candidate."
            Write-Host "Combined candidate batch: inspect finger-derived cartridge axis, native-confirmed thumb gesture, soft held-zone cue then stronger accepted-insertion cue, drop/close/fire, held-input recovery and L1 interaction. New changes are host-tested only; compositor still has no hand/scene occlusion. Ordered batch: docs/VALIDATION.md#consolidated-candidate-batch--host-tested-awaiting-runtime-and-visor. Depth diagnostics collect automatically during pickups; no separate physical probe is needed."
        } else {
            Write-Host "Motion reload: with one eligible pistol and the other hand empty, hold the free trigger at waist level, carry it to the pistol and release near the grip. Experimental exact-profile cartridge pacing requests one native round; after the native reload interval, another cartridge appears in the support hand for a fresh trigger press/release near the gun. Square remains available. Legacy paced continuation has bounded live evidence; native animation still owns its hands. Persistent manual reload requires -ManualReload. See docs/VALIDATION.md#cartridge-paced-reload-acceptance."
        }
        if ($SchofieldMotion) {
            Write-Host "Schofield base/A/B motion candidate. With one gun, open with Square and load at the chest or from the hip. With two Schofields, Square selects the nearer revolver, including a full cylinder for unloading. Tilt back to eject spent cases and eligible live rounds, then load at the chest. Close with a down-forward wrist gesture or Square. Rear cylinder live/spent markers and ejection visuals need headset checks. Empty triggers click once per fresh press."
        }
        if ($RevolverFlourish) {
            Write-Host 'Revolver flourish on Sense: rest your thumb on Circle (right) or Square (left) without clicking. With a supported revolver drawn and idle, briefly settle the wrist, then flick up or down for one turn in that direction. Settle again to repeat. A click keeps the normal button action.'
        }
        if ($DynamiteMotion) {
            Write-Host "Dynamite motion is enabled. With the stick in the right hand and the other hand empty, start in front, draw back, briefly pause and swing forward. The normal trigger is also available."
        }
        if ($WinchesterReceiver) {
            Write-Host 'Winchester receiver candidate: release the support grip and press Square. Pick up one round at the hip, bring its tip near the side loading port and release at the green guide. After the native loading animation, pick up another round or press Square to close early. The final cartridge closes natively.'
        }
        Write-Host "Drawer/container Action: point the left Sense at the handle/usable part and press L1. A small cyan hand-directed reference appears only while L1 is held; head gaze no longer selects the object. Native reach/permissions remain. Lost left-hand tracking requires release before another Action. The reference is not proof that a target is usable."
        Write-Host "Death/mission failure: corrected visor visibility has operator acceptance. Circle requests native Back/Escape. Native retry/held-control recovery remains pending; successive manual loading has scoped acceptance."
        Write-Host "Hold Triangle for the equipment wheel: highlight with right stick, release Triangle to confirm once, release in center to cancel. Center right stick after closing before smooth turning resumes. In a prepared duel, freshly lower the right hand toward the hip with the stick centered, then pull the stick down to draw. Physically raise the hand before stick-up raises the weapon; stick-only input is insufficient. Left/right aims; native timing and triggers remain authoritative. Correct draw/raise and rejection of exercised incorrect positions are accepted; unreported native early timing and retry recovery remain pending. Create tap opens Objectives on release; an 800 ms hold recenters once."
        Write-Host "Physical bow: left hand holds/aims. Bring the right hand to the string, freshly hold R2 to grab, retract the right arm and release R2 to shoot once. L2 is not required. Returning toward the bow or moving off-axis relaxes tension without dropping the held string; a short/slack release must not fire. Latest operator feedback is substantially improved; sustained consistency, mesh/arrow/reticle agreement, vibration and interruption recovery remain separate checks."
        Write-Host "Basic virtual holsters (host-tested, physical fit pending): on foot outside duels, fresh R1 at the right hip toggles its pistol; L1 at the left hip toggles its pistol; R1 above/behind the right shoulder toggles the rifle; L1 above/behind the left shoulder toggles the bow. Release between attempts. Optional colored guides default off in native VR comfort settings; check reach, alignment and On/Off there. Judge the new wheel styling during ordinary selection. No visible holstered mesh is required. The claimed grip suppresses Action/Kick until release; elsewhere L1/R1 retain their normal functions. Native inventory/permissions and hand transitions remain authoritative."
        Write-Host "Two-hand rifle support (Remington and scoped Winchester grasp accepted where exercised; Winchester/SawOff fit pending): enable native VR weapon guides to locate the idle rifle's L1 marker. Cyan locates contact, green admits a fresh released-hand press, grey requests release; the marker hides on attachment. Hold L1 for support and fire with R2; release L1 to detach. Square cancels support; the manual option prepares the shared loading gesture, otherwise native automatic reload remains. Freshly regrip after closing. R3 uses the accepted large scoped reticle. Its inverse horizontal head response remains rejected; the source correction freezes HMD-driven actor yaw while scoped and needs physical confirmation. Ordinary Winchester R2/fire and side-port unit transfers have scoped headset acceptance; shot-tail deferred opening, scoped receiver replay and exact cartridge contact remain physically pending. Preserve accepted grasps without repeating them solely for confirmation."
        Write-Host "Sense tutorial: Cross dismisses a blocking hint; release, then Circle requests Z/alternate fire in gameplay. R3 is Focus/zoom. Ray concentration needs both pistols holstered and native readiness/cooldown: with both drawn, Triangle + right wheel sector/release hides right pistol; center, Triangle + left/release hides left pistol. Let both animations finish, then freshly press L2/R2. Down/Hands is fists, not empty hands."
        Write-Host "VR labels follow startup Game.ini Locale En/Es; unknown settings use English. Native copied text keeps its own localization. Blocking native tutorial images still contain PC keys. Source UTF-8 and UTF-16 accent preservation are host-tested; wording and visor fit join the combined session."
        Write-Host "Gameplay HUD: native text and visible cached wrist data include health/ammo, posture/shadow and optional concentration/countdown/horse indicators. Concentration state glyphs and paired horse health/fatigue meters are host-tested; check them only when naturally available in the combined session. Fatigue is not remaining stamina. Full native graphical HUD capture remains pending."
        if ($StartupOnly) {
            Write-Host "Startup-only run: confirm videos and the main menu appear, then close normally. Native stereo/GPU transport are outside this profile; controller menu usability needs operator observations."
        } elseif ($BodyIkAtStart) {
            Write-Host "Body/full-profile run: follow the pending headset checklist for the available scenes. Ordinary menu pointer/selection and continuous body following already have scoped acceptance."
            if ($InteractionRegression) {
                Write-Host "Directed checks: use trigger selection, Cross and Circle in menus, skip an intro, use Options and exercise the native loading continuation with trigger release."
                Write-Host "Hold Create 800 ms to recenter, move and tilt the head, walk, physically crouch and fire with a tracked weapon."
            }
            Write-Host "Body IK is already enabled, so no Alt+Tab or terminal toggle is required while the game is running."
            Write-Host "Keep the accepted locomotion baseline and Steam recording off; finish retains GPU transport, frame-age, cadence and producer/consumer wait telemetry."
            Write-Host "Independent native hands retain torso and legs at native proportions. Physical crouch, ordinary firing and body following retain their scoped acceptance. Physical-walk overlay enabled: $($PhysicalWalkPose.IsPresent). Physical-turn animation is planned."
            if ($ManualReload) {
                Write-Host "In an admitted manual session, verify both hands/weapon follow the controllers through preparation, waiting and coherent closing, with connected arms still hidden. Exercised loading-port visibility is accepted; precise cartridge contact and broader interruption recovery remain unproven. Unsupported native animations retain their existing presentation."
            }
        } else {
            Write-Host "Transport-profile run: load a save and play normally."
            Write-Host "Body IK stays off. Exercise slow head turns in both directions and report any discontinuity in native body/weapon following; continuous on-foot body following already has scoped acceptance."
            Write-Host "Reach native-stereo gameplay, confirm depth and stable slow/fast head turns, and quit normally."
            Write-Host "Body IK remains disabled. Do not judge tracked avatar arms or weapon alignment from this profile. Finish through a normal game quit."
            Write-Host "The acceptance target is stable tracking/stereo with producer cadence following the configured HMD refresh and zero classic-D3D9 fallback/readback."
            Write-Host "Check configured HMD refresh, producer target, rendered pair rate and presenter submission rate separately; the desktop monitor is not the VR cadence target."
        }
        Write-Host "Diagnostic fallback: pwsh -File tools\vr_test.ps1 recenter"
        if ($InteractionRegression) {
            Write-Host "If switching windows is stable, disable before closing to satisfy the live passthrough gate: pwsh -File tools\vr_test.ps1 disable"
            Write-Host "If Alt+Tab stalls/crashes CoJ, do not switch windows just for this command; close normally and finish will preserve the partial evidence and report the missing gate."
        }
        Write-Host "After closing the game: pwsh -File tools\vr_test.ps1 finish"
        break
    }

    { $_ -in @("enable", "recenter", "disable", "body-enable", "body-disable") } {
        & (Join-Path $PSScriptRoot "set_hmd_camera_control.ps1") `
            -GameDirectory $ResolvedGameDirectory `
            -Mode $Action
        break
    }

    "status" {
        $GameRunning = [bool](Get-Process -Name CoJ -ErrorAction SilentlyContinue)
        Write-Host "Game directory: $ResolvedGameDirectory"
        Write-Host "Call of Juarez running: $($GameRunning.ToString().ToLowerInvariant())"
        if (-not (Test-Path -LiteralPath $StageStatePath -PathType Leaf)) {
            Write-Host "Staging: none"
            break
        }
        $Stage = Get-Content -LiteralPath $StageStatePath -Raw | ConvertFrom-Json
        Write-Host "Staging: $($Stage.diagnosticMode)"
        Write-Host "Run ID: $($Stage.runId)"
        if (Test-Path -LiteralPath $ControlPath -PathType Leaf) {
            $Control = Get-Content -LiteralPath $ControlPath -Raw | ConvertFrom-Json
            Write-Host "Tracking enabled: $([bool]$Control.trackingEnabled)"
            Write-Host "Body IK enabled: $([bool]$Control.bodyIkEnabled)"
            Write-Host "Recenter requested: $([bool]$Control.recenter)"
            if ($null -ne $Control.PSObject.Properties['movementTraceEnabled']) {
                Write-Host "Movement trace: $([bool]$Control.movementTraceEnabled) ($([string]$Control.movementTracePhase))"
                Write-Host "VR gameplay input: $([bool]$Control.vrGameplayInputEnabled)"
                Write-Host "Capture/readback: $([bool]$Control.captureReadbackEnabled)"
                Write-Host "Second eye render: $([bool]$Control.secondEyeRenderEnabled)"
            }
        }
        if (Test-Path -LiteralPath $VideoProfileStatePath -PathType Leaf) {
            $VideoState = Get-Content -LiteralPath $VideoProfileStatePath -Raw | ConvertFrom-Json
            Write-Host "VR video profile: $($VideoState.resolution), FSAA $($VideoState.fsaa)"
        } else {
            Write-Host "VR video profile: inactive"
        }
        break
    }

    "finish" {
        Assert-GameClosed
        $DeploymentJournal = Join-Path $ResolvedGameDirectory ".cojvr-deployment-transaction.json"
        $PendingDeployment = Test-Path -LiteralPath $DeploymentJournal -PathType Leaf
        $RestorationPending = $false
        if ($PendingDeployment) {
            $PendingJournal = Get-Content -LiteralPath $DeploymentJournal -Raw | ConvertFrom-Json
            $RestorationPending = [string]$PendingJournal.operation -eq 'unstage'
        }
        if ($RestorationPending -or -not (Test-Path -LiteralPath $StageStatePath -PathType Leaf)) {
            $PendingVideo = Test-Path -LiteralPath $VideoProfileStatePath -PathType Leaf
            if (-not $PendingDeployment -and -not $PendingVideo) {
                throw "No staged VR test candidate or pending recovery was found."
            }
            # Unstage can fail before removing stage state, after retiring live
            # inputs. Retry only restoration; preserve the original verdict/ZIP
            # instead of verifying or collecting partially restored files.
            $RecoveryErrors = @()
            if ($PendingDeployment) {
                try {
                    $RecoveryJournal = Get-Content -LiteralPath $DeploymentJournal -Raw | ConvertFrom-Json
                    if ([string]$RecoveryJournal.operation -notin @('stage', 'unstage') -or
                        @($RecoveryJournal.assets).Count -eq 0 -or
                        @($RecoveryJournal.assets | Where-Object {
                            $_.role -eq 'proxy' -and $_.kind -eq 'file' -and $_.destination -eq 'd3d9.dll'
                        }).Count -ne 1) {
                        throw "Deployment recovery journal has an invalid operation or incomplete asset inventory."
                    }
                    & (Join-Path $PSScriptRoot "unstage_d3d9_proxy.ps1") -GameDirectory $ResolvedGameDirectory
                } catch { $RecoveryErrors += "Deployment recovery failed: $($_.Exception.Message)" }
            }
            try { [void](Restore-VrVideoProfile) } catch {
                $RecoveryErrors += "Video settings recovery failed: $($_.Exception.Message)"
            }
            if ($RecoveryErrors.Count) { throw ($RecoveryErrors -join ' ') }
            Write-Host "Pending VR restoration completed. No live validation was performed during recovery."
            break
        }

        $VerificationError = $null
        try {
            & (Join-Path $PSScriptRoot "verify_native_stereo_live_test.ps1") `
                -GameDirectory $ResolvedGameDirectory
        } catch {
            $VerificationError = $_.Exception.Message
            Write-Warning "Native-stereo verifier failed: $VerificationError"
        }

        $SummaryError = $null
        try {
            & (Join-Path $PSScriptRoot "summarize_native_stereo_run.ps1") `
                -GameDirectory $ResolvedGameDirectory
            & (Join-Path $PSScriptRoot "summarize_movement_diagnostic.ps1") `
                -GameDirectory $ResolvedGameDirectory
        } catch {
            $SummaryError = $_.Exception.Message
            Write-Warning "Native-stereo summary failed: $SummaryError"
        }

        $CollectionError = $null
        try {
            & (Join-Path $PSScriptRoot "collect_run_evidence.ps1") `
                -GameDirectory $ResolvedGameDirectory
        } catch {
            $CollectionError = $_.Exception.Message
            Write-Warning "Evidence collection failed: $CollectionError"
        }

        $UnstageError = $null
        try {
            & (Join-Path $PSScriptRoot "unstage_d3d9_proxy.ps1") `
                -GameDirectory $ResolvedGameDirectory
        } catch {
            $UnstageError = $_.Exception.Message
            Write-Warning "Candidate restore failed: $UnstageError"
        }

        # Remove D3D9Ex bridge marker file
        if (Test-Path -LiteralPath $ExBridgeMarkerPath -PathType Leaf) {
            Remove-Item -LiteralPath $ExBridgeMarkerPath -Force -ErrorAction SilentlyContinue
        }

        $VideoRestoreError = $null
        try {
            [void](Restore-VrVideoProfile)
        } catch {
            $VideoRestoreError = $_.Exception.Message
            Write-Warning "Video settings restore failed: $VideoRestoreError"
        }

        $SummaryPath = Join-Path $ResolvedGameDirectory "cojvr-native-stereo-summary.json"
        if (Test-Path -LiteralPath $SummaryPath -PathType Leaf) {
            Remove-Item -LiteralPath $SummaryPath -Force
        }
        $MovementSummaryPath = Join-Path $ResolvedGameDirectory "cojvr-movement-summary.json"
        if (Test-Path -LiteralPath $MovementSummaryPath -PathType Leaf) {
            Remove-Item -LiteralPath $MovementSummaryPath -Force
        }

        if ($CollectionError) {
            throw "Candidate was unstaged, but evidence collection failed: $CollectionError"
        }
        if ($UnstageError) {
            throw "Evidence was processed, but the staged candidate could not be restored: $UnstageError"
        }
        if ($VideoRestoreError) {
            throw "Candidate staging was restored, but Video.scr could not be restored: $VideoRestoreError"
        }
        if ($SummaryError) {
            throw "Candidate evidence was collected and the game directory was restored, but the performance/state summary failed: $SummaryError"
        }
        if ($VerificationError) {
            throw "Candidate evidence was collected and the game directory was restored, but the live verifier failed: $VerificationError"
        }
        Write-Host "VR test finalized: evidence verified/collected and staging restored."
        break
    }
}
} finally {if($WorkflowLease){$WorkflowLease.Dispose()}}
