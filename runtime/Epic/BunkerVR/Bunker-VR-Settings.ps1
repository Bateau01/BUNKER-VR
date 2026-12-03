# Launch-time user_settings.cfg calibration for Bunker VR.
# Port of SOMA VR 1.1.1 runtime/SOMA-VR-Settings.ps1 (same forced keys, same
# validate-all / backup / verify-after-write mechanics), adapted to Bunker:
# - the profile folder comes from MainSaveFolder of the init file in use
#   (config/main_init.cfg -> Main, BunkerVR/testrange_init.xml -> BunkerVR_TestRange);
# - Bunker's FullScreen and Vsync are strings with a third state ("borderless",
#   "adaptive"); the native lowercase "false" is written (windowed, vsync off);
# - Accessibility.AimAssist is forced to 0: native aim assist steers the view
#   in the gun aim states, and VR never rotates the view without input;
# - Steam uses account-named profiles. The verified Epic/GOG executable
#   reads Default_user_settings.cfg, including when Steam shares its Main folder.
# Every other section and attribute, including <BunkerVR>, is kept as it was.
# VR retains 120 Hz when selected and otherwise uses the native 60 Hz default.

function Get-BunkerVrMonitorSize([string]$Launcher,[int]$MonitorIndex = -1) {
    $output = @(& $Launcher --display-mode "$MonitorIndex")
    if ($LASTEXITCODE -ne 0 -or $output.Count -ne 1) { throw 'Cannot determine the selected monitor pixel resolution. No settings changed.' }
    $parts = ([string]$output[0]).Trim() -split ' ',4
    if ($parts.Count -ne 4) { throw 'Cannot determine the selected monitor pixel resolution. No settings changed.' }
    $width = [int]$parts[0]; $height = [int]$parts[1]
    if ($width -lt 640 -or $height -lt 480) { throw 'Cannot determine the selected monitor pixel resolution. No settings changed.' }
    [pscustomobject]@{ Width=$width; Height=$height; RefreshRate=[int]$parts[2]; Device=$parts[3] }
}

function New-BunkerVrSettingsDocument([string]$Text) {
    # HPL configuration files are XML fragments, with multiple top-level elements.
    $xml = New-Object System.Xml.XmlDocument
    $xml.PreserveWhitespace = $true
    $xml.XmlResolver = $null
    $xml.LoadXml('<BunkerSettings>' + $Text + '</BunkerSettings>')
    ,$xml
}

