param([string]$GameDirectory='',[switch]$Check,[switch]$SkipUpdateCheck,[switch]$TestRange,[switch]$Trailer,
      [switch]$SkipSettingsRepair,[switch]$KeepSSAO,[int]$MonitorIndex=-1,[string]$SettingsPath='',
      [string]$ElevatedInject='')
$ErrorActionPreference='Stop'
# R88ad (player reports: the launcher window flashed and closed with no message): every launch leaves a transcript
# in %LOCALAPPDATA%\BunkerVR\launcher-last.log (the elevated half appends to it). Never fatal.
try {
    $bvrTranscriptDir=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'BunkerVR'
    [void][IO.Directory]::CreateDirectory($bvrTranscriptDir)
    Start-Transcript -LiteralPath (Join-Path $bvrTranscriptDir 'launcher-last.log') -Append:([bool]$ElevatedInject) -Force | Out-Null
} catch {}
trap { Write-Host ('Bunker VR launcher error: '+$_.Exception.Message) -ForegroundColor Red; try { Stop-Transcript | Out-Null } catch {}; exit 1 }
. (Join-Path $PSScriptRoot 'Bunker-VR-Support.ps1') -GameDirectory $GameDirectory -RuntimeDirectory $PSScriptRoot
. (Join-Path $PSScriptRoot 'Bunker-VR-Settings.ps1')
if(!$GameDirectory){
    foreach($candidate in @($PSScriptRoot,(Split-Path -Parent $PSScriptRoot))){
        if(Test-Path -LiteralPath (Join-Path $candidate 'AmnesiaTheBunker.exe')){$GameDirectory=$candidate;break}
    }
}
if(!$GameDirectory){throw 'Supply the Amnesia The Bunker game directory.'}
$launcher=Join-Path $PSScriptRoot 'bunker_vr_injector.exe'
# After the injector started the game: record its process start, start the controller-model watcher and the
# native-log watcher. Runs in the process that ran the injector (elevated or not), because a non-elevated
# process cannot read an elevated game's start time or executable path (the watcher's identity check).
function Start-BunkerSessionHelpers($result,$session,[string]$receipt) {
    $matchesPid=@($result|Select-String -Pattern '^Bunker VR process started: ([0-9]+)$')
    if($matchesPid.Count -ne 1){Write-Warning 'The launcher did not report a unique game process. Use Collect-Bunker-VR-Logs.cmd after exiting.';return}
    $session.GameProcessId=[int]$matchesPid[0].Matches[0].Groups[1].Value
    # Discover the local SteamVR driver even when its library lives on another disk.
    # The helper waits for a request from this game's active OpenXR runtime.
    try {
        $vrPaths=Join-Path $env:LOCALAPPDATA 'openvr/openvrpaths.vrpath'
        if(Test-Path -LiteralPath $vrPaths){
            # R88l (audit: Get-Content -Raw decodes this UTF-8 file as ANSI in Windows PowerShell 5.1, so a
            # non-ASCII SteamVR path was garbled): read it explicitly as UTF-8 (a BOM is accepted).
            $driver=@(([IO.File]::ReadAllText($vrPaths,(New-Object Text.UTF8Encoding($false))) | ConvertFrom-Json).runtime |
                Where-Object { Test-Path -LiteralPath (Join-Path $_ 'bin/win64/openvr_api.dll') } |
                Select-Object -First 1)
            if($driver.Count){
                $cache=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'BunkerVR/ControllerHints'
                Start-Process -FilePath $launcher -WindowStyle Hidden -ArgumentList @('--watch-controller-models',('"'+$driver[0]+'"'),('"'+$cache+'"'),$session.GameProcessId) | Out-Null
            }
        }
    } catch {Write-Verbose "Controller hint models: $_"}
    try {
        $gameProcess=[Diagnostics.Process]::GetProcessById($session.GameProcessId)
        try {$session.ProcessStartUtc=$gameProcess.StartTime.ToUniversalTime().ToString('o')} finally {$gameProcess.Dispose()}
        $session|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $receipt -Encoding UTF8
        $support=Join-Path $PSScriptRoot 'Bunker-VR-Support.ps1'
        Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -WindowStyle Hidden -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$support+'"'),'-Watch','-Receipt',('"'+$receipt+'"'))|Out-Null
    } catch {Write-Warning ('Automatic native-log collection could not start: '+$_.Exception.Message+'. Use Collect-Bunker-VR-Logs.cmd after exiting.')}
}
# User request (2026-11-29): for players the injector always runs as administrator, to prevent permission
# problems (a game folder under C:\Program Files, AV-locked files). This is the elevated half of the launch:
# the non-elevated launcher below restarts this script through UAC with -ElevatedInject <handoff file>. The
# handoff's .env JSON carries the mode, the receipt and the BUNKER_VR_*/Steam* variables (UAC gives the
# elevated process a fresh environment); the injector's output and exit code go back through the handoff file.
# The isolated test launches (tools: bunker_vr_launcher --isolated-launch) never pass through here.
if($ElevatedInject){
    $state=[IO.File]::ReadAllText($ElevatedInject+'.env')|ConvertFrom-Json
    Remove-Item -LiteralPath ($ElevatedInject+'.env') -ErrorAction SilentlyContinue
    foreach($p in @($state.Env.PSObject.Properties)){[Environment]::SetEnvironmentVariable($p.Name,[string]$p.Value,'Process')}
    $result=@(& $launcher $state.Mode $GameDirectory);$exitCode=$LASTEXITCODE
    [IO.File]::WriteAllLines($ElevatedInject,[string[]]@($result|ForEach-Object{"$_"}),(New-Object Text.UTF8Encoding($false)))
    if($exitCode -eq 0){
        $session=[IO.File]::ReadAllText($state.Receipt)|ConvertFrom-Json
        Start-BunkerSessionHelpers $result $session $state.Receipt
    }
    exit $exitCode
}
# R88i (audit: an interrupted install or update left `pending`, and the next launch injected a mix of old and
# new runtime, scripts and assets): never start the game until the installer has recovered it.
if(Test-Path -LiteralPath (Join-Path $GameDirectory '.bunker-vr-installer\pending')){
    throw 'An interrupted Bunker VR installation must be recovered first. Run the Bunker VR installer and choose Recover interrupted install.'
}
# R88e: -Trailer is the developer's private trailer scene (its init and shortcut are never installed by the setup).
$profileInit=if($TestRange){'BunkerVR\testrange_init.xml'}elseif($Trailer){'BunkerVR\trailer_init.xml'}else{'config\main_init.cfg'}
# R88i (audit: on a player install these switches failed later with a raw FileNotFound and left a profile behind).
if(($TestRange -or $Trailer) -and !(Test-Path -LiteralPath (Join-Path $GameDirectory $profileInit) -PathType Leaf)){
    throw $(if($Trailer){'The trailer scene is not installed in this game folder.'}else{'The VR test range is not installed in this game folder.'})
}
function Invoke-BunkerVrUpdateAndRestart {
    . (Join-Path $PSScriptRoot 'Bunker-VR-Update.ps1')
    if(Invoke-BunkerVrUpdate $GameDirectory){
        $restart=@{};foreach($key in $script:BoundLaunchParameters.Keys){$restart[$key]=$script:BoundLaunchParameters[$key]}
        $restart.SkipUpdateCheck=$true
        & $PSCommandPath @restart
        exit $LASTEXITCODE
    }
}
$script:BoundLaunchParameters=$PSBoundParameters
& $launcher --check $GameDirectory
$checkCode=$LASTEXITCODE
if($checkCode -ne 0){
    # R88i (audit: a game patch changes the executable hash, --check refuses it, and the update that supports
    # the patched game was never offered): a failed check still looks for an update, then stops.
    if(!$Check -and !$SkipUpdateCheck){Invoke-BunkerVrUpdateAndRestart}
    exit $checkCode
}
if($Check){exit 0}
if(!$SkipUpdateCheck){Invoke-BunkerVrUpdateAndRestart}
# R88l (audit: under C:\Program Files BunkerVR\logs cannot be created and the launch stopped): BunkerVR\logs
# while writable, else %LOCALAPPDATA%\BunkerVR\logs (Get-BunkerLogDirectory). After a fallback the launcher
# sets BUNKER_VR_LOG_DIR, which the injector passes to the game process, so the runtime DLL writes there too.
$logs=Get-BunkerLogDirectory $PSScriptRoot
if($logs -ne (Join-Path ([IO.Path]::GetFullPath($PSScriptRoot)) 'logs') -and !$env:BUNKER_VR_LOG_DIR){
    Write-Warning ('BunkerVR\logs is not writable for this user; Bunker VR logs are written to '+$logs)
    $env:BUNKER_VR_LOG_DIR=$logs
}
$session=New-BunkerSupportReceipt $GameDirectory $PSScriptRoot $profileInit $logs
# R88i (audit: 198 entries, 41 MB, never pruned): keep the newest sessions' records only.
try {Remove-BunkerOldLogs $logs 20} catch {Write-Warning ('Old Bunker VR logs were not pruned: '+$_.Exception.Message)}
$receipt=Join-Path $logs ('session-'+$session.SessionId+'.json')
$session|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $receipt -Encoding UTF8
$mode='--launch'
if($TestRange -or $Trailer){
    # VR test range (and the private trailer scene): its own BunkerVR_TestRange / BunkerVR_Trailer profile. Copy (never move) the
    # player's settings and bindings from the Main profile once, so VR and
    # graphics preferences carry over; saves are never copied or touched.
    $mode=if($Trailer){'--launch-trailer'}else{'--launch-testrange'}
    $games=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'My Games\Amnesia The Bunker'
    $main=Join-Path $games 'Main';$range=Join-Path $games $(if($Trailer){'BunkerVR_Trailer'}else{'BunkerVR_TestRange'})
    if(Test-Path -LiteralPath $main -PathType Container){
        [void][IO.Directory]::CreateDirectory($range)
        foreach($file in @(Get-ChildItem -LiteralPath $main -File|Where-Object{$_.Name -like '*_user_settings.cfg' -or $_.Name -like '*_user_keys.cfg'})){
            $target=Join-Path $range $file.Name
            if(!(Test-Path -LiteralPath $target)){Copy-Item -LiteralPath $file.FullName -Destination $target}
        }
    }
}
# SOMA VR parity: force the VR-required desktop settings on every launch
# (windowed desktop mirror at monitor size, vsync and the FPS cap off, no sleep
# when unfocused, no mouse smoothing, SSAO off unless -KeepSSAO, aim assist 0),
# in the profile of the mode being launched, after the test-range copy.
if(!$SkipSettingsRepair){
    $init=$profileInit
    Repair-BunkerVrSettings -GameDirectory $GameDirectory -Launcher $launcher -InitConfig $init -SettingsPath $SettingsPath -MonitorIndex $MonitorIndex -KeepSSAO:$KeepSSAO
}
$admin=([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if($admin){
    $result=@(& $launcher $mode $GameDirectory);$exitCode=$LASTEXITCODE
    $result|Write-Output
    if($exitCode -ne 0){Save-BunkerNativeLog $session (Join-Path $logs ('native-'+$session.SessionId));exit $exitCode}
    Start-BunkerSessionHelpers $result $session $receipt
    exit 0
}
# User request (2026-11-29): run the injector (and so the game) as administrator. One UAC prompt per launch.
$handoff=Join-Path ([IO.Path]::GetTempPath()) ('bunker-vr-elevated-'+[Guid]::NewGuid().ToString('N')+'.txt')
$passed=[ordered]@{}
foreach($variable in @(Get-ChildItem Env: | Where-Object { $_.Name -like 'BUNKER_VR_*' -or $_.Name -like 'Steam*' })){$passed[$variable.Name]=$variable.Value}
[IO.File]::WriteAllText($handoff+'.env',(ConvertTo-Json -InputObject ([ordered]@{Mode=$mode;Receipt=$receipt;Env=$passed}) -Depth 4),(New-Object Text.UTF8Encoding($false)))
$gameArgument=[IO.Path]::GetFullPath($GameDirectory)
if($gameArgument.Length -gt [IO.Path]::GetPathRoot($gameArgument).Length){$gameArgument=$gameArgument.TrimEnd('\','/')}
try {
    $elevated=Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -Verb RunAs -WindowStyle Hidden -PassThru -ArgumentList @(
        '-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+$PSCommandPath+'"'),'-GameDirectory',('"'+$gameArgument+'"'),'-ElevatedInject',('"'+$handoff+'"'))
} catch {
    Remove-Item -LiteralPath ($handoff+'.env') -ErrorAction SilentlyContinue
    throw ('Bunker VR starts the game as administrator, but the Windows administrator (UAC) prompt was declined or failed: '+$_.Exception.Message)
}
# WaitForExit, not Start-Process -Wait: Windows PowerShell's -Wait also waits for the game it starts.
$elevated.WaitForExit();$exitCode=$elevated.ExitCode;$elevated.Dispose()
$result=if([IO.File]::Exists($handoff)){@([IO.File]::ReadAllLines($handoff))}else{@()}
Remove-Item -LiteralPath $handoff,($handoff+'.env') -ErrorAction SilentlyContinue
$result|Write-Output
if($exitCode -ne 0){Save-BunkerNativeLog $session (Join-Path $logs ('native-'+$session.SessionId));exit $exitCode}
