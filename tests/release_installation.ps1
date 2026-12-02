# Opt-in host integration. Copies four originals into an isolated lab; never
# starts the game/SteamVR and never stages the player's actual installation.
param(
    [Parameter(Mandatory=$true)][string]$PackageDirectory,
    [Parameter(Mandatory=$true)][string]$OriginalGameDirectory,
    [string]$SourceDirectory = '',
    [switch]$UseGuiCommands,
    [string]$PreviousPackageDirectory = '',
    [switch]$WindowsOnlyPath
)
$ErrorActionPreference = 'Stop'
if (-not $SourceDirectory) { $SourceDirectory = Split-Path $PSScriptRoot -Parent }
$PackageDirectory = [IO.Path]::GetFullPath($PackageDirectory)
. (Join-Path $PackageDirectory 'release_common.ps1')
$Manifest = Read-CojvrRelease $PackageDirectory
if ($PreviousPackageDirectory) {
    $PreviousPackageDirectory = [IO.Path]::GetFullPath($PreviousPackageDirectory)
    $Previous = Read-CojvrRelease $PreviousPackageDirectory
    if ($Previous.version -cne '0.1.0-prealpha.7' -or $Manifest.version -cne '1.0.0' -or $UseGuiCommands) {
        throw 'The upgrade test requires an extracted .7 package and the packaged 1.0.0 launcher.'
    }
}
$Runtime = Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\VisualStudio\14.0\VC\Runtimes\x86' -ErrorAction SilentlyContinue
if ($null -eq $Runtime -or $Runtime.Installed -ne 1 -or
    [version]([string]$Runtime.Version).TrimStart('v') -lt [version]$Manifest.dependencies.vcRuntimeVersion) {
    Write-Host 'Integration skipped: tests must not install a system VC++ runtime.'; exit 77
}
$Root = Join-Path $SourceDirectory ('work/release-installation-' + [guid]::NewGuid().ToString('N'))
$Game = Join-Path $Root ('Game ' + [char]0x00F1 + ' sandbox')
$Preference=Join-Path $Root 'user/resolution.json'
New-Item -ItemType Directory -Path $Game -Force | Out-Null
$OriginalLocalAppData = $env:LOCALAPPDATA
$OriginalPath = $env:PATH
function Assert-True($Condition, [string]$Message) { if (-not $Condition) { throw $Message } }
function Invoke-Frontend([string[]]$Arguments, [bool]$ShouldPass=$true) {
    if ($UseGuiCommands) {
        $Values = @{}
        for ($Index=0; $Index -lt $Arguments.Count; $Index+=2) { $Values[$Arguments[$Index].TrimStart('-')]=$Arguments[$Index+1] }
        $Command = @{ScriptPath=(Get-CojvrGuiActionScript (Join-Path $SourceDirectory 'release') $Values.Action);Action=$Values.Action;ResolutionSettingsPath=$Preference}
        if ($Values.Action -notin @('Verify','ConfigureResolution')) { $Command.GameDirectory=$Game }
        foreach ($Name in @('VideoSettingsPath','ResolutionProfile','ResolutionWidth','ResolutionHeight')) {
            if ($Values.ContainsKey($Name)) { $Command[$Name]=$Values[$Name] }
        }
        $OutFile=Join-Path $Root 'gui.stdout.txt'; $ErrFile=Join-Path $Root 'gui.stderr.txt'
        $Child=Start-Process -FilePath (Get-Command powershell.exe).Source -ArgumentList (New-CojvrGuiCommand @Command) -RedirectStandardOutput $OutFile -RedirectStandardError $ErrFile -PassThru -WindowStyle Hidden
        $null=$Child.Handle
        $Child.WaitForExit(); $Child.Refresh()
        $Code=$Child.ExitCode
        $Text=[IO.File]::ReadAllText($OutFile)+[IO.File]::ReadAllText($ErrFile)
        Write-Host $Text
        Assert-True ($Text -notmatch 'CLIXML|<Objs|_x000D_') 'GUI action emitted serialized PowerShell output.'
        $Child.Dispose()
    } else {
        & powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PackageDirectory 'cojvr.ps1') @Arguments -GameDirectory $Game -ResolutionSettingsPath $Preference
        $Code=$LASTEXITCODE
    }
    Assert-True (($Code -eq 0) -eq $ShouldPass) "Unexpected frontend exit code $Code for $Arguments."
}
function Assert-Originals {
    foreach ($Name in $OriginalHashes.Keys) {
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $Game $Name) -Algorithm SHA256).Hash -eq $OriginalHashes[$Name]) "Original $Name not restored."
    }
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game 'd3d9.dll'))) 'Proxy not removed.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game '.cojvr-d3d9-stage.json'))) 'Staging still active.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game '.cojvr-public-install.json'))) 'Public journal remains.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game '.cojvr-deployment-transaction.json'))) 'Deployment journal remains.'
    Assert-True (([IO.File]::ReadAllText($Video)) -eq "Resolution(1280,720)`nFSAA(4)`n") 'Video settings not restored.'
}
try {
    $env:LOCALAPPDATA = Join-Path $Root 'user'
    if ($WindowsOnlyPath) {
        $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot;$env:SystemRoot\System32\WindowsPowerShell\v1.0"
        if (Get-Command git.exe,cmake.exe,python.exe,py.exe -ErrorAction SilentlyContinue) {
            throw 'The Windows-only test PATH admits a development tool.'
        }
        $Version = $PSVersionTable.PSVersion
        if ($Version.Major -ne 5 -or $Version.Minor -ne 1) { throw 'Run the Windows-only test using Windows PowerShell 5.1.' }
        Write-Host "Running isolated installation under Windows PowerShell $Version with Windows-only PATH."
    }
    if ($UseGuiCommands) { . (Join-Path $SourceDirectory 'release/cojvr-gui.ps1') -LibraryOnly }
    $OriginalHashes = @{}
    foreach ($Name in @('CoJ.exe','ChromeEngine3.dll','code.pak','Data0.pak')) {
        Copy-Item -LiteralPath (Join-Path $OriginalGameDirectory $Name) -Destination (Join-Path $Game $Name)
        $OriginalHashes[$Name] = (Get-FileHash -LiteralPath (Join-Path $Game $Name) -Algorithm SHA256).Hash
    }
    . (Join-Path $PackageDirectory 'tools/coj_executable_identity.ps1')
    $ExpectedEdition = (Get-CoJExactExecutableBuild $OriginalHashes['CoJ.exe']).Edition
    Assert-True ((Assert-CojvrPublicGame $Game).Edition -eq $ExpectedEdition) 'Edition did not come from the exact executable identity.'
    # A known executable with modified archives must fail before any deployment.
    $Archive = Join-Path $Game 'Data0.pak'
    [IO.File]::AppendAllText($Archive,'modified')
    $Rejected = $false
    try { Assert-CojvrPublicGame $Game | Out-Null } catch { $Rejected = $true }
    Assert-True $Rejected 'Modified Data0 admitted under a recognized edition.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game 'd3d9.dll'))) 'Identity preflight deployed a proxy.'
    Copy-Item -LiteralPath (Join-Path $OriginalGameDirectory 'Data0.pak') -Destination $Archive -Force
    $VideoFolder = Join-Path $Root ('OneDrive - User ' + [char]0x00E9 + '/Documents/call of juarez/out/Settings')
    New-Item -ItemType Directory -Path $VideoFolder -Force | Out-Null
    $Video = Join-Path $VideoFolder 'Video.scr'
    [IO.File]::WriteAllText($Video, "Resolution(1280,720)`nFSAA(4)`n")
    Invoke-Frontend @('-Action','Verify')
    Invoke-Frontend @('-Action','Install','-VideoSettingsPath',$Video)
    $Control = Get-Content -LiteralPath (Join-Path $Game 'cojvr-camera-control.json') -Raw | ConvertFrom-Json
    Assert-True ($Control.trackingEnabled -and $Control.bodyIkEnabled -and $Control.independentHandsEnabled) 'Public installation does not enable tracked head/body/independent hands.'
    Assert-True $Control.manualReloadInstalled 'Default installation omitted manual reload.'
    Invoke-Frontend @('-Action','Status')
    Invoke-Frontend @('-Action','Diagnose')
    Assert-True (@(Get-ChildItem -LiteralPath (Join-Path $env:LOCALAPPDATA 'CoJVR/Reports') -Filter '*.zip').Count -eq 1) 'Diagnostics did not create a local report.'
    $Python=Join-Path $PackageDirectory 'dependencies/python/python.exe'
    $MenuVerifier=Join-Path $Root 'verify_native_options.py'
    [IO.File]::WriteAllText($MenuVerifier, @'
import sys, zipfile
from pathlib import Path
from coj_native_settings import MENU_CLASS_NAME, MENU_SCRIPT_NAME, patch_menu_class, patch_menu_script
root = Path(sys.argv[1])
for archive, entry, transform in (
    ('code', MENU_CLASS_NAME, patch_menu_class),
    ('Data0', MENU_SCRIPT_NAME, patch_menu_script),
):
    with zipfile.ZipFile(root / (archive + '.cojvr-backup.pak')) as old, zipfile.ZipFile(root / (archive + '.pak')) as new:
        assert new.read(entry) == transform(old.read(entry))
'@)
    & $Python -B $MenuVerifier $Game
    Assert-True ($LASTEXITCODE -eq 0) 'Installed native options class/resources differ from the exact transformations.'
    $RunBefore = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
    Assert-True ($RunBefore.validation.manualReloadInstalled -and $RunBefore.validation.handPresentation -eq 'independent_native_hands') 'Default session omitted the complete hands/reload feature set.'
    if ($Manifest.version -eq '1.0.0') {
        Assert-True ($RunBefore.validation.schofieldMotion -eq $true -and
            $RunBefore.validation.winchesterReceiver -eq $true -and
            $RunBefore.validation.dynamiteMotion -eq $true -and
            $RunBefore.validation.revolverFlourish -eq $true) 'Stable installation omitted the campaign candidate motion features.'
    }
    Assert-True ($RunBefore.validation.videoProfile.resolutionProfile -eq 'Auto') 'First installation did not select automatic headset resolution.'
    [IO.File]::WriteAllText((Join-Path $Game 'cojvr.log'), 'previous run log')
    [IO.File]::WriteAllText((Join-Path $Game 'callstack.txt'), 'previous crash')
    Invoke-Frontend @('-Action','PrepareSession')
    $RunAfter = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
    Assert-True $RunAfter.validation.manualReloadInstalled 'Preparing another session lost manual reload.'
    if ($Manifest.version -eq '1.0.0') {
        Assert-True ($RunAfter.validation.schofieldMotion -and $RunAfter.validation.winchesterReceiver -and
            $RunAfter.validation.dynamiteMotion -and $RunAfter.validation.revolverFlourish) 'Preparing another session lost the installed motion features.'
    }
    Assert-True ($RunBefore.runId -ne $RunAfter.runId) 'Session identity reused.'
    $Stage = Get-Content -LiteralPath (Join-Path $Game '.cojvr-d3d9-stage.json') -Raw | ConvertFrom-Json
    Assert-True ($Stage.runId -eq $RunAfter.runId) 'Session/stage identity mismatch.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game 'cojvr.log'))) 'Prior session log remains active.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $Game 'callstack.txt'))) 'Prior crash remains active.'
    foreach($Extent in @(@(2804,2860),@(2428,2477))) {
        Invoke-Frontend @('-Action','ConfigureResolution','-ResolutionProfile','Manual','-ResolutionWidth',[string]$Extent[0],'-ResolutionHeight',[string]$Extent[1])
        Invoke-Frontend @('-Action','PrepareSession')
        $ProfileRun=Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
        Assert-True ($ProfileRun.validation.videoProfile.resolution -eq "$($Extent[0])x$($Extent[1])") 'Selected startup extent was not applied.'
        Assert-True ((Get-Content $Video -Raw) -match ('Resolution\('+[string]$Extent[0]+','+[string]$Extent[1]+'\)')) 'Actual Video.scr differs from applied profile metadata.'
    }
    $Actions = Get-Content -LiteralPath (Join-Path $Game 'cojvr_openvr_input/actions.json') -Raw | ConvertFrom-Json
    Assert-True ($Actions.default_bindings.Count -ge 5) 'Additional controller defaults not installed.'
    foreach ($Binding in $Actions.default_bindings) {
        Assert-True (Test-Path -LiteralPath (Join-Path $Game ('cojvr_openvr_input/' + $Binding.binding_url))) 'Referenced controller binding missing.'
    }
    # An explicit conventional-reload installation must survive ordinary updates.
    & (Join-Path $PackageDirectory 'cojvr.ps1') -Action Install -GameDirectory $Game -VideoSettingsPath $Video -ResolutionSettingsPath $Preference -ManualReload:$false
    $State = Get-Content -LiteralPath (Join-Path $Game '.cojvr-public-install.json') -Raw | ConvertFrom-Json
    Assert-True (-not $State.manualReload) 'Explicit script reload override ignored.'
    # The ordinary menu must complete an update and exit with just "1, 0";
    # no separate reload question may consume the exit selection.
    . (Join-Path $PackageDirectory 'tools/coj_resolution_session.ps1')
    $Menu = Invoke-CoJResolutionProgram -ExecutablePath (Get-Command powershell.exe).Source -Arguments @(
        '-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $PackageDirectory 'cojvr.ps1'),
        '-GameDirectory',$Game,'-VideoSettingsPath',$Video,'-ResolutionSettingsPath',$Preference
    ) -StandardInput "1`n0`n"
    Assert-True ($Menu.ExitCode -eq 0) ('Default menu update failed: ' + $Menu.StdErr)
    $State = Get-Content -LiteralPath (Join-Path $Game '.cojvr-public-install.json') -Raw | ConvertFrom-Json
    Assert-True (-not $State.manualReload) 'Default update overwrote explicit reload-off preference.'
    $Control = Get-Content -LiteralPath (Join-Path $Game 'cojvr-camera-control.json') -Raw | ConvertFrom-Json
    Assert-True (-not $Control.manualReloadInstalled -and $Control.independentHandsEnabled -and $Control.bodyIkEnabled) 'Updated installation changed reload choice or omitted independent hands/body.'
    $UpdatedRun = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
    Assert-True ($UpdatedRun.validation.videoProfile.resolution -eq '2428x2477') 'Default feature update replaced the saved Manual resolution.'
    Invoke-Frontend @('-Action','PrepareSession')
    $Prepared = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
    Assert-True (-not $Prepared.validation.manualReloadInstalled) 'Prepare session enabled unselected manual reload.'
    if ($Manifest.version -eq '1.0.0') {
        Assert-True (-not $Prepared.validation.schofieldMotion -and -not $Prepared.validation.winchesterReceiver -and
            $Prepared.validation.dynamiteMotion -and $Prepared.validation.revolverFlourish) 'Conventional reload did not preserve unrelated motion features or left manual reload gestures active.'
    }
    $MenuArguments = @('-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $PackageDirectory 'cojvr.ps1'),
        '-GameDirectory',$Game,'-VideoSettingsPath',$Video,'-ResolutionSettingsPath',$Preference)
    foreach ($Selection in @(@('1',$true),@('2',$false))) {
        $Menu = Invoke-CoJResolutionProgram -ExecutablePath (Get-Command powershell.exe).Source -Arguments $MenuArguments -StandardInput ("8`n" + $Selection[0] + "`n0`n")
        Assert-True ($Menu.ExitCode -eq 0 -and $Menu.StdOut -notmatch 'ERROR:') ('Reload selector failed: ' + $Menu.StdOut + $Menu.StdErr)
        $State = Get-Content -LiteralPath (Join-Path $Game '.cojvr-public-install.json') -Raw | ConvertFrom-Json
        $Control = Get-Content -LiteralPath (Join-Path $Game 'cojvr-camera-control.json') -Raw | ConvertFrom-Json
        Assert-True ($State.manualReload -eq $Selection[1] -and $Control.manualReloadInstalled -eq $Selection[1]) 'Menu selection did not install chosen reload mode.'
        Invoke-Frontend @('-Action','PrepareSession')
        $Prepared = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
        Assert-True ($Prepared.validation.manualReloadInstalled -eq $Selection[1]) 'Prepare session lost menu reload choice.'
    }
    $BeforeCancel = (Get-FileHash -LiteralPath (Join-Path $Game '.cojvr-public-install.json')).Hash
    $Menu = Invoke-CoJResolutionProgram -ExecutablePath (Get-Command powershell.exe).Source -Arguments $MenuArguments -StandardInput "8`n0`n0`n"
    Assert-True ($Menu.ExitCode -eq 0 -and (Get-FileHash -LiteralPath (Join-Path $Game '.cojvr-public-install.json')).Hash -eq $BeforeCancel) 'Cancelling reload selector changed installation.'
    Invoke-Frontend @('-Action','Uninstall')
    Assert-Originals
    if ($PreviousPackageDirectory) {
        $StatePath = Join-Path $Game '.cojvr-public-install.json'
        & (Join-Path $PreviousPackageDirectory 'cojvr.ps1') -Action Install -GameDirectory $Game `
            -VideoSettingsPath $Video -ResolutionSettingsPath $Preference -ManualReload:$false
        $LegacyState = Get-Content -LiteralPath $StatePath -Raw | ConvertFrom-Json
        Assert-True ($LegacyState.version -ceq $Previous.version -and $LegacyState.sourceCommit -ceq $Previous.sourceCommit -and
            $LegacyState.phase -ceq 'installed' -and $LegacyState.manualReload -eq $false) 'Legacy launcher did not produce an installed reload-off state.'
        $PreferenceHash = (Get-FileHash -LiteralPath $Preference).Hash
        Invoke-Frontend @('-Action','Install','-VideoSettingsPath',$Video)
        $StableState = Get-Content -LiteralPath $StatePath -Raw | ConvertFrom-Json
        Assert-True ($StableState.version -ceq '1.0.0' -and $StableState.sourceCommit -ceq $Manifest.sourceCommit -and
            $StableState.installId -cne $LegacyState.installId -and $StableState.buildManifestId -cne $LegacyState.buildManifestId -and
            $StableState.phase -ceq 'installed' -and
            $StableState.manualReload -eq $false) 'Stable upgrade did not replace .7 or lost the installed reload choice.'
        $UpdatedRun = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
        Assert-True ($UpdatedRun.validation.manualReloadInstalled -eq $false -and
            $UpdatedRun.validation.videoProfile.resolution -eq '2428x2477' -and
            (Get-FileHash -LiteralPath $Preference).Hash -eq $PreferenceHash) 'Stable upgrade lost the .7 reload or saved resolution.'
        Invoke-Frontend @('-Action','PrepareSession')
        $PreparedRun = Get-Content -LiteralPath (Join-Path $Game '.cojvr-run.json') -Raw | ConvertFrom-Json
        Assert-True ($PreparedRun.runId -cne $UpdatedRun.runId) 'Stable upgrade did not support preparation of a fresh session.'
        Invoke-Frontend @('-Action','Uninstall')
        Assert-Originals
        Write-Host 'PASS real .7 to 1.0.0 upgrade, preserved reload-off and Manual dimensions, fresh session and byte-exact uninstall.'
    }
    $env:COJVR_DEPLOYMENT_FAILURE_TEST = '1'
    $env:COJVR_DEPLOYMENT_FAIL_AFTER = 'stage_proxy_published'
    try { Invoke-Frontend @('-Action','Install','-VideoSettingsPath',$Video) $false } finally {
        Remove-Item Env:COJVR_DEPLOYMENT_FAILURE_TEST -ErrorAction SilentlyContinue
        Remove-Item Env:COJVR_DEPLOYMENT_FAIL_AFTER -ErrorAction SilentlyContinue
    }
    Assert-Originals
    Invoke-Frontend @('-Action','Verify')
    Write-Host 'PASS isolated exact-game defaults, Auto resolution, reload on/off selector, preserved update/session preferences, all controllers, saved Manual size, uninstall and failure restoration. Host-only.'
} finally {
    $env:LOCALAPPDATA = $OriginalLocalAppData
    $env:PATH = $OriginalPath
    $Allowed = [IO.Path]::GetFullPath((Join-Path $SourceDirectory 'work')).TrimEnd('\') + '\'
    $Resolved = [IO.Path]::GetFullPath($Root)
    if ($Resolved.StartsWith($Allowed, [StringComparison]::OrdinalIgnoreCase)) { Remove-Item -LiteralPath $Resolved -Recurse -Force }
}
