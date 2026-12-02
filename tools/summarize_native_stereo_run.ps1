param(
    [Parameter(Mandatory = $true)]
    [string]$GameDirectory,

    [string]$OutputPath = ""
)

$ErrorActionPreference = "Stop"
$InvariantCulture = [System.Globalization.CultureInfo]::InvariantCulture

function Get-NumericValues(
    [string[]]$Lines,
    [string]$LinePattern,
    [string]$Field) {
    $Values = [System.Collections.Generic.List[double]]::new()
    $FieldPattern = "(?:^|[ ;])" + [Regex]::Escape($Field) + "=([-+0-9.eE]+)"
    foreach ($Line in $Lines) {
        if ($Line -notmatch $LinePattern) { continue }
        $Match = [regex]::Match($Line, $FieldPattern)
        if (-not $Match.Success) { continue }
        $Value = 0.0
        if ([double]::TryParse(
                $Match.Groups[1].Value,
                [System.Globalization.NumberStyles]::Float,
                $InvariantCulture,
                [ref]$Value) -and [double]::IsFinite($Value)) {
            $Values.Add($Value)
        }
    }
    return @($Values)
}

function Get-Stats([double[]]$Values) {
    if ($null -eq $Values -or $Values.Count -eq 0) { return $null }
    $Sorted = @($Values | Sort-Object)
    $Sum = 0.0
    foreach ($Value in $Sorted) { $Sum += $Value }
    $P50Index = [Math]::Floor(($Sorted.Count - 1) * 0.50)
    $P95Index = [Math]::Floor(($Sorted.Count - 1) * 0.95)
    $P99Index = [Math]::Floor(($Sorted.Count - 1) * 0.99)
    return [ordered]@{
        count = $Sorted.Count
        min = [Math]::Round($Sorted[0], 3)
        average = [Math]::Round($Sum / $Sorted.Count, 3)
        p50 = [Math]::Round($Sorted[$P50Index], 3)
        p95 = [Math]::Round($Sorted[$P95Index], 3)
        p99 = [Math]::Round($Sorted[$P99Index], 3)
        max = [Math]::Round($Sorted[-1], 3)
    }
}

function Get-IntegerField([string]$Line, [string]$Field) {
    if ([string]::IsNullOrWhiteSpace($Line)) { return $null }
    $Match = [regex]::Match(
        $Line,
        "(?:^|[ ;])" + [Regex]::Escape($Field) + "=([0-9]+)(?:[ ;]|$)")
    if (-not $Match.Success) { return $null }
    $Value = [uint64]0
    if (-not [uint64]::TryParse($Match.Groups[1].Value, [ref]$Value)) { return $null }
    return $Value
}

function Get-SubmissionFrameAges([string[]]$Lines) {
    $NewAges = [System.Collections.Generic.List[double]]::new()
    $RepeatedAges = [System.Collections.Generic.List[double]]::new()
    $Pending = $null
    foreach ($Line in $Lines) {
        if ($Line.StartsWith('native_stereo_presenter_timing:')) {
            # A new timing record supersedes an unmatched sample. The pose log
            # follows on the same presenter thread, with the same source IDs.
            $Pending = $null
            if (-not $Line.StartsWith('native_stereo_presenter_timing: status=ok ') -or
                $Line -notmatch '(?:^|[ ;])presentation_mode=native_stereo(?:;|$)' -or
                $Line -notmatch '(?:^|[ ;])content=(new|repeated)(?:;|$)') { continue }
            $Content = $Matches[1]
            $Submit = Get-IntegerField $Line 'submit_sequence'
            $Capture = Get-IntegerField $Line 'capture_sequence'
            $Pose = Get-IntegerField $Line 'render_pose_sequence'
            if ($null -eq $Submit -or $Submit -eq 0 -or
                $null -eq $Capture -or $Capture -eq 0 -or
                $null -eq $Pose -or $Pose -eq 0) { continue }
            $Pending = @{ capture = $Capture; pose = $Pose; content = $Content }
            continue
        }
        if (-not $Line.StartsWith('native_stereo_pose_telemetry:') -or $null -eq $Pending) {
            continue
        }
        $Sample = $Pending
        $Pending = $null
        if (-not $Line.StartsWith('native_stereo_pose_telemetry: status=ok;') -or
            $Line -notmatch '(?:^|[ ;])presentation_mode=native_stereo(?:;|$)' -or
            $Line -notmatch '(?:^|[ ;])capture_time_valid=true(?:;|$)' -or
            (Get-IntegerField $Line 'frame_sequence') -ne $Sample.capture -or
            (Get-IntegerField $Line 'render_pose_sequence') -ne $Sample.pose) { continue }
        $AgeMatch = [regex]::Match($Line, '(?:^|[ ;])pose_age_ms=([-+0-9.eE]+)(?:[ ;]|$)')
        if (-not $AgeMatch.Success) { continue }
        $Age = 0.0
        if (-not [double]::TryParse($AgeMatch.Groups[1].Value,
                [System.Globalization.NumberStyles]::Float,
                $InvariantCulture, [ref]$Age) -or
            -not [double]::IsFinite($Age) -or $Age -lt 0) { continue }
        if ($Sample.content -eq 'new') { $NewAges.Add($Age) }
        else { $RepeatedAges.Add($Age) }
    }
    return @{ new = $NewAges.ToArray(); repeated = $RepeatedAges.ToArray() }
}

