param([string]$SourceDirectory = (Split-Path $PSScriptRoot -Parent))
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$Helper = Join-Path $SourceDirectory 'release/release_common.ps1'
if (-not (Test-Path -LiteralPath $Helper)) { throw 'Release package validation is not implemented.' }
. $Helper
$Root = Join-Path $SourceDirectory ('work/release-tests-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $Root -Force | Out-Null
function Assert-True($Value, $Message) { if (-not $Value) { throw $Message } }
function Assert-Rejects([scriptblock]$Operation, [string]$Message) {
    $Rejected = $false
    try { & $Operation | Out-Null } catch { $Rejected = $true }
    Assert-True $Rejected $Message
}
function New-Package {
    $Package = Join-Path $Root ([guid]::NewGuid().ToString('N') + ' paquete')
    New-Item -ItemType Directory -Path $Package | Out-Null
    $Names = @('cojvr.ps1','cojvr-gui.ps1','release_common.ps1','CoJ-VR.cmd',
        'payload/d3d9_native_stereo.dll','payload/openvr_api.dll',
        'payload/cojvr_openvr_input/actions.json','payload/cojvr_openvr_input/bindings/psvr2_sense.json',
        'dependencies/python/python.exe','dependencies/vc_redist.x86.exe',
        'tools/stage_d3d9_proxy.ps1','tools/unstage_d3d9_proxy.ps1',
        'tools/coj_executable_identity.ps1','tools/deployment_transaction.ps1','tools/coj_video_profile.ps1','tools/set_hmd_camera_control.ps1',
        'tools/coj_resolution_settings.ps1','tools/coj_resolution_session.ps1','tools/coj_resolution_profiles.py',
        'tools/cojvr_openvr_resolution_query.exe','tools/cojvr_d3d9_resolution_limits.exe','tools/openvr_api.dll')
    $Files = @(foreach ($Name in $Names) {
        $Path = Join-Path $Package $Name
        New-Item -ItemType Directory -Path (Split-Path $Path -Parent) -Force | Out-Null
        [IO.File]::WriteAllText($Path, 'fixture-' + $Name)
        @{path=$Name;sha256=(Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash;size=(Get-Item -LiteralPath $Path).Length}
    })
    $Roles = @{'payload/d3d9_native_stereo.dll'='proxy';'payload/openvr_api.dll'='openvr_runtime';
        'payload/cojvr_openvr_input/actions.json'='openvr_action_manifest';'payload/cojvr_openvr_input/bindings/psvr2_sense.json'='openvr_binding_psvr2_sense';
        'tools/cojvr_openvr_resolution_query.exe'='resolution_helper';'tools/cojvr_d3d9_resolution_limits.exe'='resolution_helper'}
    $Artifacts = @(foreach ($File in $Files) {
        if ($Roles.ContainsKey($File.path)) {
            @{role=$Roles[$File.path];fileName=$File.path.Substring($File.path.IndexOf('/')+1);sha256=$File.sha256;size=$File.size}
        }
    })
    $BuildName = 'payload/d3d9_native_stereo.build-manifest.json'
    $BuildPath = Join-Path $Package $BuildName
    $InputFiles = @(foreach ($Artifact in $Artifacts) {
        if ($Artifact.fileName.StartsWith('cojvr_openvr_input/')) {
            @{path=$Artifact.fileName.Substring('cojvr_openvr_input/'.Length);sha256=$Artifact.sha256}
        }
    })
    Write-CojvrPublicJson $BuildPath @{schemaVersion=1;manifestType='cojvr-build';manifestId=('b'*64);
        source=@{headCommit=('a'*40)};build=@{configuration='Release';platform='Win32';diagnosticMode='d3d9_native_stereo'};
        artifacts=$Artifacts;openVrInputManifest=@{schemaVersion=1;files=$InputFiles}}
    $Files += @{path=$BuildName;sha256=(Get-FileHash -LiteralPath $BuildPath -Algorithm SHA256).Hash;size=(Get-Item -LiteralPath $BuildPath).Length}
    $Manifest = @{schemaVersion=1;manifestType='cojvr-release';version='0.1.0-prealpha.1';sourceCommit=('a'*40);files=$Files}
    Write-CojvrPublicJson (Join-Path $Package 'release-manifest.json') $Manifest
    return $Package
}
try {
    $Package = New-Package
    $ManifestPath = Join-Path $Package 'release-manifest.json'
    $Manifest = Get-Content -LiteralPath $ManifestPath -Raw | ConvertFrom-Json
    foreach ($Version in @('0.1.0-prealpha.7', '1.0.0')) {
        $Manifest.version = $Version
        Write-CojvrPublicJson $ManifestPath $Manifest
        Assert-True ((Read-CojvrRelease $Package).version -ceq $Version) "Valid relocated package rejected: $Version"
    }
    $InvalidVersions = @('v1.0.0', '01.0.0', '1.0', '1.0.0-rc.1', '0.1.0-prealpha.07',
        '0.1.0-PREALPHA.7', '1.0.0+local', "1.0.0`n", $true, $null, ,@('1.0.0','0.1.0-prealpha.7'))
    foreach ($Version in $InvalidVersions) {
        $Manifest.version = $Version
        Write-CojvrPublicJson $ManifestPath $Manifest
        Assert-Rejects { Read-CojvrRelease $Package } "Invalid package version accepted: $Version"
    }
    $Manifest.version = '1.0.0'
    $InvalidCommits = @((('a'*40)+"`n"), $true, ,@(('a'*40),('b'*40)))
    foreach ($Commit in $InvalidCommits) {
        $Manifest.sourceCommit = $Commit
        Write-CojvrPublicJson $ManifestPath $Manifest
        Assert-Rejects { Read-CojvrRelease $Package } 'Non-scalar or malformed package source commit accepted.'
    }
    $Manifest.sourceCommit = 'a'*40
    Write-CojvrPublicJson $ManifestPath $Manifest
    $Manifest.sourceCommit = 'c'*40
    Write-CojvrPublicJson $ManifestPath $Manifest
    Assert-Rejects { Read-CojvrRelease $Package } 'Package and portable build source revisions disagree.'
    $Manifest.sourceCommit = 'a'*40
    Write-CojvrPublicJson $ManifestPath $Manifest
    $BuildPath = Join-Path $Package 'payload/d3d9_native_stereo.build-manifest.json'
    $BuildText = [IO.File]::ReadAllText($BuildPath)
    $BuildEntry = $Manifest.files | Where-Object { $_.path -eq 'payload/d3d9_native_stereo.build-manifest.json' }
    foreach ($InvalidBuild in @('malformed-json','invalid-id','array-id','array-commit','debug','x64','wrong-mode',
        'missing-proxy','wrong-hash','wrong-size','wrong-role','duplicate-artifact','traversal-artifact','missing-input',
        'input-inventory-hash','input-inventory-missing','input-inventory-duplicate')) {
        $Build = $BuildText | ConvertFrom-Json
        switch ($InvalidBuild) {
            'invalid-id' { $Build.manifestId = 'invalid' }
            'array-id' { $Build.manifestId = @(('b'*64),('c'*64)) }
            'array-commit' { $Build.source.headCommit = @(('a'*40),('c'*40)) }
            'debug' { $Build.build.configuration = 'Debug' }
            'x64' { $Build.build.platform = 'x64' }
            'wrong-mode' { $Build.build.diagnosticMode = 'd3d9_camera_probe' }
            'missing-proxy' { $Build.artifacts = @($Build.artifacts | Where-Object { $_.role -ne 'proxy' }) }
            'wrong-hash' { ($Build.artifacts | Where-Object { $_.role -eq 'proxy' }).sha256 = 'f'*64 }
            'wrong-size' { ($Build.artifacts | Where-Object { $_.role -eq 'proxy' }).size = 1 }
            'wrong-role' { ($Build.artifacts | Where-Object { $_.role -eq 'proxy' }).role = 'openvr_runtime' }
            'duplicate-artifact' { $Build.artifacts += $Build.artifacts[0] }
            'traversal-artifact' { ($Build.artifacts | Where-Object { $_.role -eq 'proxy' }).fileName = '../d3d9_native_stereo.dll' }
            'missing-input' { $Build.artifacts = @($Build.artifacts | Where-Object { $_.role -ne 'openvr_binding_psvr2_sense' }) }
            'input-inventory-hash' { $Build.openVrInputManifest.files[0].sha256 = 'f'*64 }
            'input-inventory-missing' { $Build.openVrInputManifest.files = @($Build.openVrInputManifest.files | Where-Object { $_.path -eq 'actions.json' }) }
            'input-inventory-duplicate' { $Build.openVrInputManifest.files += $Build.openVrInputManifest.files[0] }
        }
        if ($InvalidBuild -eq 'malformed-json') { [IO.File]::WriteAllText($BuildPath, 'not json') }
        else { Write-CojvrPublicJson $BuildPath $Build }
        $BuildEntry.sha256 = (Get-FileHash -LiteralPath $BuildPath -Algorithm SHA256).Hash
        $BuildEntry.size = (Get-Item -LiteralPath $BuildPath).Length
        Write-CojvrPublicJson $ManifestPath $Manifest
        Assert-Rejects { Read-CojvrRelease $Package } "Invalid portable build admitted: $InvalidBuild"
    }
    [IO.File]::WriteAllText($BuildPath, $BuildText, [Text.UTF8Encoding]::new($false))
    $BuildEntry.sha256 = (Get-FileHash -LiteralPath $BuildPath -Algorithm SHA256).Hash
    $BuildEntry.size = (Get-Item -LiteralPath $BuildPath).Length
    Write-CojvrPublicJson $ManifestPath $Manifest
    Assert-True ((Read-CojvrRelease $Package).sourceCommit -ceq ('a'*40)) 'Valid portable build rejected after restoring its identity.'
    [IO.File]::AppendAllText((Join-Path $Package 'payload/openvr_api.dll'), 'tampered')
    Assert-Rejects { Read-CojvrRelease $Package } 'Tampered runtime accepted.'
    $Package = New-Package
    $Manifest = Get-Content -LiteralPath (Join-Path $Package 'release-manifest.json') -Raw | ConvertFrom-Json
    $Manifest.files[0].path = '../outside.ps1'
    Write-CojvrPublicJson (Join-Path $Package 'release-manifest.json') $Manifest
    Assert-Rejects { Read-CojvrRelease $Package } 'Traversal accepted.'
    $Package = New-Package
    $Manifest = Get-Content -LiteralPath (Join-Path $Package 'release-manifest.json') -Raw | ConvertFrom-Json
    $Manifest.files += $Manifest.files[0]
    Write-CojvrPublicJson (Join-Path $Package 'release-manifest.json') $Manifest
    Assert-Rejects { Read-CojvrRelease $Package } 'Duplicate inventory accepted.'
    $Package = New-Package
    [IO.File]::WriteAllText((Join-Path $Package 'foreign.dll'), 'unexpected')
    Assert-Rejects { Read-CojvrRelease $Package } 'Uninventoried file accepted.'
    $Game = Join-Path $Root 'unknown game'
    New-Item -ItemType Directory -Path $Game | Out-Null
    [IO.File]::WriteAllText((Join-Path $Game 'CoJ.exe'), 'unknown')
    Assert-Rejects { Assert-CojvrPublicGame $Game } 'Unknown game accepted.'
    Assert-True (@(Get-ChildItem -LiteralPath $Game -Force).Count -eq 1) 'Unknown game preflight mutated files.'
    $RecoveryState = @{schemaVersion=1;manifestType='cojvr-public-install';installId=('a'*32);phase='installing';
        buildManifestId=('b'*64);sourceCommit=('c'*40);runId='recovery-run';pendingRunId='pending-run';manualReload=$false}
    $RecoveryPath = Join-Path $Game '.cojvr-public-install.json'
    foreach ($Version in @('0.1.0-prealpha.7', '1.0.0')) {
        $RecoveryState.version = $Version
        Write-CojvrPublicJson $RecoveryPath $RecoveryState
        $Loaded = Assert-CojvrPublicOwnership $Game
        Assert-True ($Loaded.version -ceq $Version -and $Loaded.pendingRunId -ceq 'pending-run' -and
            -not $Loaded.manualReload) "Valid recovery state rejected or changed: $Version"
    }
    foreach ($Version in $InvalidVersions) {
        $RecoveryState.version = $Version
        Write-CojvrPublicJson $RecoveryPath $RecoveryState
        Assert-Rejects { Assert-CojvrPublicOwnership $Game } "Invalid installed version accepted: $Version"
    }
    $RecoveryState.version = '1.0.0'
    foreach ($Commit in $InvalidCommits) {
        $RecoveryState.sourceCommit = $Commit
        Write-CojvrPublicJson $RecoveryPath $RecoveryState
        Assert-Rejects { Assert-CojvrPublicOwnership $Game } 'Non-scalar or malformed installed source commit accepted.'
    }
    $RecoveryState.sourceCommit = 'c'*40
    foreach ($BuildIdentity in @((('b'*64)+"`n"), $true, ,@(('b'*64),('d'*64)))) {
        $RecoveryState.buildManifestId = $BuildIdentity
        Write-CojvrPublicJson $RecoveryPath $RecoveryState
        Assert-Rejects { Assert-CojvrPublicOwnership $Game } 'Non-scalar or malformed installed build identity accepted.'
    }
    $RecoveryState.buildManifestId = 'b'*64
    foreach ($Field in @('installId','runId','pendingRunId')) {
        $ValidIdentity = $RecoveryState[$Field]
        foreach ($InvalidIdentity in @(($ValidIdentity+"`n"), $true, ,@($ValidIdentity,$ValidIdentity))) {
            $RecoveryState[$Field] = $InvalidIdentity
            Write-CojvrPublicJson $RecoveryPath $RecoveryState
            Assert-Rejects { Assert-CojvrPublicOwnership $Game } "Non-scalar or malformed recovery $Field accepted."
        }
        $RecoveryState[$Field] = $ValidIdentity
    }
    Remove-Item -LiteralPath $RecoveryPath
    [IO.File]::WriteAllText((Join-Path $Game '.cojvr-d3d9-stage.json'), '{}')
    Assert-Rejects { Assert-CojvrPublicOwnership $Game } 'Foreign development staging accepted.'
    Write-CojvrPublicJson (Join-Path $Game '.cojvr-public-install.json') @{schemaVersion=1;manifestType='cojvr-public-install';installId=('a'*32);phase='unknown';buildManifestId='../outside'}
    Assert-Rejects { Assert-CojvrPublicOwnership $Game } 'Invalid public recovery identity accepted.'
    $ReportGame = Join-Path $Root 'report-only game'
    New-Item -ItemType Directory -Path $ReportGame | Out-Null
    $LogPath = Join-Path $ReportGame 'cojvr.log'
    $Log = "run_start: run_id=old-run build_manifest_id=report-build pid=12`r`n" +
        "run_start: run_id=report-run build_manifest_id=wrong-build pid=34`r`n" +
        "run_start: run_id=report-run build_manifest_id=report-build pid=123`r`n" +
        ('x' * 4MB) + "`r`nrun_start: run_id=other-run build_manifest_id=report-build pid=56`r`n" +
        ('tail ' + $env:USERPROFILE + '\private ' + $ReportGame.Replace('\','\\'))
    [IO.File]::WriteAllText($LogPath, $Log)
    [IO.File]::WriteAllText((Join-Path $ReportGame 'secret.sav'), 'never include saves')
    [IO.File]::WriteAllText((Join-Path $ReportGame 'crash.dmp'), 'never include dumps')
    [IO.File]::WriteAllText((Join-Path $ReportGame 'other.txt'), 'never include unlisted text')
    $ReportRunPath = Join-Path $ReportGame '.cojvr-run.json'
    [IO.File]::WriteAllText($ReportRunPath, '{"runId":"report-run","buildManifestId":"report-build"}')
    Write-CojvrPublicJson (Join-Path $ReportGame '.cojvr-public-install.json') @{
        videoPath='D:\redirected-private\Video.scr'; manualReload=$false;
        version='0.1.0-prealpha.7';sourceCommit=('c'*40);buildManifestId=('b'*64)
    }
    [IO.File]::WriteAllText((Join-Path $ReportGame 'cojvr-render-fault-123.txt'), "run_id=report-run`nbuild_manifest_id=report-build`n")
    [IO.File]::WriteAllText((Join-Path $ReportGame 'cojvr-render-fault-999.txt'), "run_id=stale-run`nbuild_manifest_id=report-build`n")
    $VanishingFault = Join-Path $ReportGame 'cojvr-render-fault-777.txt'
    [IO.File]::WriteAllText($VanishingFault, "run_id=report-run`nbuild_manifest_id=report-build`n")
    $CallstackPath = Join-Path $ReportGame 'callstack.txt'
    [IO.File]::WriteAllText($CallstackPath, 'locked callstack')
    $Outside = Join-Path $Root 'unlisted report content'
    [void][IO.Directory]::CreateDirectory($Outside)
    [IO.File]::WriteAllText((Join-Path $Outside 'private.txt'), 'never follow links')
    $LinkedStage = Join-Path $ReportGame '.cojvr-d3d9-stage.json'
    [void](New-Item -ItemType Junction -Path $LinkedStage -Target $Outside)
    $Reports = Join-Path $Root 'reports'
    $Lease = [IO.File]::Open($CallstackPath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::None)
    try {
        $Zip = & {
            $OriginalPathCheck = ${function:Assert-CojvrNoReparse}
            function Assert-CojvrNoReparse([string]$Path, [switch]$AllowCloudFiles) {
                & $OriginalPathCheck $Path -AllowCloudFiles:$AllowCloudFiles
                if ($Path -eq $VanishingFault) { [IO.File]::Delete($Path) }
            }
            New-CojvrPublicReport -GameDirectory $ReportGame -OutputDirectory $Reports -Version '1.0.0' -SourceCommit ('a'*40)
        }
    } finally {
        $Lease.Dispose()
        [IO.Directory]::Delete($LinkedStage)
    }
    Assert-True (@(Get-ChildItem -LiteralPath $Reports -Force).Count -eq 1) 'Report left unpacked output.'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $Archive = [IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        $ExpectedEntries = @('cojvr.log','cojvr-run.json','cojvr-public-install.json','cojvr-render-fault-123.txt','report.json')
        Assert-True (-not (Compare-Object $ExpectedEntries @($Archive.Entries.FullName))) 'Report inventory included an omitted file or lost a readable attachment.'
        $Reader = [IO.StreamReader]::new($Archive.GetEntry('report.json').Open())
        try { $Info = $Reader.ReadToEnd() | ConvertFrom-Json } finally { $Reader.Dispose() }
        $Reader = [IO.StreamReader]::new($Archive.GetEntry('cojvr-public-install.json').Open())
        try { $Install = $Reader.ReadToEnd() | ConvertFrom-Json } finally { $Reader.Dispose() }
        Assert-True ($null -eq $Install.PSObject.Properties['videoPath'] -and
            $Install.manualReload -eq $false) 'Report exposed the redirected video path or removed the installed choice.'
        Assert-True ($Info.headsetAcceptance -ceq 'not_evaluated' -and $Info.run.runId -ceq 'report-run' -and
            $Info.run.buildManifestId -ceq 'report-build' -and $Info.run.start.pid -eq 123) 'Report lost the matching native startup identity.'
        Assert-True ($Info.releaseVersion -ceq '1.0.0' -and $Info.launcherSourceCommit -ceq ('a'*40) -and
            $Info.installed.version -ceq '0.1.0-prealpha.7' -and $Info.installed.sourceCommit -ceq ('c'*40) -and
            $Info.installed.buildManifestId -ceq ('b'*64)) 'Report did not distinguish launcher and recorded installation revisions.'
        $Attachments = $Info.attachments
        Assert-True ($Attachments.'callstack.txt'.reason -ceq 'unreadable' -and
            $Attachments.'cojvr-render-fault-777.txt'.reason -ceq 'missing' -and
            $Attachments.'cojvr-render-fault-999.txt'.reason -ceq 'identity_mismatch' -and
            $Attachments.'cojvr-d3d9-stage.json'.reason -ceq 'invalid_path') 'Report omitted the attachment failure reasons.'
        $LogInfo = $Attachments.'cojvr.log'
        $LogBytes = (Get-Item -LiteralPath $LogPath).Length
        Assert-True ($LogInfo.status -ceq 'included' -and $LogInfo.truncated -and $LogInfo.sourceBytes -eq $LogBytes -and
            $LogInfo.omittedPrefixBytes -eq ($LogBytes - 4MB)) 'Report did not describe the missing log prefix.'
        $Entry = $Archive.GetEntry('cojvr.log')
        $Reader = [IO.StreamReader]::new($Entry.Open())
        try { $Text = $Reader.ReadToEnd() } finally { $Reader.Dispose() }
        Assert-True ($Entry.Length -le 4MB -and $Text.Contains('tail <local-path>\private <local-path>') -and
            -not $Text.Contains($env:USERPROFILE) -and -not $Text.Contains($ReportGame.Replace('\','\\'))) 'Report lost the bounded, sanitized log tail.'
    } finally { $Archive.Dispose() }
    Assert-True (-not [IO.File]::Exists($VanishingFault)) 'Fixture failed to remove the enumerated fault file.'

    # Make the archive destination unavailable after the report text has been written.
    $FailedReports = Join-Path $Root 'failed reports'
    $ZipFailure = & {
        $OriginalJsonWriter = ${function:Write-CojvrPublicJson}
        function Write-CojvrPublicJson([string]$Path, [object]$Value) {
            & $OriginalJsonWriter $Path $Value
            if ([IO.Path]::GetFileName($Path) -ceq 'report.json') {
                $Scratch = Split-Path (Split-Path $Path -Parent) -Parent
                [IO.File]::WriteAllText((Join-Path $Scratch 'report.zip.partial'), 'occupied temporary ZIP path')
            }
        }
        try { New-CojvrPublicReport -GameDirectory $ReportGame -OutputDirectory $FailedReports -Version 'test' }
        catch { $_.Exception.Message }
    }
    Assert-True ($ZipFailure -match '^Could not create the diagnostic ZIP\.' -and
        @(Get-ChildItem -LiteralPath $FailedReports -Force).Count -eq 0) 'ZIP failure did not report an error and clean its temporary output.'
    Write-Host 'PASS release frontend: inventory, relocation, tampering, traversal, duplicates, unknown game, ownership and private diagnostics.'
    Assert-True (Test-Path -LiteralPath (Join-Path $SourceDirectory 'release/cojvr.ps1')) 'Public installer command is not implemented.'
    $Package = New-Package
    foreach ($Relative in @('release/cojvr.ps1','release/cojvr-gui.ps1','release/release_common.ps1','tools/unstage_d3d9_proxy.ps1','tools/coj_executable_identity.ps1','tools/coj_executable_identity.ps1','tools/deployment_transaction.ps1','tools/coj_video_profile.ps1','tools/openvr_input_manifest.ps1','tools/coj_resolution_settings.ps1')) {
        $Destination = if ($Relative.StartsWith('release/')) { $Relative.Substring(8) } else { $Relative }
        Copy-Item -LiteralPath (Join-Path $SourceDirectory $Relative) -Destination (Join-Path $Package $Destination) -Force
    }
    $Manifest = Get-Content -LiteralPath (Join-Path $Package 'release-manifest.json') -Raw | ConvertFrom-Json
    $Manifest.version = '1.0.0'
    $Manifest.files = @(Get-ChildItem -LiteralPath $Package -File -Recurse | Where-Object { $_.Name -ne 'release-manifest.json' } | ForEach-Object {
        @{path=$_.FullName.Substring($Package.Length+1).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash;size=$_.Length}
    })
    Write-CojvrPublicJson (Join-Path $Package 'release-manifest.json') $Manifest
    $Preference=Join-Path $Root 'user/resolution.json'
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Package 'cojvr.ps1') -Action ConfigureResolution -ResolutionProfile Manual -ResolutionWidth 2804 -ResolutionHeight 2860 -ResolutionSettingsPath $Preference
    Assert-True ($LASTEXITCODE -eq 0 -and (Get-Content $Preference -Raw | ConvertFrom-Json).width -eq 2804) 'Relocated selector did not persist the Manual choice.'
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Package 'cojvr.ps1') -Action ConfigureResolution -ResolutionSettingsPath $Preference
    Assert-True ($LASTEXITCODE -eq 0 -and (Get-Content $Preference -Raw | ConvertFrom-Json).profile -eq 'Auto') 'Default selector action did not choose automatic headset resolution.'
    # Run the relocated public Status action, with real persisted metadata but no
    # native helper/device/game. Wrong identity admission or raw error echo must fail.
    $StatusGame=Join-Path $Root 'status-only game'
    New-Item -ItemType Directory -Path $StatusGame | Out-Null
    $StatusStatePath=Join-Path $StatusGame '.cojvr-public-install.json'
    $StatusStagePath=Join-Path $StatusGame '.cojvr-d3d9-stage.json'
    $StatusRunPath=Join-Path $StatusGame '.cojvr-run.json'
    $StatusState=@{schemaVersion=1;manifestType='cojvr-public-install';installId=('a'*32);phase='installed';
        buildManifestId=('b'*64);sourceCommit=('c'*40);version='0.1.0-prealpha.1';runId='status-run';manualReload=$true}
    $StatusStage=@{schemaVersion=2;diagnosticMode='d3d9_native_stereo';runId='status-run';buildManifestId=('b'*64)}
    $StatusRun=@{schemaVersion=1;runId='status-run';buildManifestId=('b'*64);status='staged';validation=@{videoProfile=@{
        resolution='1280x720';nativeResolution='preserve';originalResolution='1280x720';windowed=$false;fsaa=0;
        originalSha256=('d'*64);appliedSha256=('e'*64);resolutionProfile='Auto';experimentalResolution=$false;
        resolutionDecision=@{Profile='Auto';Status='preserve_incompatible';Width=0;Height=0;Experimental=$false;
            Proposal=$null;Limits=@{error='texture_axis_limit_exceeded'}}}}}
    function Reset-StatusFixture {
        Write-CojvrPublicJson $StatusStatePath $StatusState
        Write-CojvrPublicJson $StatusStagePath $StatusStage
        Write-CojvrPublicJson $StatusRunPath $StatusRun
    }
    function Invoke-StatusFixture {
        $Before=@(Get-ChildItem -LiteralPath $StatusGame -File | Sort-Object Name | ForEach-Object {(Get-FileHash -LiteralPath $_.FullName).Hash}) -join ','
        $PreferenceBefore=(Get-FileHash -LiteralPath $Preference).Hash
        $Output=(& powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Package 'cojvr.ps1') `
            -Action Status -GameDirectory $StatusGame -ResolutionSettingsPath $Preference 2>&1 | Out-String)
        Assert-True ($LASTEXITCODE -eq 0) "Read-only Status failed: $Output"
        $After=@(Get-ChildItem -LiteralPath $StatusGame -File | Sort-Object Name | ForEach-Object {(Get-FileHash -LiteralPath $_.FullName).Hash}) -join ','
        Assert-True ($Before -eq $After -and $PreferenceBefore -eq (Get-FileHash -LiteralPath $Preference).Hash) 'Status changed preparation or preference files'
        return $Output
    }
    Reset-StatusFixture
    $Output=Invoke-StatusFixture
    Assert-True ($Output -match ('Package: 1\.0\.0; source: '+('a'*40)) -and
        $Output -match ('Installed: 0\.1\.0-prealpha\.1; source: '+('c'*40))) 'Status did not identify both launcher and installation revisions.'
    $StatusState.version='1.0.0'
    Reset-StatusFixture
    $Output=Invoke-StatusFixture
    Assert-True ($Output -match ('Package: 1\.0\.0; source: '+('a'*40)) -and
        $Output -match ('Installed: 1\.0\.0; source: '+('c'*40))) 'Status confused distinct commits with the same version.'
    $StatusState.version='0.1.0-prealpha.1'
    Reset-StatusFixture
    Assert-True ($Output -match 'configured startup request 1280x720' -and $Output -match 'texture.*dimension.*limit') 'Status omitted the latest preserved preparation outcome'
    Assert-True ($Output -match 'raster.*not observed') 'Status implied native raster execution'
    # A new saved Manual choice is next-session intent, not the prepared size.
    . (Join-Path $SourceDirectory 'tools/coj_resolution_settings.ps1')
    [void](Write-CoJResolutionSettings -Path $Preference -Profile Manual -Width 2804 -Height 2860)
    $Output=Invoke-StatusFixture
    Assert-True ($Output -match 'Next session resolution: Manual 2804x2860' -and
        $Output -match 'Prepared resolution: Auto' -and $Output -match 'Prepare session') 'Changed saved choice was confused with latest preparation'
    $Prepared=$StatusRun.validation.videoProfile
    $Prepared.resolution='2804x2860';$Prepared.experimentalResolution=$true
    $Prepared.resolutionDecision.Status='experimental_trial';$Prepared.resolutionDecision.Experimental=$true
    $Prepared.resolutionDecision.Width=2804;$Prepared.resolutionDecision.Height=2860
    Reset-StatusFixture
    $Output=Invoke-StatusFixture
    Assert-True ($Output -match 'configured startup request 2804x2860' -and $Output -match 'raster.*not observed') 'Status lost successful startup request distinction'
    foreach($Case in @('missing-install','missing-stage','run-mismatch','build-mismatch','stage-mismatch','boolean-run-identity','boolean-stage-identity','boolean-mode','boolean-schema','old-stage-schema','pending','installing','malformed','oversized','invalid-output','invalid-profile','invalid-status','boolean-decision-profile')) {
        Reset-StatusFixture
        switch($Case){
            'missing-install' {Remove-Item -LiteralPath $StatusStagePath;Remove-Item -LiteralPath $StatusStatePath}
            'missing-stage' {Remove-Item -LiteralPath $StatusStagePath}
            'run-mismatch' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.runId='older-run';Write-CojvrPublicJson $StatusRunPath $r}
            'build-mismatch' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.buildManifestId=('f'*64);Write-CojvrPublicJson $StatusRunPath $r}
            'stage-mismatch' {$r=Get-Content $StatusStagePath -Raw | ConvertFrom-Json;$r.runId='older-run';Write-CojvrPublicJson $StatusStagePath $r}
            'boolean-run-identity' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.runId=$true;$r.buildManifestId=$true;Write-CojvrPublicJson $StatusRunPath $r}
            'boolean-stage-identity' {$r=Get-Content $StatusStagePath -Raw | ConvertFrom-Json;$r.runId=$true;$r.buildManifestId=$true;Write-CojvrPublicJson $StatusStagePath $r}
            'boolean-mode' {$r=Get-Content $StatusStagePath -Raw | ConvertFrom-Json;$r.diagnosticMode=$true;Write-CojvrPublicJson $StatusStagePath $r}
            'boolean-schema' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.schemaVersion=$true;Write-CojvrPublicJson $StatusRunPath $r}
            'old-stage-schema' {$r=Get-Content $StatusStagePath -Raw | ConvertFrom-Json;$r.schemaVersion=1;Write-CojvrPublicJson $StatusStagePath $r}
            'pending' {$r=Get-Content $StatusStatePath -Raw | ConvertFrom-Json;$r | Add-Member pendingRunId 'pending-run';Write-CojvrPublicJson $StatusStatePath $r}
            'installing' {$r=Get-Content $StatusStatePath -Raw | ConvertFrom-Json;$r.phase='installing';Write-CojvrPublicJson $StatusStatePath $r}
            'malformed' {[IO.File]::WriteAllText($StatusRunPath,'{"private-path":"C:/secret-fixture/hidden"')}
            'oversized' {[IO.File]::WriteAllText($StatusRunPath,(' '*65537))}
            'invalid-output' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.validation.videoProfile.resolution='C:/secret-fixture/hidden';Write-CojvrPublicJson $StatusRunPath $r}
            'invalid-profile' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.validation.videoProfile.resolutionProfile='C:/secret-fixture/hidden';Write-CojvrPublicJson $StatusRunPath $r}
            'invalid-status' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.validation.videoProfile.resolutionDecision.Status='C:/secret-fixture/hidden';Write-CojvrPublicJson $StatusRunPath $r}
            'boolean-decision-profile' {$r=Get-Content $StatusRunPath -Raw | ConvertFrom-Json;$r.validation.videoProfile.resolutionDecision.Profile=$true;Write-CojvrPublicJson $StatusRunPath $r}
        }
        $Output=Invoke-StatusFixture
        Assert-True ($Output -match 'preparation outcome: unavailable' -and $Output -notmatch 'configured startup request') "Stale/invalid preparation was reported as current: $Case"
        Assert-True (-not $Output.Contains('C:/secret-fixture/hidden')) 'Status leaked untrusted metadata'
    }
    Reset-StatusFixture
    $Prepared.resolutionDecision.Status='preserve_unavailable';$Prepared.experimentalResolution=$false
    $Prepared.resolutionDecision.Experimental=$false
    $Prepared.resolutionDecision.Limits=@{error='C:/secret-fixture/hidden'}
    Write-CojvrPublicJson $StatusRunPath $StatusRun
    $Output=Invoke-StatusFixture
    Assert-True ($Output -match 'native.*limits.*unavailable' -and -not $Output.Contains('C:/secret-fixture/hidden')) 'Status echoed arbitrary helper error text'
    Write-Host 'PASS read-only resolution Status: current outcome, pending choice, identity fences and safe errors.'
    . (Join-Path $SourceDirectory 'tools/deployment_transaction.ps1')
    $Public = @{schemaVersion=1;manifestType='cojvr-public-install';installId=('a'*32);phase='installing';buildManifestId=('b'*64);
        sourceCommit=('c'*40);version='0.1.0-prealpha.7';runId='public-recovery-test';pendingRunId='pending-recovery-test';manualReload=$false}
    $StagePath = Join-Path $Game '.cojvr-d3d9-stage.json'
    $ProxyPath = Join-Path $Game 'd3d9.dll'
    $JournalPath = Join-Path $Game '.cojvr-deployment-transaction.json'
    [IO.File]::WriteAllText($StagePath, '{"schemaVersion":')
    [IO.File]::WriteAllText($ProxyPath, 'staged-for-recovery')
    $Assets = @(@{role='proxy';kind='file';destination='d3d9.dll';backup='d3d9.cojvr-backup.dll';temporary='d3d9.cojvr-installing.dll';
        hadOriginal=$false;stagedSha256=(Get-FileHash -LiteralPath $ProxyPath -Algorithm SHA256).Hash})
    [void](Write-CojvrDeploymentJournal $Game 'stage' $Public.pendingRunId 'd3d9_native_stereo' $Assets)

    # Pause a real launcher immediately before it opens the lock. The fixture
    # replaces only the packaged path check, so the action still uses its own
    # ownership reader, file lease, and recovery implementation.
    $PackageHelper = Join-Path $Package 'release_common.ps1'
    Add-Content -LiteralPath $PackageHelper -Value @'
$OriginalPathCheck = ${function:Assert-CojvrNoReparse}
function Assert-CojvrNoReparse([string]$Path, [switch]$AllowCloudFiles) {
    & $OriginalPathCheck $Path -AllowCloudFiles:$AllowCloudFiles
    if ([IO.Path]::GetFileName($Path) -eq '.cojvr-public.lock' -and [IO.File]::Exists("$Path.gate")) {
        [IO.File]::WriteAllText("$Path.ready", '')
        $Timer = [Diagnostics.Stopwatch]::StartNew()
        while (-not [IO.File]::Exists("$Path.resume")) {
            if ($Timer.Elapsed.TotalSeconds -ge 20) { throw 'Fixture lock gate timed out.' }
            Start-Sleep -Milliseconds 25
        }
    }
}
'@
    $Entry = $Manifest.files | Where-Object { $_.path -eq 'release_common.ps1' }
    $Entry.sha256 = (Get-FileHash -LiteralPath $PackageHelper).Hash
    $Entry.size = (Get-Item -LiteralPath $PackageHelper).Length
    Write-CojvrPublicJson (Join-Path $Package 'release-manifest.json') $Manifest
    $LockPath = Join-Path $Game '.cojvr-public.lock'
    $UninstallArgs = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Action Uninstall -GameDirectory "{1}"' -f
        (Join-Path $Package 'cojvr.ps1'), $Game
    foreach ($Scenario in @('held-lock','stale-owner')) {
        Write-CojvrPublicJson $RecoveryPath $Public
        [IO.File]::WriteAllText("$LockPath.gate", '')
        $Lease = [IO.File]::Open($LockPath, [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
        $Child = $null
        $OutputPath = Join-Path $Root "$Scenario.stdout"
        try {
            $Child = Start-Process -FilePath (Join-Path $env:SystemRoot 'System32/WindowsPowerShell/v1.0/powershell.exe') `
                -ArgumentList $UninstallArgs -RedirectStandardOutput $OutputPath `
                -RedirectStandardError (Join-Path $Root "$Scenario.stderr") -PassThru -WindowStyle Hidden
            $null = $Child.Handle
            $Timer = [Diagnostics.Stopwatch]::StartNew()
            while (-not [IO.File]::Exists("$LockPath.ready") -and -not $Child.HasExited -and $Timer.Elapsed.TotalSeconds -lt 15) {
                Start-Sleep -Milliseconds 25
            }
            Assert-True ([IO.File]::Exists("$LockPath.ready")) "Launcher never reached the lock gate: $Scenario"
            if ($Scenario -eq 'stale-owner') {
                # The other lock holder withdraws public ownership. The same
                # underlying files are now foreign and must stay untouched.
                Remove-Item -LiteralPath $RecoveryPath
                $Lease.Dispose()
            }
            [IO.File]::WriteAllText("$LockPath.resume", '')
            Assert-True ($Child.WaitForExit(15000)) "Launcher did not exit: $Scenario"
            $Output = [IO.File]::ReadAllText($OutputPath)
            $ExpectedError = if ($Scenario -eq 'held-lock') { '\.cojvr-public\.lock' } else { 'foreign deployment' }
            Assert-True ($Child.ExitCode -ne 0 -and $Output -match $ExpectedError) "Wrong result for ${Scenario}: $Output"
            Assert-True ((Test-Path -LiteralPath $StagePath) -and (Test-Path -LiteralPath $JournalPath) -and
                ([IO.File]::ReadAllText($ProxyPath) -ceq 'staged-for-recovery')) "Recovery files changed during $Scenario"
        } finally {
            $Lease.Dispose()
            if ($null -ne $Child) {
                [IO.File]::WriteAllText("$LockPath.resume", '')
                if (-not $Child.WaitForExit(22000)) { $Child.Kill(); $Child.WaitForExit() }
                $Child.Dispose()
            }
            foreach ($Suffix in @('gate','ready','resume')) {
                Remove-Item -LiteralPath "$LockPath.$Suffix" -ErrorAction SilentlyContinue
            }
        }
    }
    Write-CojvrPublicJson $RecoveryPath $Public
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Package 'cojvr.ps1') -Action Uninstall -GameDirectory $Game
    Assert-True ($LASTEXITCODE -eq 0) 'Stable launcher rejected an owned .7 recovery journal with truncated stage JSON.'
    foreach ($Path in @($StagePath, $ProxyPath, $JournalPath, $RecoveryPath)) {
        Assert-True (-not (Test-Path -LiteralPath $Path)) "Recovery retained $Path"
    }
    Write-Host 'PASS stable and .7 version validation, competing launcher refusal, stale owner refusal and .7 interrupted recovery.'
} finally {
    $Resolved = [IO.Path]::GetFullPath($Root)
    $Allowed = [IO.Path]::GetFullPath((Join-Path $SourceDirectory 'work')).TrimEnd('\') + '\'
    if ($Resolved.StartsWith($Allowed, [StringComparison]::OrdinalIgnoreCase)) { Remove-Item -LiteralPath $Resolved -Recurse -Force }
}