# The one list of what the launcher forces, as {section: {key: value}}. Every flat-game
# section here (all but <BunkerVR>, the mod's own preferences) is what the uninstall puts back
# (Get-BunkerVrForcedFlatSettings -> the .vr-forced.json record -> installer Package.RestoreFlatSettings).
function Get-BunkerVrSettingsChanges([System.Xml.XmlDocument]$Xml,[int]$Width,[int]$Height,[bool]$KeepSSAO,[int]$RefreshRate=0) {
    $changes = [ordered]@{
        Screen=[ordered]@{Width="$Width";Height="$Height";FullScreen='false';Vsync='false'}
        Engine=[ordered]@{LimitFPS='false';SleepWhenOutOfFocus='false'}
        Input=[ordered]@{SmoothMouse='false'}
        Accessibility=[ordered]@{AimAssist='0'}
    }
    $engine = $xml.DocumentElement.SelectSingleNode('Engine')
    $vrPreferences = $xml.DocumentElement.SelectSingleNode('BunkerVR')
    $rate = if ($vrPreferences) { $vrPreferences.GetAttribute('PhysicsRate') }
    if ($rate -notin @('60','120') -and $engine) { $rate = $engine.GetAttribute('GameplayUpdateRate') }
    $changes.Engine.GameplayUpdateRate = if ($rate -eq '120') { '120' } else { '60' }
    # DEVMODE is the selected desktop mode, not the OpenXR headset rate.
    # Windows can report 0/1 for unspecified/default; preserve the saved value then.
    if ($RefreshRate -ge 20 -and $RefreshRate -le 1000) { $changes.Screen.RefreshRate = "$RefreshRate" }
    # R16 (user request): screen-space bloom and film grain are off in VR. The
    # native keys (MenuHandler options): Graphics.BloomActive, Graphics.FilmGrainActive
    # (booleans, native lowercase). Depth of field has no off value in this file
    # (Graphics.DepthOfFieldQuality is Low/Medium/High = 0/1/2); the mod keeps it
    # off at runtime instead (Effect_DoF patch), so that key is left unchanged.
    $changes.Graphics = [ordered]@{BloomActive='false';FilmGrainActive='false'}
    # User request (2026-11-29): forced at every VR launch (MenuHandler keys): Refraction off (every refractive
    # effect, incl. the fire/gas heat haze, copies the screen per eye), Smooth Particles off, Reflection Static
    # (menu value 1: WorldReflection false + IrradianceSpecular true) and Sun Shadow Quality Low (menu value 1:
    # DirLightSliceNum = value + 1 = 2). Recorded like the other forced keys; uninstall restores the pre-VR values.
    $changes.Graphics.Refraction='false'
    $changes.Graphics.SoftParticles='false'
    $changes.Graphics.WorldReflection='false'
    $changes.Graphics.IrradianceSpecular='true'
    $changes.Graphics.DirLightSliceNum='2'
    # User request (2026-11-28): SMAA (the mod's per-eye SMAA, MenuHandler "SMAA" = VR_ConfigureAA 2) is the
    # default anti-aliasing for a new Bunker VR install. Applied on the profile's first VR launch (no FirstRunFit
    # yet) or when no anti-aliasing choice is saved at all (the native default is then FXAA); a choice the
    # player saved afterwards is never overridden. Uninstall restores the pre-VR value like the other keys.
    $graphics = $xml.DocumentElement.SelectSingleNode('Graphics')
    $firstVr = !$vrPreferences -or !$vrPreferences.HasAttribute('FirstRunFit')
    if ($firstVr -or !$graphics -or !$graphics.HasAttribute('AntiAliasing')) { $changes.Graphics.AntiAliasing = 'SMAA' }
    if ($firstVr) {
        $changes.BunkerVR = [ordered]@{FirstRunFit='0'}
    }
    if ($vrPreferences) {
        if ($vrPreferences.GetAttribute('HideBloom') -eq 'false') { $changes.Graphics.BloomActive='true' }
        if ($vrPreferences.GetAttribute('HideFilmGrain') -eq 'false') { $changes.Graphics.FilmGrainActive='true' }
    }
    if (!$KeepSSAO) { $changes.Graphics.SSAOActive = 'false' }
    ,$changes
}

function Convert-BunkerVrSettings([string]$Text,[int]$Width,[int]$Height,[bool]$KeepSSAO,[int]$RefreshRate=0) {
    if ($Width -lt 640 -or $Height -lt 480 -or $Width -gt 32768 -or $Height -gt 32768) { throw 'Invalid monitor dimensions.' }
    $xml = New-BunkerVrSettingsDocument $Text
    $changes = Get-BunkerVrSettingsChanges $xml $Width $Height $KeepSSAO $RefreshRate
    foreach ($section in $changes.Keys) {
        $nodes = @($xml.DocumentElement.SelectNodes($section))
        if ($nodes.Count -gt 1) { throw "Duplicate $section configuration section; refusing to guess." }
        if ($nodes.Count -eq 0) { $node = $xml.CreateElement($section); [void]$xml.DocumentElement.AppendChild($node) } else { $node = $nodes[0] }
        foreach ($key in $changes[$section].Keys) { $node.SetAttribute($key,$changes[$section][$key]) }
    }
    $xml.DocumentElement.InnerXml
}