function Get-CadenceIndex($Fields, [string]$Name) {
    $Value = [uint64]0
    if ($Fields[$Name] -cmatch '^[0-9]+$' -and [uint64]::TryParse($Fields[$Name], [ref]$Value) -and $Value -gt 0) {
        return $Value
    }
    return $null
}

function Get-SampledCadence([string[]]$Lines, [string]$RunId, [string]$BuildId) {
    # Submission indices are sampled, successful application submissions. A
    # missing index is missing evidence, not an observed dropped display frame.
    $Result = [ordered]@{
        runtimeInterval = 'invalid'
        nativeNewSamples = 0
        nativeRepeatedSamples = 0
        theaterSamples = 0
        rejectedSamples = 0
        unobservedSubmissionIndices = [decimal]0
        sequenceRestarts = 0
        duplicateSubmissionIndices = 0
        identityDiscontinuities = 0
        longestObservedRepeatStreak = 0
        contiguousFreshPairIntervals = $null
        compositorTiming = $null
    }
    $Start = -1
    $End = $Lines.Count
    $ExpectedStart = '^run_start: run_id=' + [regex]::Escape($RunId) +
        ' build_manifest_id=' + [regex]::Escape($BuildId) + ' pid=[1-9][0-9]*$'
    for ($i = 0; $i -lt $Lines.Count; $i++) {
        if ($Lines[$i].StartsWith('run_start:')) {
            if ($Start -ge 0 -or $End -ne $Lines.Count -or $Lines[$i] -cnotmatch $ExpectedStart) { return $Result }
            $Start = $i
        } elseif ($Lines[$i].StartsWith('run_end:')) {
            if ($Start -lt 0 -or $End -ne $Lines.Count -or $Lines[$i] -cne "run_end: run_id=$RunId") { return $Result }
            $End = $i
        }
    }
    if ($Start -lt 0) { return $Result }
    $Result.runtimeInterval = if ($End -eq $Lines.Count) { 'incomplete' } else { 'complete' }
    $Intervals = [System.Collections.Generic.List[double]]::new()
    $PreviousIndex = $null
    $PreviousNative = $null
    $PreviousFresh = $null
    $RepeatStreak = 0
    for ($i = $Start + 1; $i -lt $End; $i++) {
        $Line = $Lines[$i]
        if (-not $Line.StartsWith('native_stereo_presenter_timing:')) { continue }
        $Fields = @{}
        $WellFormed = $Line.StartsWith('native_stereo_presenter_timing: status=ok ')
        if ($WellFormed) {
            foreach ($Pair in $Line.Substring('native_stereo_presenter_timing: status=ok '.Length).Split(';')) {
                $Parts = $Pair.Split('=', 2)
                if ($Parts.Count -ne 2 -or $Fields.ContainsKey($Parts[0])) { $WellFormed = $false; break }
                $Fields[$Parts[0]] = $Parts[1]
            }
        }
        $Sequence = if ($WellFormed) { Get-CadenceIndex $Fields 'submit_sequence' } else { $null }
        $Contiguous = $null -ne $Sequence -and $Sequence -gt 0 -and
            $null -ne $PreviousIndex -and ([decimal]$Sequence - [decimal]$PreviousIndex) -eq 1
        if ($null -ne $Sequence -and $Sequence -gt 0 -and $null -ne $PreviousIndex) {
            $Delta = [decimal]$Sequence - [decimal]$PreviousIndex
            if ($Delta -gt 1) { $Result.unobservedSubmissionIndices += $Delta - 1 }
            elseif ($Delta -lt 0) { $Result.sequenceRestarts++ }
            elseif ($Delta -eq 0) { $Result.duplicateSubmissionIndices++ }
        }
        $PreviousIndex = if ($null -ne $Sequence -and $Sequence -gt 0) { $Sequence } else { $null }
        if (-not $Contiguous) {
            $PreviousNative = $null
            $PreviousFresh = $null
            $RepeatStreak = 0
        }
        $Capture = Get-CadenceIndex $Fields 'capture_sequence'
        $Pose = Get-CadenceIndex $Fields 'render_pose_sequence'
        $Native = $Fields.presentation_mode -ceq 'native_stereo' -and
            $Fields.pose_mode -ceq 'explicit_render_pose'
        $Theater = $Fields.presentation_mode -ceq 'flat_theater' -and
            $Fields.pose_mode -ceq 'flat_theater_anchor'
        if (-not $WellFormed -or $null -eq $PreviousIndex -or
            $null -eq $Capture -or $Capture -eq 0 -or $null -eq $Pose -or $Pose -eq 0 -or
            $Fields.left_result -cne '0' -or $Fields.right_result -cne '0' -or
            $Fields.content -cnotin @('new', 'repeated') -or (-not $Native -and -not $Theater)) {
            $Result.rejectedSamples++
            $PreviousNative = $null
            $PreviousFresh = $null
            $RepeatStreak = 0
            continue
        }
        if ($Theater) {
            $Result.theaterSamples++
            $PreviousNative = $null
            $PreviousFresh = $null
            $RepeatStreak = 0
            continue
        }
        $Repeated = $Fields.content -ceq 'repeated'
        if ($Repeated) { $Result.nativeRepeatedSamples++ } else { $Result.nativeNewSamples++ }
        if ($null -ne $PreviousNative) {
            $SameSource = $Capture -eq $PreviousNative.capture -and $Pose -eq $PreviousNative.pose
            $FreshSource = $Capture -gt $PreviousNative.capture -and $Pose -ge $PreviousNative.pose
            if (($Repeated -and -not $SameSource) -or (-not $Repeated -and -not $FreshSource)) {
                $Result.identityDiscontinuities++
                $PreviousFresh = $null
                $RepeatStreak = 0
            }
        }
        if ($Repeated) {
            $RepeatStreak++
            $Result.longestObservedRepeatStreak = [Math]::Max($Result.longestObservedRepeatStreak, $RepeatStreak)
        } else {
            if ($null -ne $PreviousFresh) { $Intervals.Add([double]([decimal]$Sequence - [decimal]$PreviousFresh)) }
            $PreviousFresh = $Sequence
            $RepeatStreak = 0
        }
        $PreviousNative = @{ capture = $Capture; pose = $Pose }
    }
    $Result.contiguousFreshPairIntervals = Get-Stats ($Intervals.ToArray())
    return $Result
}

