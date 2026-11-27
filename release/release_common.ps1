# Shared public installer policy; importing this file has no side effects.
# Native children of PowerShell 7 (including CTest/cmd.exe) can inherit its
# module path. Load the host's own built-in utility module, without depending
# on profiles or changing the user's module search path.
Import-Module (Join-Path $PSHOME 'Modules/Microsoft.PowerShell.Utility') -ErrorAction Stop
Import-Module (Join-Path $PSHOME 'Modules/Microsoft.PowerShell.Security') -ErrorAction Stop
function Write-CojvrPublicJson([string]$Path, [object]$Value) {
    $Temp = $Path + '.writing-' + [guid]::NewGuid().ToString('N')
    try {
        [IO.File]::WriteAllText($Temp, ($Value | ConvertTo-Json -Depth 20), [Text.UTF8Encoding]::new($false))
        Move-Item -LiteralPath $Temp -Destination $Path -Force
    } finally { if (Test-Path -LiteralPath $Temp) { Remove-Item -LiteralPath $Temp -Force } }
}
function Get-CojvrPathMetadata([string]$Path) {
    # FindFirstFile reports the tag without opening/hydrating a cloud placeholder
    # or following a leaf link. PowerShell 5.1 FileInfo exposes only attributes.
    if (-not ('Cojvr.ReleasePathMetadata' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
namespace Cojvr {
    public static class ReleasePathMetadata {
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        public struct Info {
            public uint Attributes;
            public System.Runtime.InteropServices.ComTypes.FILETIME CreationTime, AccessTime, WriteTime;
            public uint SizeHigh, SizeLow, ReparseTag, Reserved;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)] public string Name;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 14)] public string AlternateName;
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern IntPtr FindFirstFileW(string path, out Info info);
        [DllImport("kernel32.dll")] static extern bool FindClose(IntPtr handle);
        public static object Read(string path) {
            Info info;
            IntPtr handle = FindFirstFileW(path, out info);
            if (handle == new IntPtr(-1)) {
                int error = Marshal.GetLastWin32Error();
                if (error == 2 || error == 3) return null;
                throw new Win32Exception(error, "Cannot inspect deployment path: " + path);
            }
            try { return info; } finally { FindClose(handle); }
        }
    }
}
'@
    }
    if ($Path -eq [IO.Path]::GetPathRoot($Path)) {
        return [pscustomobject]@{Attributes=[IO.File]::GetAttributes($Path);ReparseTag=0}
    }
    return [Cojvr.ReleasePathMetadata]::Read($Path)
}
function Assert-CojvrNoReparse([string]$Path, [switch]$AllowCloudFiles) {
    if ([string]::IsNullOrWhiteSpace($Path)) { throw 'A deployment path is required.' }
    $Probe = [IO.Path]::GetFullPath($Path)
    $Root = [IO.Path]::GetPathRoot($Probe)
    if ($Probe.Substring($Root.Length).Contains(':') -or $Probe.IndexOfAny([char[]]'*?') -ge 0) {
        throw 'Deployment paths must be literal files/directories, without streams or wildcards.'
    }
    $Probe = $Probe.TrimEnd('\')
    if ($Probe.Length -lt $Root.Length) { $Probe = $Root }
    # Missing destinations still require checking all their existing ancestors.
    while ($null -ne $Probe) {
        $Info = Get-CojvrPathMetadata $Probe
        if ($null -ne $Info -and ($Info.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
            # Only the documented Cloud Files family (0x9000001A..0x9000F01A).
            # These store provider data, not another named destination. Unknown
            # tags, name-surrogate tags, junctions and symlinks always fail closed.
            if (-not $AllowCloudFiles -or ([uint32]$Info.ReparseTag -band [uint32]4294905855) -ne [uint32]2415919130) {
                throw "Linked paths are not admitted for deployment: '$Path' (component '$Probe', tag $('0x{0:X8}' -f [uint32]$Info.ReparseTag))."
            }
        }
        $Probe = [IO.Path]::GetDirectoryName($Probe)
    }
}
function Get-CojvrResolutionSettingsHelper([string]$LauncherDirectory) {
    $Directory = [IO.Path]::GetFullPath($LauncherDirectory)
    $Packaged = Join-Path $Directory 'tools/coj_resolution_settings.ps1'
    if (Test-Path -LiteralPath (Join-Path $Directory 'release-manifest.json') -PathType Leaf) {
        if (-not (Test-Path -LiteralPath $Packaged -PathType Leaf)) {
            throw 'Missing resolution helper. Extract the complete release ZIP again.'
        }
        return $Packaged
    }
    # Resolution preferences may be edited from an actual developer checkout.
    # This exception only exposes a launcher preference file, never deployment.
    $Repository = Split-Path -Parent $Directory
    $SourceHelper = Join-Path $Repository 'tools/coj_resolution_settings.ps1'
    if ([IO.Path]::GetFileName($Directory) -cne 'release' -or
        -not (Test-Path -LiteralPath (Join-Path $Repository 'AGENTS.md') -PathType Leaf) -or
        -not (Test-Path -LiteralPath (Join-Path $Repository 'docs/ARCHITECTURE.md') -PathType Leaf) -or
        -not (Test-Path -LiteralPath $SourceHelper -PathType Leaf)) {
        throw 'Complete Call of Juarez VR release package required. Extract the release ZIP before using this action.'
    }
    return $SourceHelper
}
function Get-CojvrGuiActionScript([string]$LauncherDirectory, [string]$Action) {
    $Directory = [IO.Path]::GetFullPath($LauncherDirectory)
    if ($Action -cnotin @('Verify','Install','Uninstall','Diagnose','Status','PrepareSession','ConfigureResolution')) {
        throw 'Unsupported graphical launcher action.'
    }
    if (Test-Path -LiteralPath (Join-Path $Directory 'release-manifest.json') -PathType Leaf) {
        return (Join-Path $Directory 'cojvr.ps1')
    }
    # Admit only an actual checkout. Incomplete player ZIPs must never fall back
    # to unverified payloads or an arbitrary package found elsewhere on disk.
    [void](Get-CojvrResolutionSettingsHelper $Directory)
    if ($Action -eq 'ConfigureResolution') { return (Join-Path $Directory 'cojvr.ps1') }
    $Backend = Join-Path (Split-Path -Parent $Directory) 'tools/cojvr_source_action.ps1'
    if (-not (Test-Path -LiteralPath $Backend -PathType Leaf)) { throw 'Missing local installer package builder.' }
    return $Backend
}
function Test-CojvrReleaseVersion([object]$Version) {
    # The ZIP, installed recovery state, and tag share this version contract.
    # The tag adds its leading v outside the package version.
    return ($Version -is [string] -and
        $Version -cmatch '\A(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-prealpha\.(0|[1-9][0-9]*))?\z')
}
function Read-CojvrRelease([string]$PackageRoot) {
    $Root = [IO.Path]::GetFullPath($PackageRoot).TrimEnd('\') + '\'
    Assert-CojvrNoReparse $Root
    $Manifest = Get-Content -LiteralPath (Join-Path $Root 'release-manifest.json') -Raw | ConvertFrom-Json
    if ($Manifest.schemaVersion -ne 1 -or $Manifest.manifestType -ne 'cojvr-release' -or
        -not (Test-CojvrReleaseVersion $Manifest.version) -or
        $Manifest.sourceCommit -isnot [string] -or $Manifest.sourceCommit -cnotmatch '\A[a-fA-F0-9]{40}\z' -or @($Manifest.files).Count -lt 1) {
        throw 'Unsupported release manifest.'
    }
    $Seen = @{}
    foreach ($Entry in $Manifest.files) {
        $Relative = [string]$Entry.path
        if ($Relative -notmatch '^[A-Za-z0-9_.-]+(/[A-Za-z0-9_.-]+)*$' -or
            @($Relative.Split('/') | Where-Object { $_ -eq '.' -or $_ -eq '..' }).Count -ne 0 -or
            $Relative -eq 'release-manifest.json' -or $Seen.ContainsKey($Relative)) {
            throw "Invalid or duplicated release path '$Relative'."
        }
        $Seen[$Relative] = $Entry
        $File = Join-Path $Root $Relative
        if (-not (Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing packaged file '$Relative'. Extract the complete ZIP again." }
        Assert-CojvrNoReparse $File
        if ([string]$Entry.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or
            (Get-Item -LiteralPath $File).Length -ne [long]$Entry.size -or
            (Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Entry.sha256) {
            throw "Packaged file '$Relative' failed verification. Download/extract the release again."
        }
    }
    foreach ($Required in @('cojvr.ps1','cojvr-gui.ps1','release_common.ps1','CoJ-VR.cmd',
        'payload/d3d9_native_stereo.dll','payload/openvr_api.dll',
        'payload/d3d9_native_stereo.build-manifest.json','payload/cojvr_openvr_input/actions.json',
        'dependencies/python/python.exe','dependencies/vc_redist.x86.exe',
        'tools/stage_d3d9_proxy.ps1','tools/unstage_d3d9_proxy.ps1',
        'tools/coj_executable_identity.ps1','tools/deployment_transaction.ps1','tools/coj_video_profile.ps1','tools/set_hmd_camera_control.ps1',
        'tools/coj_resolution_settings.ps1','tools/coj_resolution_session.ps1','tools/coj_resolution_profiles.py',
        'tools/cojvr_openvr_resolution_query.exe','tools/cojvr_d3d9_resolution_limits.exe','tools/openvr_api.dll')) {
        if (-not $Seen.ContainsKey($Required)) { throw "Release inventory omits required file '$Required'." }
    }
    foreach ($Item in Get-ChildItem -LiteralPath $Root -Recurse -Force) {
        if (($Item.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) { throw 'Release contains linked content.' }
        if (-not $Item.PSIsContainer) {
            $Relative = $Item.FullName.Substring($Root.Length).Replace('\','/')
            if ($Relative -ne 'release-manifest.json' -and -not $Seen.ContainsKey($Relative)) {
                throw "Uninventoried release file '$Relative'. Extract into a new empty folder."
            }
        }
    }
    # The installer records both identities in its recovery journal. Reject
    # disagreements before any existing installation or runtime is changed.
    $BuildPath = Join-Path $Root 'payload/d3d9_native_stereo.build-manifest.json'
    try { $Build = Get-Content -LiteralPath $BuildPath -Raw | ConvertFrom-Json -ErrorAction Stop }
    catch { throw 'Invalid portable build manifest. Extract the complete release again.' }
    if (($Build.schemaVersion -isnot [int] -and $Build.schemaVersion -isnot [long]) -or $Build.schemaVersion -ne 1 -or
        $Build.manifestType -isnot [string] -or $Build.manifestType -cne 'cojvr-build' -or
        $Build.manifestId -isnot [string] -or $Build.manifestId -cnotmatch '\A[A-Fa-f0-9]{64}\z' -or
        $Build.source.headCommit -isnot [string] -or $Build.source.headCommit -cnotmatch '\A[A-Fa-f0-9]{40}\z' -or
        $Build.source.headCommit -ine $Manifest.sourceCommit -or
        $Build.build.configuration -isnot [string] -or $Build.build.configuration -cne 'Release' -or
        $Build.build.platform -isnot [string] -or $Build.build.platform -cne 'Win32' -or
        $Build.build.diagnosticMode -isnot [string] -or $Build.build.diagnosticMode -cne 'd3d9_native_stereo') {
        throw 'Portable build identity does not match the release manifest or the required Release/Win32 native stereo target.'
    }
    # Cross-check the portable artifact inventory against the already verified
    # package inventory. Staging must not be the first to discover a bad build.
    $ExpectedArtifacts = @{
        'd3d9_native_stereo.dll'='proxy'; 'openvr_api.dll'='openvr_runtime'
        'cojvr_openvr_resolution_query.exe'='resolution_helper'; 'cojvr_d3d9_resolution_limits.exe'='resolution_helper'
        'cojvr_openvr_input/actions.json'='openvr_action_manifest'
        'cojvr_openvr_input/bindings/psvr2_sense.json'='openvr_binding_psvr2_sense'
    }
    foreach ($Relative in $Seen.Keys) {
        if ($Relative -like 'payload/cojvr_openvr_input/*') {
            $Name = $Relative.Substring('payload/'.Length)
            if ($Name -cne 'cojvr_openvr_input/actions.json' -and
                $Name -cnotmatch '\Acojvr_openvr_input/bindings/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_-]+\.json\z') {
                throw 'Invalid packaged OpenVR input artifact path.'
            }
            if (-not $ExpectedArtifacts.ContainsKey($Name)) { $ExpectedArtifacts[$Name] = 'openvr_binding' }
        }
    }
    $MatchedArtifacts = @{}
    foreach ($Artifact in $Build.artifacts) {
        $Name = $Artifact.fileName
        if ($Name -isnot [string] -or -not $ExpectedArtifacts.ContainsKey($Name) -or
            $MatchedArtifacts.ContainsKey($Name) -or $Artifact.role -isnot [string] -or
            $Artifact.role -cne $ExpectedArtifacts[$Name]) { throw 'Invalid or duplicated portable build artifact.' }
        $Relative = if ($Artifact.role -eq 'resolution_helper') { 'tools/' + $Name } else { 'payload/' + $Name }
        if (-not $Seen.ContainsKey($Relative) -or $Artifact.sha256 -isnot [string] -or
            $Artifact.sha256 -cnotmatch '\A[A-Fa-f0-9]{64}\z' -or $Artifact.sha256 -ine $Seen[$Relative].sha256 -or
            ($Artifact.size -isnot [int] -and $Artifact.size -isnot [long]) -or $Artifact.size -ne $Seen[$Relative].size) {
            throw "Portable build artifact '$Relative' differs from the verified release inventory."
        }
        $MatchedArtifacts[$Name] = $true
    }
    if ($MatchedArtifacts.Count -ne $ExpectedArtifacts.Count) { throw 'Portable build artifact inventory is incomplete.' }
    # Older build manifests may omit the separate input inventory. When present,
    # it must describe exactly the same files as the verified native artifacts.
    if ($Build.PSObject.Properties['openVrInputManifest']) {
        $InputInventory = $Build.openVrInputManifest
        $ExpectedInputs = @($ExpectedArtifacts.Keys | Where-Object { $_ -like 'cojvr_openvr_input/*' })
        if ($null -eq $InputInventory -or
            ($InputInventory.schemaVersion -isnot [int] -and $InputInventory.schemaVersion -isnot [long]) -or
            $InputInventory.schemaVersion -ne 1 -or @($InputInventory.files).Count -ne $ExpectedInputs.Count) {
            throw 'Invalid or incomplete portable OpenVR input inventory.'
        }
        $MatchedInputs = @{}
        foreach ($InputFile in $InputInventory.files) {
            $Name = 'cojvr_openvr_input/' + $InputFile.path
            if ($InputFile.path -isnot [string] -or $Name -cnotin $ExpectedInputs -or $MatchedInputs.ContainsKey($Name) -or
                $InputFile.sha256 -isnot [string] -or $InputFile.sha256 -cnotmatch '\A[A-Fa-f0-9]{64}\z' -or
                $InputFile.sha256 -ine $Seen['payload/' + $Name].sha256) {
                throw 'Portable OpenVR input inventory differs from the verified release inventory.'
            }
            $MatchedInputs[$Name] = $true
        }
    }
    return $Manifest
}
function Assert-CojvrPublicOwnership([string]$GameDirectory) {
    Assert-CojvrNoReparse $GameDirectory
    foreach ($Name in @('.cojvr-d3d9-stage.json','.cojvr-deployment-transaction.json')) {
        if ((Test-Path -LiteralPath (Join-Path $GameDirectory $Name)) -and
            -not (Test-Path -LiteralPath (Join-Path $GameDirectory '.cojvr-public-install.json'))) {
            throw 'A developer candidate or foreign deployment is active. Restore it with its original workflow first.'
        }
    }
    $Path = Join-Path $GameDirectory '.cojvr-public-install.json'
    if (Test-Path -LiteralPath $Path) {
        Assert-CojvrNoReparse $Path
        $State = Get-Content -LiteralPath $Path -Encoding UTF8 -Raw | ConvertFrom-Json
        if ($State.schemaVersion -ne 1 -or $State.manifestType -ne 'cojvr-public-install' -or
            $State.installId -isnot [string] -or $State.installId -cnotmatch '\A[A-Fa-f0-9]{32}\z' -or
            $State.buildManifestId -isnot [string] -or $State.buildManifestId -cnotmatch '\A[A-Fa-f0-9]{64}\z' -or
            $State.sourceCommit -isnot [string] -or $State.sourceCommit -cnotmatch '\A[A-Fa-f0-9]{40}\z' -or $State.phase -notin @('installing','installed') -or
            -not (Test-CojvrReleaseVersion $State.version) -or
            $State.runId -isnot [string] -or $State.runId -cnotmatch '\A[A-Za-z0-9][A-Za-z0-9._-]*\z' -or
            ($State.PSObject.Properties['pendingRunId'] -and ($State.pendingRunId -isnot [string] -or
                $State.pendingRunId -cnotmatch '\A[A-Za-z0-9][A-Za-z0-9._-]*\z'))) { throw 'Invalid public installation recovery state. Preserve backups.' }
        return $State
    }
    return $null
}
function Assert-CojvrPublicGame([string]$GameDirectory, [switch]$Installed) {
    # One exact-build catalog for developer and player workflows.
    $IdentityHelper = Join-Path $PSScriptRoot 'tools/coj_executable_identity.ps1'
    if (-not (Test-Path -LiteralPath $IdentityHelper)) {
        $IdentityHelper = Join-Path (Split-Path $PSScriptRoot -Parent) 'tools/coj_executable_identity.ps1'
    }
    . $IdentityHelper
    Assert-CojvrNoReparse $GameDirectory
    $Executable = Join-Path $GameDirectory 'CoJ.exe'
    if ($Installed -and (Test-Path -LiteralPath (Join-Path $GameDirectory 'CoJ.cojvr-backup.exe'))) {
        $Executable = Join-Path $GameDirectory 'CoJ.cojvr-backup.exe'
    }
    Assert-CojvrNoReparse $Executable
    $Build = Get-CoJExactExecutableBuild (Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash
    if ($null -eq $Build) { throw 'Unsupported or modified CoJ.exe. Only the verified Steam and experimental GOG (2006) builds are admitted.' }
    $Expected = @{
        'CoJ.exe'=$Build.Original
        'ChromeEngine3.dll'='DB69BC35919FE57187766771A2452ACA11090474F6D63DF1A85A80EDED131EC8'
        'code.pak'='F9DB47C166E03F23E37CBCDFD5344E4AD4C5C9134F35E8F6DCDF66DB7E71CE12'
        'Data0.pak'=$Build.Data0
    }
    Assert-CojvrNoReparse $GameDirectory
    foreach ($Name in $Expected.Keys) {
        $Path = Join-Path $GameDirectory $Name
        if ($Installed -and $Name -ne 'ChromeEngine3.dll') {
            $BackupName = @{ 'CoJ.exe'='CoJ.cojvr-backup.exe';'code.pak'='code.cojvr-backup.pak';'Data0.pak'='Data0.cojvr-backup.pak' }[$Name]
            if (Test-Path -LiteralPath (Join-Path $GameDirectory $BackupName)) { $Path = Join-Path $GameDirectory $BackupName }
        }
        if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Required game file '$Name' is missing. Run the original D3D9 game once first." }
        Assert-CojvrNoReparse $Path
        if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected[$Name]) {
            throw "Unsupported or modified '$Name'. The installer requires matching original files from the verified Steam or experimental GOG CoJ (2006) build."
        }
    }
    foreach ($Item in Get-ChildItem -LiteralPath $GameDirectory -Force) {
        if ($Item.Name -like '*cojvr*' -or $Item.Name -in @('d3d9.dll','openvr_api.dll')) { Assert-CojvrNoReparse $Item.FullName }
    }
    return $Build
}
function Get-CojvrPublicGameCandidates([string[]]$SteamRoots = @(), [string[]]$GogRoots = @()) {
    # Explicit fixture roots keep discovery deterministic in host tests.
    if (-not $PSBoundParameters.ContainsKey('GogRoots') -and $SteamRoots.Count -eq 0) {
        foreach ($Key in @('HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1909524379',
                            'HKLM:\SOFTWARE\GOG.com\Games\1909524379',
                            'HKCU:\Software\GOG.com\Games\1909524379')) {
            $Entry = Get-ItemProperty -LiteralPath $Key -ErrorAction SilentlyContinue
            if ($null -ne $Entry -and $Entry.PSObject.Properties['path'] -and $Entry.path) { $GogRoots += $Entry.path }
        }
        foreach ($Base in @($env:ProgramFiles,${env:ProgramFiles(x86)},'C:\GOG Games')) {
            if ($Base) {
                $GogRoots += (Join-Path $Base 'GOG Galaxy/Games/Call of Juarez')
                $GogRoots += (Join-Path $Base 'Call of Juarez')
            }
        }
    }
    # Steam AppID 3020 is Call of Juarez (2006). Read its appmanifest because
    # Steam lets users rename the installation folder or move libraries.
    if ($SteamRoots.Count -eq 0) {
        foreach ($Key in @('HKCU:\Software\Valve\Steam','HKLM:\SOFTWARE\Valve\Steam','HKLM:\SOFTWARE\WOW6432Node\Valve\Steam')) {
            $Steam = Get-ItemProperty -LiteralPath $Key -ErrorAction SilentlyContinue
            if ($null -ne $Steam) { $SteamRoots += @($Steam.SteamPath, $Steam.InstallPath) | Where-Object { $_ } }
        }
        if (${env:ProgramFiles(x86)}) { $SteamRoots += (Join-Path ${env:ProgramFiles(x86)} 'Steam') }
        if ($env:ProgramFiles) { $SteamRoots += (Join-Path $env:ProgramFiles 'Steam') }
    }
    $Libraries = @()
    foreach ($SteamRoot in $SteamRoots) {
        if ([string]::IsNullOrWhiteSpace($SteamRoot) -or -not (Test-Path -LiteralPath $SteamRoot -PathType Container)) { continue }
        $Libraries += $SteamRoot
        $Vdf = Join-Path $SteamRoot 'steamapps/libraryfolders.vdf'
        if (Test-Path -LiteralPath $Vdf -PathType Leaf) {
            try {
                foreach ($Match in [regex]::Matches([IO.File]::ReadAllText($Vdf), '"path"\s*"([^"]+)"')) {
                    $Libraries += $Match.Groups[1].Value.Replace('\\','\')
                }
            } catch [IO.IOException] { } # Fall back to primary Steam library.
        }
    }
    $Seen = @{}
    foreach ($Library in $Libraries | Select-Object -Unique) {
        if (-not (Test-Path -LiteralPath $Library -PathType Container)) { continue }
        $SteamApps = Join-Path $Library 'steamapps'
        $Dirs = @('Call of Juarez') # Legacy installs without a Steam appmanifest.
        $Manifest = Join-Path $SteamApps 'appmanifest_3020.acf'
        if (Test-Path -LiteralPath $Manifest -PathType Leaf) {
            try {
                $Match = [regex]::Match([IO.File]::ReadAllText($Manifest), '"installdir"\s*"([^"]+)"')
                if ($Match.Success) {
                    $Name = $Match.Groups[1].Value
                    if ($Name -and $Name -notin @('.','..') -and $Name -notmatch '[\\/:]' ) { $Dirs = @($Name) + $Dirs }
                }
            } catch [IO.IOException] { }
        }
        foreach ($Dir in $Dirs) {
            $Candidate = Join-Path $SteamApps (Join-Path 'common' $Dir)
            if ((Test-Path -LiteralPath (Join-Path $Candidate 'CoJ.exe') -PathType Leaf) -and
                (Test-Path -LiteralPath (Join-Path $Candidate 'ChromeEngine3.dll') -PathType Leaf)) {
                $Path = [IO.Path]::GetFullPath($Candidate)
                $Seen[$Path] = $Path
            }
        }
    }
    foreach ($Candidate in $GogRoots) {
        if ([string]::IsNullOrWhiteSpace($Candidate)) { continue }
        if ((Test-Path -LiteralPath (Join-Path $Candidate 'CoJ.exe') -PathType Leaf) -and
            (Test-Path -LiteralPath (Join-Path $Candidate 'ChromeEngine3.dll') -PathType Leaf)) {
            $Path = [IO.Path]::GetFullPath($Candidate).TrimEnd('\')
            $Seen[$Path] = $Path
        }
    }
    @($Seen.Values | Sort-Object)
}
function Resolve-CojvrPublicGame([string]$GameDirectory,[string[]]$SteamRoots = @(),[string[]]$GogRoots = @()) {
    if (-not [string]::IsNullOrWhiteSpace($GameDirectory)) {
        $Path = [IO.Path]::GetFullPath($GameDirectory.Trim().Trim('"'))
        if (-not (Test-Path -LiteralPath $Path -PathType Container)) { throw "Game directory does not exist: '$Path'." }
        return $Path
    }
    $Search = @{SteamRoots=$SteamRoots}
    if ($PSBoundParameters.ContainsKey('GogRoots')) { $Search.GogRoots=$GogRoots }
    $Candidates = @(Get-CojvrPublicGameCandidates @Search)
    if ($Candidates.Count -eq 1) { return $Candidates[0] }
    if ($Candidates.Count -gt 1) { throw 'Multiple Call of Juarez installs found. Select the intended folder explicitly.' }
    throw 'Call of Juarez (2006) was not found in Steam or GOG installations. Select the folder containing CoJ.exe.'
}
function ConvertFrom-CojvrReportBytes([byte[]]$Bytes) {
    $Buffer = [IO.MemoryStream]::new($Bytes, $false)
    try {
        $Reader = [IO.StreamReader]::new($Buffer)
        try { return $Reader.ReadToEnd() } finally { $Reader.Dispose() }
    } finally { $Buffer.Dispose() }
}

function Read-CojvrReportAttachment([string]$Path, [int]$Limit = 4MB, [switch]$Fault, [switch]$Log) {
    try { Assert-CojvrNoReparse $Path }
    catch { return @{status='omitted';reason='invalid_path'} }

    try {
        $Stream = [IO.File]::Open($Path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
        try {
            $Length = $Stream.Length
            if ($Fault -and $Length -gt $Limit) { return @{status='omitted';reason='too_large';sourceBytes=$Length} }
            $Offset = [Math]::Max(0L, $Length - $Limit)
            $Prefix = ''
            $StartsOnLine = $true
            $Reader = [IO.BinaryReader]::new($Stream)
            try {
                if ($Log -and $Offset -gt 0) {
                    # Look for a complete native start marker in the omitted prefix without saving it.
                    $PrefixBytes = $Reader.ReadBytes([int][Math]::Min($Offset, 64KB))
                    $Prefix = ConvertFrom-CojvrReportBytes $PrefixBytes
                    $Prefix = $Prefix.Substring(0, $Prefix.LastIndexOf("`n") + 1)
                    [void]$Stream.Seek($Offset - 1, [IO.SeekOrigin]::Begin)
                    $StartsOnLine = $Reader.ReadByte() -eq 10
                }
                [void]$Stream.Seek($Offset, [IO.SeekOrigin]::Begin)
                $Bytes = $Reader.ReadBytes([int]($Length - $Offset))
                if ($Bytes.Length -ne ($Length - $Offset)) { return @{status='omitted';reason='changed_during_read'} }
                $Text = ConvertFrom-CojvrReportBytes $Bytes
            } finally { $Reader.Dispose() }
        } finally { $Stream.Dispose() }
        return @{status='included';sourceBytes=$Length;truncated=($Offset -gt 0);omittedPrefixBytes=$Offset;
            text=$Text;prefix=$Prefix;startsOnLine=$StartsOnLine}
    } catch [IO.FileNotFoundException], [IO.DirectoryNotFoundException] {
        return @{status='omitted';reason='missing'}
    } catch [IO.IOException], [UnauthorizedAccessException] {
        return @{status='omitted';reason='unreadable'}
    }
}

function Get-CojvrReportRun([hashtable]$Attachment) {
    if ($Attachment.status -ne 'included' -or $Attachment.truncated -or $Attachment.text -notmatch '^\s*\{') { return }
    try { $Record = ConvertFrom-Json -InputObject $Attachment.text -ErrorAction Stop } catch { return }
    $RunId = $Record.PSObject.Properties['runId']
    $BuildId = $Record.PSObject.Properties['buildManifestId']
    if ($null -ne $RunId -and $RunId.Value -is [string] -and $RunId.Value -cmatch '\A[A-Za-z0-9._-]{1,128}\z' -and
        $null -ne $BuildId -and $BuildId.Value -is [string] -and $BuildId.Value -cmatch '\A[A-Za-z0-9._-]{1,128}\z') {
        return @{runId=$RunId.Value;buildManifestId=$BuildId.Value;start=$null}
    }
}

function Get-CojvrReportRunStart([hashtable]$Run, [hashtable]$Log) {
    if ($Log.status -ne 'included') { return }
    $Pattern = '(?m)^run_start: run_id=' + [regex]::Escape($Run.runId) +
        ' build_manifest_id=' + [regex]::Escape($Run.buildManifestId) + ' pid=([1-9][0-9]{0,9})\r?$'
    $Tail = $Log.text
    if (-not $Log.startsOnLine) {
        $FirstNewline = $Tail.IndexOf("`n")
        $Tail = if ($FirstNewline -ge 0) { $Tail.Substring($FirstNewline + 1) } else { '' }
    }
    $StartMatches = @([regex]::Matches($Log.prefix, $Pattern)) + @([regex]::Matches($Tail, $Pattern))
    $ProcessId = [uint32]0
    if ($StartMatches.Count -eq 1 -and [uint32]::TryParse($StartMatches[0].Groups[1].Value, [ref]$ProcessId)) {
        return @{pid=$ProcessId}
    }
}

function Write-CojvrReportAttachment([hashtable]$Attachment, [string]$Destination, [string[]]$PrivatePaths) {
    if ($Attachment.status -eq 'included') {
        $Text = $Attachment.text
        foreach ($PrivatePath in $PrivatePaths) {
            $Text = [regex]::Replace($Text, [regex]::Escape($PrivatePath.Replace('\','\\')), '<local-path>', [Text.RegularExpressions.RegexOptions]::IgnoreCase)
            $Text = [regex]::Replace($Text, [regex]::Escape($PrivatePath), '<local-path>', [Text.RegularExpressions.RegexOptions]::IgnoreCase)
        }
        [IO.File]::WriteAllText($Destination, $Text, [Text.UTF8Encoding]::new($false))
        foreach ($Key in @('text','prefix','startsOnLine')) { $Attachment.Remove($Key) }
    }
}

function New-CojvrPublicReport {
    param([string]$GameDirectory, [string]$OutputDirectory, [string]$Version, [string]$SourceCommit)
    $GameDirectory = [IO.Path]::GetFullPath($GameDirectory)
    $OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
    Assert-CojvrNoReparse $GameDirectory
    Assert-CojvrNoReparse $OutputDirectory
    [void][IO.Directory]::CreateDirectory($OutputDirectory)
    $Name = 'cojvr-report-' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssZ') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8)
    $Zip = Join-Path $OutputDirectory ($Name + '.zip')
    $Scratch = Join-Path $OutputDirectory ($Name + '.partial')
    New-Item -ItemType Directory -Path $Scratch -ErrorAction Stop | Out-Null
    try {
        $Folder = Join-Path $Scratch 'content'
        [void][IO.Directory]::CreateDirectory($Folder)
        $PrivatePaths = @($GameDirectory, $env:USERPROFILE, $env:LOCALAPPDATA, $env:TEMP) |
            Where-Object { -not [string]::IsNullOrWhiteSpace($_) } | Sort-Object Length -Descending
        $Attachments = [ordered]@{}
        $Run = $null
        $InstalledIdentity = $null
        $Names = @('.cojvr-run.json','cojvr.log','callstack.txt','.cojvr-public-install.json','.cojvr-d3d9-stage.json','cojvr-native-stereo-summary.json')
        foreach ($SourceName in $Names) {
            $EntryName = $SourceName.TrimStart('.')
            $Attachment = Read-CojvrReportAttachment (Join-Path $GameDirectory $SourceName) -Log:($SourceName -eq 'cojvr.log')
            if ($SourceName -eq '.cojvr-run.json') { $Run = Get-CojvrReportRun $Attachment }
            if ($SourceName -eq 'cojvr.log' -and $null -ne $Run) { $Run.start = Get-CojvrReportRunStart $Run $Attachment }
            if ($SourceName -eq '.cojvr-public-install.json' -and $Attachment.status -eq 'included') {
                # The persisted recovery target may be in redirected Documents
                # outside all known local path prefixes.
                try {
                    if ($Attachment.truncated -or $Attachment.text -notmatch '^\s*\{') { throw 'Incomplete install journal.' }
                    $Install = ConvertFrom-Json -InputObject $Attachment.text -ErrorAction Stop
                    if ($Install.PSObject.Properties['version'] -and $Install.PSObject.Properties['sourceCommit'] -and
                        $Install.PSObject.Properties['buildManifestId'] -and (Test-CojvrReleaseVersion $Install.version) -and
                        $Install.sourceCommit -is [string] -and $Install.sourceCommit -cmatch '\A[A-Fa-f0-9]{40}\z' -and
                        $Install.buildManifestId -is [string] -and $Install.buildManifestId -cmatch '\A[A-Fa-f0-9]{64}\z') {
                        $InstalledIdentity = @{version=$Install.version;sourceCommit=$Install.sourceCommit;buildManifestId=$Install.buildManifestId}
                    }
                    $Install.PSObject.Properties.Remove('videoPath')
                    $Attachment.text = $Install | ConvertTo-Json -Depth 20
                } catch {
                    $Attachment = @{status='omitted';reason='invalid_install_journal';sourceBytes=$Attachment.sourceBytes;
                        truncated=$Attachment.truncated;omittedPrefixBytes=$Attachment.omittedPrefixBytes}
                }
            }
            Write-CojvrReportAttachment $Attachment (Join-Path $Folder $EntryName) $PrivatePaths
            $Attachments[$EntryName] = $Attachment
        }
        if ($null -ne $Run) {
            $RunPattern = '(?m)^run_id=' + [regex]::Escape($Run.runId) + '\r?$'
            $BuildPattern = '(?m)^build_manifest_id=' + [regex]::Escape($Run.buildManifestId) + '\r?$'
            $Faults = Get-ChildItem -LiteralPath $GameDirectory -Filter 'cojvr-render-fault-*.txt' -File |
                Where-Object { $_.Name -cmatch '\Acojvr-render-fault-[0-9]+\.txt\z' } |
                Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 4
            foreach ($Fault in $Faults) {
                $Attachment = Read-CojvrReportAttachment $Fault.FullName -Limit 16KB -Fault
                if ($Attachment.status -eq 'included' -and ($Attachment.text -cnotmatch $RunPattern -or $Attachment.text -cnotmatch $BuildPattern)) {
                    $Attachment = @{status='omitted';reason='identity_mismatch'}
                }
                Write-CojvrReportAttachment $Attachment (Join-Path $Folder $Fault.Name) $PrivatePaths
                $Attachments[$Fault.Name] = $Attachment
            }
        }
        $Info = @{schemaVersion=1;releaseVersion=$Version;createdUtc=[DateTime]::UtcNow.ToString('o');osVersion=[Environment]::OSVersion.Version.ToString();is64BitOperatingSystem=[Environment]::Is64BitOperatingSystem;headsetAcceptance='not_evaluated';note='Community report, not canonical validation. Inspect text for private information before attaching manually.';
            launcherSourceCommit=$(if ($SourceCommit -cmatch '\A[A-Fa-f0-9]{40}\z') {$SourceCommit} else {$null});
            installed=$InstalledIdentity;run=$Run;attachments=$Attachments}
        Write-CojvrPublicJson (Join-Path $Folder 'report.json') $Info
        try {
            Add-Type -AssemblyName System.IO.Compression.FileSystem -ErrorAction Stop
            $TemporaryZip = Join-Path $Scratch 'report.zip.partial'
            [IO.Compression.ZipFile]::CreateFromDirectory($Folder, $TemporaryZip)
            Assert-CojvrNoReparse $Zip
            # Publish the completed archive with a same-volume rename.
            [IO.File]::Move($TemporaryZip, $Zip)
        } catch { throw "Could not create the diagnostic ZIP. $($_.Exception.Message)" }
    } finally {
        try {
            Assert-CojvrNoReparse $Scratch
            [IO.Directory]::Delete($Scratch, $true)
        } catch { Write-Warning 'Could not remove temporary diagnostic files.' }
    }
    return $Zip
}