# The flat-game keys and values one launch forces into $Text (<BunkerVR> excluded: VR-only preferences).
function Get-BunkerVrForcedFlatSettings([string]$Text,[int]$Width,[int]$Height,[bool]$KeepSSAO,[int]$RefreshRate=0) {
    $changes = Get-BunkerVrSettingsChanges (New-BunkerVrSettingsDocument $Text) $Width $Height $KeepSSAO $RefreshRate
    foreach ($section in $changes.Keys) {
        if ($section -eq 'BunkerVR') { continue }
        foreach ($key in $changes[$section].Keys) { [pscustomobject]@{Section=$section;Key=$key;Value=[string]$changes[$section][$key]} }
    }
}

# User decision 2026-11-28 ("Restore originals"): uninstalling restores the flat settings the launcher
# forced to their pre-VR values. The launcher keeps, next to each settings file it prepares, a record
# <file>.vr-forced.json (the name never matches *_user_settings.cfg or the backup pattern):
#   Schema 1; Settings (file name); GameDirectory (the game folder whose launcher forced them; the
#   installer restores only records of the folder it removes); Forced [{Section,Key,Value}] (every key
#   forced in this VR period, with the value last forced); PreVrBackup (the first .vr-backup- of this
#   period, i.e. the file before the first VR change); PreVrAbsent (the launcher created the file, so
#   there is no pre-VR file: the uninstall restores the game's default values, DefaultUserSettings of
#   config/main_init.cfg, the same seed the launcher created the file from); Since (period start after a restore, backup-stamp format); Restored
#   (set by the installer when it restored; the next launch then starts a new period).
function Get-BunkerVrForcedRecordPath([string]$SettingsPath) { $SettingsPath + '.vr-forced.json' }

function Read-BunkerVrForcedRecord([string]$SettingsPath) {
    $path = Get-BunkerVrForcedRecordPath $SettingsPath
    if (![IO.File]::Exists($path)) { return $null }
    try { $record = [IO.File]::ReadAllText($path) | ConvertFrom-Json } catch { Write-Warning ('Unreadable VR-forced settings record replaced: ' + $path); return $null }
    if (!$record -or $record.Schema -ne 1 -or $record.Settings -cne [IO.Path]::GetFileName($SettingsPath)) { Write-Warning ('Invalid VR-forced settings record replaced: ' + $path); return $null }
    $record
}