function Get-VectorMagnitudes(
    [string[]]$Lines,
    [string]$LinePattern,
    [string]$Field) {
    $Values = [System.Collections.Generic.List[double]]::new()
    $VectorPattern = [Regex]::Escape($Field) +
        "=\(([-+0-9.eE]+),([-+0-9.eE]+),([-+0-9.eE]+)\)"
    foreach ($Line in $Lines) {
        if ($Line -notmatch $LinePattern -or $Line -notmatch "head_position_valid=true") { continue }
        $Match = [regex]::Match($Line, $VectorPattern)
        if (-not $Match.Success) { continue }
        $Components = @(1..3 | ForEach-Object {
            [double]::Parse($Match.Groups[$_].Value, $InvariantCulture)
        })
        $Magnitude = [Math]::Sqrt(
            $Components[0] * $Components[0] +
            $Components[1] * $Components[1] +
            $Components[2] * $Components[2])
        if ([double]::IsFinite($Magnitude)) { $Values.Add($Magnitude) }
    }
    return @($Values)
}

$GameDirectory = [System.IO.Path]::GetFullPath($GameDirectory)
$Provenance = & (Join-Path $PSScriptRoot "get_run_provenance.ps1") `
    -GameDirectory $GameDirectory `
    -ExpectedDiagnosticMode "d3d9_native_stereo"
$RunId = [string]$Provenance.RunId
$Lines = @($Provenance.Lines)

$RuntimeStateLines = @($Lines | Where-Object { $_ -match "^openvr_runtime_state:" })
$PresentingObserved = [bool]($RuntimeStateLines -match ";presenting=true;")
$TrackingObserved = [bool]($RuntimeStateLines -match ";tracking_valid=true;")
$FocusCycleObserved = $false
$ActiveIndex = -1
$LostIndex = -1
for ($Index = 0; $Index -lt $RuntimeStateLines.Count; ++$Index) {
    $Line = $RuntimeStateLines[$Index]
    if ($ActiveIndex -lt 0 -and
        $Line -match ";focused=true;tracking_valid=true;presenting=true;") {
        $ActiveIndex = $Index
        continue
    }
    if ($ActiveIndex -ge 0 -and $LostIndex -lt 0 -and
        $Line -match ";focused=false;") {
        $LostIndex = $Index
        continue
    }
    if ($LostIndex -ge 0 -and
        $Line -match ";focused=true;tracking_valid=true;") {
        $FocusCycleObserved = $true
        break
    }
}

$DashboardCycleObserved = $false
$DashboardOpened = $false
foreach ($Line in $Lines) {
    if (-not $DashboardOpened -and
        $Line -match "^openvr_scene_state: phase=dashboard_opened;.*dashboard_visible=true") {
        $DashboardOpened = $true
        continue
    }
    if ($DashboardOpened -and
        $Line -match "^openvr_scene_state: phase=dashboard_closed;.*dashboard_visible=false") {
        $DashboardCycleObserved = $true
        break
    }
}
$ShutdownCompleteObserved = [bool](
    ($RuntimeStateLines -match ";lifecycle=shutdown_complete;") -or
    ($Lines -match "^native_stereo_presenter_stop: shutdown_complete=true"))

$TransportLine = @($Lines | Where-Object {
    $_ -match "^native_stereo_transport_summary:"
} | Select-Object -Last 1)
$TransportText = if ($TransportLine.Count -gt 0) { [string]$TransportLine[0] } else { "" }
$GpuTransportLine = @($Lines | Where-Object {
    $_ -match "^native_stereo_gpu_transport_summary:"
} | Select-Object -Last 1)
$GpuTransportText = if ($GpuTransportLine.Count -gt 0) {
    [string]$GpuTransportLine[0]
} else {
    ""
}
# Sampled successful submission source ages, not estimated headset latency.
$SubmissionFrameAges = Get-SubmissionFrameAges $Lines