#   Fallback (true only on a record Write-BunkerVrFallbackForcedRecords derived at uninstall, with no launch
#   record: the keys this launcher version would force now; the next launch replaces the flag).
function Update-BunkerVrForcedRecord([string]$SettingsPath,[string]$GameDirectory,$Forced,[bool]$CreatedByLauncher=$false,[switch]$Fallback) {
    $name = [IO.Path]::GetFileName($SettingsPath)
    $directory = Split-Path -Parent $SettingsPath
    $recordPath = Get-BunkerVrForcedRecordPath $SettingsPath
    $existing = Read-BunkerVrForcedRecord $SettingsPath
    $game = [IO.Path]::GetFullPath($GameDirectory)
    if ($game.Length -gt [IO.Path]::GetPathRoot($game).Length) { $game = $game.TrimEnd('\','/') }
    $previous = @()
    if ($existing -and !$existing.Restored) {
        $record = [ordered]@{Schema=1;Settings=$name;GameDirectory=$game;PreVrBackup=$existing.PreVrBackup;PreVrAbsent=[bool]$existing.PreVrAbsent;Since=$existing.Since;Restored=$null}
        $previous = @($existing.Forced)
    } else {
        # A new VR period: the first launch ever (older backups, if any, were made by earlier VR launches,
        # so the oldest is the pre-VR one), or the first launch after the installer restored the file.
        $since = if ($existing) { [string]$existing.Restored } else { $null }
        $record = [ordered]@{Schema=1;Settings=$name;GameDirectory=$game;PreVrBackup=$null;PreVrAbsent=$CreatedByLauncher;Since=$since;Restored=$null}
    }
    if (!$record.PreVrAbsent -and !$record.PreVrBackup) {
        $pattern = '^' + [regex]::Escape($name) + '\.vr-backup-([0-9]{8}T[0-9]{9})-[0-9a-f]{32}$'
        $first = @(Get-ChildItem -LiteralPath $directory -File | Where-Object { $_.Name -match $pattern -and (!$record.Since -or [string]::CompareOrdinal($Matches[1],[string]$record.Since) -ge 0) } | Sort-Object Name | Select-Object -First 1)
        if ($first.Count) { $record.PreVrBackup = $first[0].Name }
    }
    $forcedNow = @($Forced)
    $merged = @(foreach ($entry in $previous) {
        if (!$entry -or !$entry.Section -or !$entry.Key) { continue }
        if (@($forcedNow | Where-Object { $_.Section -ceq $entry.Section -and $_.Key -ceq $entry.Key }).Count) { continue }
        [pscustomobject]@{Section=[string]$entry.Section;Key=[string]$entry.Key;Value=[string]$entry.Value}
    }) + @($forcedNow | ForEach-Object { [pscustomobject]@{Section=$_.Section;Key=$_.Key;Value=$_.Value} })
    # R88l: records written by 1.00-R26KB..R26KI derived the keys from the already-updated text, so the
    # first-launch SMAA default (Graphics.AntiAliasing) is missing from them. Add it when the pre-VR baseline
    # (the PreVrBackup, or the game defaults when the launcher created the file) is not SMAA. The installer
    # only reverts a key whose current value still equals the recorded one, so a later player choice is kept.
    if (!$Fallback -and !@($merged | Where-Object { $_.Section -ceq 'Graphics' -and $_.Key -ceq 'AntiAliasing' }).Count) {
        $baselineAa = $null
        if ($record.PreVrBackup -and [IO.File]::Exists((Join-Path $directory $record.PreVrBackup))) {
            try {
                $baseline = (New-BunkerVrSettingsDocument ([IO.File]::ReadAllText((Join-Path $directory $record.PreVrBackup)))).DocumentElement.SelectSingleNode('Graphics')
                $baselineAa = if ($baseline -and $baseline.HasAttribute('AntiAliasing')) { $baseline.GetAttribute('AntiAliasing') } else { '' }
            } catch { $baselineAa = $null }
        } elseif ($record.PreVrAbsent) { $baselineAa = '' }
        if ($null -ne $baselineAa -and $baselineAa -cne 'SMAA') { $merged += [pscustomobject]@{Section='Graphics';Key='AntiAliasing';Value='SMAA'} }
    }
    $record.Forced = $merged
    if ($Fallback) { $record.Fallback = $true }
    $text = ConvertTo-Json -InputObject $record -Depth 4
    if ([IO.File]::Exists($recordPath) -and [IO.File]::ReadAllText($recordPath) -ceq $text) { return }
    $temp = Join-Path $directory ('bvr-' + [Guid]::NewGuid().ToString('N') + '.tmp')
    try {
        [IO.File]::WriteAllText($temp,$text,(New-Object Text.UTF8Encoding($false)))
        if ([IO.File]::Exists($recordPath)) { [IO.File]::Replace($temp,$recordPath,[NullString]::Value) } else { [IO.File]::Move($temp,$recordPath) }
    } finally { if ([IO.File]::Exists($temp)) { try { [IO.File]::Delete($temp) } catch {} } }
}

# A file given with -SettingsPath can be anywhere, so the uninstall cannot find its record by scanning the
# profile folder. The launcher lists it in <game>\BunkerVR\settings-paths.json (Schema 1, Files = full paths);
# the installer (Package.RestoreFlatSettings) restores those records too and deletes this list afterwards.
function Get-BunkerVrRecordedSettingsListPath([string]$GameDirectory) { Join-Path (Join-Path $GameDirectory 'BunkerVR') 'settings-paths.json' }

function Add-BunkerVrRecordedSettingsPath([string]$GameDirectory,[string]$SettingsPath) {
    $listPath = Get-BunkerVrRecordedSettingsListPath $GameDirectory
    $full = [IO.Path]::GetFullPath($SettingsPath)
    $files = @()
    if ([IO.File]::Exists($listPath)) {
        $list = [IO.File]::ReadAllText($listPath) | ConvertFrom-Json
        if ($list -and $list.Schema -eq 1) { $files = @($list.Files | Where-Object { $_ }) }
    }
    if (@($files | Where-Object { [string]::Equals([string]$_,$full,[StringComparison]::OrdinalIgnoreCase) }).Count) { return }
    $text = ConvertTo-Json -InputObject ([ordered]@{Schema=1;Files=@($files + $full)}) -Depth 3
    $directory = Split-Path -Parent $listPath
    [void][IO.Directory]::CreateDirectory($directory)
    $temp = Join-Path $directory ('bvr-' + [Guid]::NewGuid().ToString('N') + '.tmp')
    try {
        [IO.File]::WriteAllText($temp,$text,(New-Object Text.UTF8Encoding($false)))
        if ([IO.File]::Exists($listPath)) { [IO.File]::Replace($temp,$listPath,[NullString]::Value) } else { [IO.File]::Move($temp,$listPath) }
    } finally { if ([IO.File]::Exists($temp)) { try { [IO.File]::Delete($temp) } catch {} } }
}

# Uninstall fallback for settings files a VR launch prepared before launches wrote records (installer
# Package.Remove runs this with this build's copy of the script while the installed injector still exists).
# For each *_user_settings.cfg in $Profile without a record but with a .vr-backup- (only VR launches make
# those): the oldest backup is taken as the pre-VR file and the record lists what THIS launcher would force
# now (Get-BunkerVrSettingsChanges: current display, default monitor, -KeepSSAO off). The restore then reverts
# only keys whose current value still equals that. Residual risk: monitor-dependent keys (Screen.Width,
# Height, RefreshRate) match only when the display is the one the VR launches used, otherwise they stay at
# the VR values; a value the player chose that happens to equal the forced one is reverted too.
# An oldest backup that already holds the VR values was itself prepared by VR (a file the offline launcher
# created): the game's default settings are then the baseline for the offline profile, otherwise skipped.
function Write-BunkerVrFallbackForcedRecords([string]$GameDirectory,[string]$Launcher,[string]$Profile,[int]$MonitorIndex=-1) {
    if (!$Profile -or !(Test-Path -LiteralPath $Profile -PathType Container)) { return }
    $files = @(Get-ChildItem -LiteralPath $Profile -File | Where-Object { $_.Name -match '^.+_user_settings\.cfg$' -and ![IO.File]::Exists((Get-BunkerVrForcedRecordPath $_.FullName)) } | Sort-Object Name)
    $display = $null
    $offline = $null
    $core = @('Screen.FullScreen','Screen.Vsync','Engine.LimitFPS','Engine.SleepWhenOutOfFocus','Input.SmoothMouse')
    foreach ($file in $files) {
        try {
            $pattern = '^' + [regex]::Escape($file.Name) + '\.vr-backup-[0-9]{8}T[0-9]{9}-[0-9a-f]{32}$'
            $backups = @(Get-ChildItem -LiteralPath $Profile -File | Where-Object { $_.Name -match $pattern } | Sort-Object Name)
            if (!$backups.Count) { Write-Output ($file.Name + ': no record of VR-forced settings and no settings backup; left unchanged.'); continue }
            if (!$display) { $display = Get-BunkerVrMonitorSize $Launcher $MonitorIndex }
            $text = [IO.File]::ReadAllText($file.FullName)
            $forced = @(Get-BunkerVrForcedFlatSettings $text $display.Width $display.Height $false $display.RefreshRate)
            $oldest = [IO.File]::ReadAllText($backups[0].FullName)
            $prepared = @(Get-BunkerVrForcedFlatSettings $oldest $display.Width $display.Height $false $display.RefreshRate | Where-Object { $core -contains ($_.Section + '.' + $_.Key) })
            $oldXml = New-BunkerVrSettingsDocument $oldest
            $alreadyVr = @($prepared | Where-Object { $node = $oldXml.DocumentElement.SelectSingleNode($_.Section); $node -and $node.HasAttribute($_.Key) -and $node.GetAttribute($_.Key) -ceq $_.Value }).Count -eq $core.Count
            $created = $false
            if ($alreadyVr) {
                if ($file.Name -ceq 'Default_user_settings.cfg' -and $null -eq $offline) {
                    $exe = Join-Path $GameDirectory 'AmnesiaTheBunker.exe'
                    $offline = (Get-FileHash -LiteralPath $exe -Algorithm SHA256 -ErrorAction Stop).Hash -eq '377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5'
                }
                if ($file.Name -cne 'Default_user_settings.cfg' -or !$offline) {
                    Write-Output ($file.Name + ': no record of VR-forced settings, and the oldest backup ' + $backups[0].Name + ' already holds the VR settings (no pre-VR copy); left unchanged.'); continue
                }
                $created = $true
            }
            Update-BunkerVrForcedRecord $file.FullName $GameDirectory $forced $created -Fallback
            $source = if ($created) { 'the game defaults (the offline launcher created this file)' } else { 'the oldest backup ' + $backups[0].Name }
            Write-Output ($file.Name + ': no record from a VR launch; restoring the settings this launcher forces (display ' + $display.Width + 'x' + $display.Height + ' ' + $display.RefreshRate + ' Hz) from ' + $source + '.')
        } catch { Write-Output ($file.Name + ': fallback record not written (' + $_.Exception.Message + '); left unchanged.') }
    }
}

function Get-BunkerVrProfileDirectory([string]$GameDirectory,[string]$InitConfig='config\main_init.cfg') {
    $path = if ([IO.Path]::IsPathRooted($InitConfig)) { $InitConfig } else { Join-Path $GameDirectory $InitConfig }
    $text = [IO.File]::ReadAllText($path)
    if ($text -notmatch 'MainSaveFolder\s*=\s*"([^"]+)"') { throw 'MainSaveFolder is missing in the selected configuration.' }
    $folder = $Matches[1]
    if ([IO.Path]::IsPathRooted($folder) -or $folder -match '(^|[\\/])\.\.([\\/]|$)' -or $folder.Contains(':')) { throw 'Invalid native profile directory.' }
    # Only the main profile's VR settings repair uses the installer override.
    # HPL resolves saves, the native log and the separate range profile itself.
    if ($folder -eq 'Main') {
        $receipt = Join-Path $GameDirectory '.bunker-vr-installer/receipt.json'
        if (Test-Path -LiteralPath $receipt -PathType Leaf) {
            $profile = ([IO.File]::ReadAllText($receipt) | ConvertFrom-Json).SettingsDirectory
            # R88i (audit: a recorded folder that no longer exists silently skipped the VR settings repair).
            if ($profile -and (Test-Path -LiteralPath $profile -PathType Container)) { return $profile }
            if ($profile) { Write-Warning ('The settings folder chosen in the installer no longer exists: ' + $profile + '. Using the Documents profile.') }
        }
    }
    $documents = [Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments,[Environment+SpecialFolderOption]::DoNotVerify)
    if (!$documents) { throw 'Windows Documents folder could not be located. Pass -SettingsPath to calibrate a specific file.' }
    Join-Path (Join-Path $documents 'My Games\Amnesia The Bunker') $folder
}

function Write-BunkerVrSettingsPlan($Plan) {
    $directory = Split-Path -Parent $Plan.Path
    $temp = Join-Path $directory ('bvr-' + [Guid]::NewGuid().ToString('N') + '.tmp')
    $stage = 'write the temporary settings file'
    try {
        [IO.File]::WriteAllText($temp,$Plan.Updated,(New-Object Text.UTF8Encoding($false)))
        if ($null -eq $Plan.Original) {
            $stage = 'create the first offline profile'
            [IO.File]::Move($temp,$Plan.Path)
            Write-Output ('Prepared first-launch settings: ' + $Plan.Path)
            return
        }
        $stage = 'replace the settings file and retain its backup'
        # The backup name does not end in _user_settings.cfg, so it is never
        # picked up as a profile file by the game or by the test-range copy.
        $backup = $Plan.Path + '.vr-backup-' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfff') + '-' + [Guid]::NewGuid().ToString('N')
        [IO.File]::Replace($temp,$Plan.Path,$backup)
        Write-Output ('Original settings backed up: ' + $backup)
        Write-Output ('Prepared settings: ' + $Plan.Path)
        # R88i (audit: a backup per changed launch, never pruned): keep the oldest backup (the settings before
        # the first VR launch) and the three newest.
        try {
            $pattern = '^' + [regex]::Escape([IO.Path]::GetFileName($Plan.Path)) + '\.vr-backup-[0-9]{8}T[0-9]{9}-[0-9a-f]{32}$'
            $backups = @(Get-ChildItem -LiteralPath $directory -File | Where-Object { $_.Name -match $pattern } | Sort-Object Name)
            # The backup the uninstall restores from is kept too (after a restore it is not the oldest).
            $record = Read-BunkerVrForcedRecord $Plan.Path 3>$null
            $restoreSource = if ($record -and !$record.Restored) { [string]$record.PreVrBackup } else { '' }
            if ($backups.Count -gt 4) { $backups[1..($backups.Count - 4)] | Where-Object { $_.Name -cne $restoreSource } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force } }
        } catch { Write-Warning ('Old settings backups were not pruned: ' + $_.Exception.Message) }
    } catch {
        $cause = $_.Exception.GetBaseException()
        $detail = 'Settings update failed while trying to ' + $stage + '. Destination: "' + $Plan.Path + '". Cause: ' + $cause.GetType().FullName + ' (HRESULT ' + $cause.HResult + '): ' + $cause.Message
        throw ($detail + "`nCheck that the Documents folder is available and writable. To launch without changing these settings, run Launch-Bunker-VR.cmd -SkipSettingsRepair; configure the required settings manually first.")
    } finally {
        if ([IO.File]::Exists($temp)) {
            try { [IO.File]::Delete($temp) } catch { Write-Warning ('Could not remove temporary settings file: ' + $temp) }
        }
    }
}

function Repair-BunkerVrSettings([string]$GameDirectory,[string]$Launcher,[string]$InitConfig='config\main_init.cfg',
                                 [string]$SettingsPath,[int]$MonitorIndex=-1,[switch]$KeepSSAO) {
    # The game rewrites its settings at exit (Main.SaveConfig); an edit under a
    # running game would be lost or race it. R88l: Steam's alternate AmnesiaTheBunker_NoSteam.exe counts too.
    if (@(Get-Process -Name 'AmnesiaTheBunker','AmnesiaTheBunker_NoSteam' -ErrorAction SilentlyContinue).Count) {
        throw 'Amnesia: The Bunker is already running. Close it before launching Bunker VR.'
    }
    $display = Get-BunkerVrMonitorSize $Launcher $MonitorIndex
    # The developer's private test-range and trailer profiles (BunkerVR_TestRange/_Trailer, never installed by
    # the setup) get no uninstall record: the installer restores only the main profile and -SettingsPath files.
    $recorded = $SettingsPath -or $InitConfig -notmatch '(^|[\\/])BunkerVR[\\/](testrange|trailer)_init\.xml$'
    if ($SettingsPath) {
        if (!(Test-Path -LiteralPath $SettingsPath -PathType Leaf)) { throw 'The explicit settings file does not exist.' }
        $files = @((Get-Item -LiteralPath $SettingsPath).FullName)
    } else {
        $profile = Get-BunkerVrProfileDirectory $GameDirectory $InitConfig
        $files = @()
        $exe = Join-Path $GameDirectory 'AmnesiaTheBunker.exe'
        $offline = (Get-FileHash -LiteralPath $exe -Algorithm SHA256 -ErrorAction Stop).Hash -eq '377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5'
        if ($offline) {
            $target = Join-Path $profile 'Default_user_settings.cfg'
            if (![IO.File]::Exists($target)) {
                $initPath = if ([IO.Path]::IsPathRooted($InitConfig)) { $InitConfig } else { Join-Path $GameDirectory $InitConfig }
                [xml]$init = '<Root>' + [IO.File]::ReadAllText($initPath) + '</Root>'
                $relative = [string]$init.Root.ConfigFiles.DefaultUserSettings
                if (!$relative -or [IO.Path]::IsPathRooted($relative) -or $relative -match '(^|[\\/])\.\.([\\/]|$)|:') { throw 'Invalid native default settings path.' }
                $seed = [IO.File]::ReadAllText((Join-Path $GameDirectory $relative))
                $updated = Convert-BunkerVrSettings $seed $display.Width $display.Height ([bool]$KeepSSAO) $display.RefreshRate
                [void][IO.Directory]::CreateDirectory($profile)
                Write-BunkerVrSettingsPlan ([pscustomobject]@{Path=$target;Original=$null;Updated=$updated})
                # No pre-VR file existed: the uninstall restores the game's default values (the seed) instead.
                if ($recorded) {
                    try { Update-BunkerVrForcedRecord $target $GameDirectory (Get-BunkerVrForcedFlatSettings $seed $display.Width $display.Height ([bool]$KeepSSAO) $display.RefreshRate) $true }
                    catch { Write-Warning ('The record of VR-forced settings was not written: ' + $_.Exception.Message) }
                }
            }
            $files = @($target)
        } elseif (Test-Path -LiteralPath $profile -PathType Container) {
            $files = @(Get-ChildItem -LiteralPath $profile -Filter '*_user_settings.cfg' -File -ErrorAction Stop | Select-Object -ExpandProperty FullName)
            $accountFiles = @($files | Where-Object { [IO.Path]::GetFileName($_) -ine 'Default_user_settings.cfg' })
            if ($accountFiles.Count) { $files = $accountFiles }
        }
        if (!$files.Count) {
            Write-Warning ('No settings file exists yet in ' + $profile + '. The game creates one on first start; the next VR launch calibrates it.')
            return
        }
    }
    # Validate every candidate before modifying any file.
    $plans = foreach ($file in $files) {
        $original = [IO.File]::ReadAllText($file)
        $updated = Convert-BunkerVrSettings $original $display.Width $display.Height ([bool]$KeepSSAO) $display.RefreshRate
        [pscustomobject]@{Path=$file;Original=$original;Updated=$updated}
    }
    foreach ($plan in $plans) {
        if ($plan.Original -ceq $plan.Updated) { Write-Output ('Settings already prepared: ' + $plan.Path); continue }
        Write-BunkerVrSettingsPlan $plan
    }
    # Verify on disk, including files that already appeared prepared.
    foreach ($plan in $plans) {
        $actual = [IO.File]::ReadAllText($plan.Path)
        if ((Convert-BunkerVrSettings $actual $display.Width $display.Height ([bool]$KeepSSAO) $display.RefreshRate) -cne $actual) {
            throw ('Settings changed during launch preparation: ' + $plan.Path + '. Game startup stopped; retry the launcher.')
        }
    }
    # Record what this launch forced, for the uninstall restore (a failure never blocks the launch).
    foreach ($plan in @($plans | Where-Object { $recorded })) {
        try {
            # R88l: derive the forced keys from the file BEFORE this launch changed it. The updated text already has
            # FirstRunFit and AntiAliasing, so deriving from it left the first-launch SMAA default out of the record
            # and the uninstall never restored the player's anti-aliasing.
            Update-BunkerVrForcedRecord $plan.Path $GameDirectory (Get-BunkerVrForcedFlatSettings $plan.Original $display.Width $display.Height ([bool]$KeepSSAO) $display.RefreshRate)
            if ($SettingsPath) { Add-BunkerVrRecordedSettingsPath $GameDirectory $plan.Path }
        }
        catch { Write-Warning ('The record of VR-forced settings was not updated; uninstalling will not restore ' + $plan.Path + ': ' + $_.Exception.Message) }
    }
    Write-Output ('VR desktop target: ' + $display.Device + ' ' + $display.Width + 'x' + $display.Height + ' physical pixels; desktop refresh ' + $display.RefreshRate + ' Hz (0/1 means unspecified, retained). Headset resolution/refresh unchanged.')
}