$Report = [ordered]@{
    schemaVersion = 2
    manifestType = "cojvr-native-stereo-summary"
    runId = $RunId
    buildManifestId = [string]$Provenance.BuildManifestId
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    displayTiming = [ordered]@{
        configuredRefreshHz = @(Get-NumericValues $Lines '^openvr_display_timing:' 'refresh_hz' | Select-Object -Unique)
        producerTargetHz = @(Get-NumericValues $Lines '^native_stereo_render_pacing:' 'target_hz' | Select-Object -Unique)
    }
    sampledCadence = Get-SampledCadence $Lines $RunId ([string]$Provenance.BuildManifestId)
    metricsMs = [ordered]@{
        renderPacing = Get-Stats (Get-NumericValues $Lines '^native_stereo_render_pacing_timing:' 'pacing_wait_ms')
        gpuCopyQueue = Get-Stats (Get-NumericValues $Lines "^native_stereo_capture_timing: status=ok" "gpu_copy_queue_ms")
        fencePoll = Get-Stats (Get-NumericValues $Lines "^native_stereo_producer_timing: status=published" "fence_poll_ms")
        deferredReadback = Get-Stats (Get-NumericValues $Lines "^native_stereo_producer_timing: status=published" "deferred_readback_ms")
        cpuCopy = Get-Stats (Get-NumericValues $Lines "^native_stereo_producer_timing: status=published" "cpu_copy_ms")
        producerCollect = Get-Stats (Get-NumericValues $Lines "^native_stereo_producer_timing: status=published" "producer_collect_ms")
        producerWait = Get-Stats (Get-NumericValues $Lines "^native_stereo_producer_timing: status=published" "producer_wait_ms")
        diagnosticHash = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "hash_ms")
        d3d11Upload = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "upload_ms")
        sharedOpen = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "shared_open_ms")
        consumerGpuCopyQueue = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "consumer_gpu_copy_queue_ms")
        consumerWait = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "consumer_wait_ms")
        frameAge = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_frame: status=new" "frame_age_ms")
        newSubmissionFrameAge = Get-Stats $SubmissionFrameAges.new
        repeatedSubmissionFrameAge = Get-Stats $SubmissionFrameAges.repeated
        waitPose = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_timing: status=ok" "wait_pose_ms")
        submit = Get-Stats (Get-NumericValues $Lines "^native_stereo_presenter_timing: status=ok" "submit_ms")
    }
    motion = [ordered]@{
        headTranslationMetres = Get-Stats (Get-VectorMagnitudes `
            $Lines "camera_probe_event: event=camera_hmd_orientation_applied result=ok" `
            "relative_head_position")
    }
    transport = [ordered]@{
        framesFenced = Get-IntegerField $TransportText "frames_fenced"
        framesCollected = Get-IntegerField $TransportText "frames_collected"
        captureRingDrops = Get-IntegerField $TransportText "capture_ring_drops"
        captureQueryNotReady = Get-IntegerField $TransportText "capture_query_not_ready"
        captureQueryFlushes = Get-IntegerField $TransportText "capture_query_flushes"
        sharedFramesPublished = Get-IntegerField $TransportText "shared_frames_published"
        cpuFallbackFrames = Get-IntegerField $TransportText "cpu_fallback_frames"
        fallbackActivations = Get-IntegerField $TransportText "fallback_activations"
        consumerReleases = Get-IntegerField $TransportText "consumer_releases"
        captureRingDepth = Get-IntegerField $TransportText "capture_ring_depth"
        captureRingDepthPeak = Get-IntegerField $TransportText "capture_ring_depth_peak"
        mailboxPublished = Get-IntegerField $TransportText "mailbox_published"
        mailboxReplaced = Get-IntegerField $TransportText "mailbox_replaced"
        framesUploaded = Get-IntegerField $TransportText "frames_uploaded"
        newSubmissions = Get-IntegerField $TransportText "new_submissions"
        repeatSubmissions = Get-IntegerField $TransportText "repeat_submissions"
        sharedFramesCopied = Get-IntegerField $TransportText "shared_frames_copied"
        sharedResourcesOpened = Get-IntegerField $TransportText "shared_resources_opened"
        sharedCopyFencesCompleted = Get-IntegerField $TransportText "shared_copy_fences_completed"
        sharedPendingCopyFences = Get-IntegerField $TransportText "shared_pending_copy_fences"
        sharedPendingCopyFencesPeak = Get-IntegerField $TransportText "shared_pending_copy_fences_peak"
        sharedOpenFailures = Get-IntegerField $TransportText "shared_open_failures"
        sharedCopyFailures = Get-IntegerField $TransportText "shared_copy_failures"
        submitFailures = Get-IntegerField $TransportText "submit_failures"
        copyFencePollPending = Get-IntegerField $GpuTransportText "copy_fence_poll_pending"
        abandonedOnShutdown = Get-IntegerField $GpuTransportText "abandoned_on_shutdown"
        recoveryQueriesStarted = Get-IntegerField $GpuTransportText "recovery_queries_started"
        recoveriesCompleted = Get-IntegerField $GpuTransportText "recoveries_completed"
        recoveryFailures = Get-IntegerField $GpuTransportText "recovery_failures"
        recoveryPollPending = Get-IntegerField $GpuTransportText "recovery_poll_pending"
        identityRejections = Get-IntegerField $GpuTransportText "identity_rejections"
        transitionDeferrals = Get-IntegerField $GpuTransportText "transition_deferrals"
    }
    runtime = [ordered]@{
        stateSamples = $RuntimeStateLines.Count
        trackingValidObserved = $TrackingObserved
        presentingObserved = $PresentingObserved
        focusCycleObserved = $FocusCycleObserved
        dashboardCycleObserved = $DashboardCycleObserved
        shutdownCompleteObserved = $ShutdownCompleteObserved
    }
}

if ([string]$Provenance.Run.validation.videoProfile.nativeResolution -eq '2804x2860' -or
    [bool]$Provenance.Run.validation.videoProfile.experimentalResolution) {
    $RequestedExtent=[string]$Provenance.Run.validation.videoProfile.resolution
    $ResolutionJson = & python (Join-Path $PSScriptRoot 'analyze_coj_native_resolution.py') `
        (Join-Path $GameDirectory 'cojvr.log') --expected $RequestedExtent
    if ($LASTEXITCODE -ne 0) { throw 'Native-resolution analyzer failed to execute.' }
    $ResolutionEvidence = ($ResolutionJson -join "`n") | ConvertFrom-Json
    if ($ResolutionEvidence.runId -and ($ResolutionEvidence.runId -cne $RunId -or
        $ResolutionEvidence.buildManifestId -ine $Provenance.Run.buildManifestId)) {
        throw 'Native-resolution evidence does not match the current run/build.'
    }
    $Report.renderResolution = $ResolutionEvidence
    Write-Host "Native resolution evidence: $($ResolutionEvidence.status); requested=$RequestedExtent; headsetValidated=false."
}

if ([string]::IsNullOrWhiteSpace($OutputPath)) {
    $OutputPath = Join-Path $GameDirectory "cojvr-native-stereo-summary.json"
}
$OutputPath = [System.IO.Path]::GetFullPath($OutputPath)
[System.IO.File]::WriteAllText(
    $OutputPath,
    ($Report | ConvertTo-Json -Depth 10) + [Environment]::NewLine,
    [System.Text.UTF8Encoding]::new($false))

Write-Host "Native-stereo performance/state summary: $OutputPath"
$Cadence = $Report.sampledCadence
Write-Host ("Sampled cadence ({0}): native new={1}, repeated={2}, theater={3}, rejected={4}, unobserved indices={5}" -f `
    $Cadence.runtimeInterval, $Cadence.nativeNewSamples, $Cadence.nativeRepeatedSamples, `
    $Cadence.theaterSamples, $Cadence.rejectedSamples, $Cadence.unobservedSubmissionIndices)
Write-Host ("Sampled cadence boundaries: restarts={0}, duplicates={1}, source discontinuities={2}, longest observed repeat streak={3}; compositor timing unavailable" -f `
    $Cadence.sequenceRestarts, $Cadence.duplicateSubmissionIndices, `
    $Cadence.identityDiscontinuities, $Cadence.longestObservedRepeatStreak)
if ($Report.displayTiming.configuredRefreshHz.Count -gt 0) {
    Write-Host "Configured HMD refresh observed: $($Report.displayTiming.configuredRefreshHz -join ', ') Hz"
    Write-Host "Producer cadence target: $($Report.displayTiming.producerTargetHz -join ', ') Hz"
}
foreach ($MetricName in @(
        "renderPacing", "deferredReadback", "cpuCopy", "producerCollect", "producerWait",
        "sharedOpen", "consumerGpuCopyQueue", "consumerWait", "frameAge",
        "newSubmissionFrameAge", "repeatedSubmissionFrameAge",
        "d3d11Upload", "waitPose", "submit")) {
    $Stats = $Report.metricsMs[$MetricName]
    if ($null -eq $Stats) { continue }
    Write-Host ("{0}: n={1} avg={2} ms p50={3} ms p95={4} ms p99={5} ms max={6} ms" -f `
        $MetricName, $Stats.count, $Stats.average, $Stats.p50, $Stats.p95, $Stats.p99, $Stats.max)
}
Write-Host "OpenVR focus cycle observed: $($FocusCycleObserved.ToString().ToLowerInvariant())"
Write-Host "SteamVR dashboard cycle observed: $($DashboardCycleObserved.ToString().ToLowerInvariant())"
Write-Host "OpenVR shutdown-complete state observed: $($Report.runtime.shutdownCompleteObserved.ToString().ToLowerInvariant())"
