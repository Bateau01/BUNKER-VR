param([switch]$Collect,[switch]$Watch,[string]$GameDirectory='',
      [string]$RuntimeDirectory=$PSScriptRoot,[string]$Receipt='')
$ErrorActionPreference='Stop'

function Get-BunkerNativeLog([string]$Game,[string]$Config='config\main_init.cfg') {
    $path=if([IO.Path]::IsPathRooted($Config)){$Config}else{Join-Path $Game $Config}
    $text=[IO.File]::ReadAllText($path)
    if($text -notmatch 'MainSaveFolder\s*=\s*"([^"]+)"'){throw 'MainSaveFolder is missing in the selected configuration'}
    $folder=$Matches[1]
    if([IO.Path]::IsPathRooted($folder) -or $folder -match '(^|[\\/])\.\.([\\/]|$)' -or $folder.Contains(':')){throw 'Invalid native profile directory'}
    $documents=[Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments,[Environment+SpecialFolderOption]::DoNotVerify)
    if(!$documents){throw 'Windows Documents location is unavailable'}
    return Join-Path (Join-Path (Join-Path $documents 'My Games\Amnesia The Bunker') $folder) 'hpl.log'
}

function Copy-BunkerLogTail([string]$Source,[string]$Destination,[long]$Limit=8388608) {
    $inputStream=$null;$outputStream=$null
    try {
        $inputStream=New-Object IO.FileStream($Source,[IO.FileMode]::Open,[IO.FileAccess]::Read,([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
        $outputStream=New-Object IO.FileStream($Destination,[IO.FileMode]::Create,[IO.FileAccess]::Write,[IO.FileShare]::Read)
        $truncated=$inputStream.Length -gt $Limit
        if($truncated){
            $notice=[Text.Encoding]::UTF8.GetBytes("[support collector: older bytes omitted; last $Limit bytes follow]`r`n")
            $outputStream.Write($notice,0,$notice.Length);[void]$inputStream.Seek(-$Limit,[IO.SeekOrigin]::End)
        }
        $buffer=New-Object byte[] 65536;$remaining=$Limit
        while($remaining -gt 0){$n=$inputStream.Read($buffer,0,[int][Math]::Min($buffer.Length,$remaining));if(!$n){break};$outputStream.Write($buffer,0,$n);$remaining-=$n}
        return $truncated
    } finally {if($inputStream){$inputStream.Dispose()};if($outputStream){$outputStream.Dispose()}}
}

function Get-BunkerFileHash([string]$Path) {
    $stream=$null;$algorithm=[Security.Cryptography.SHA256]::Create()
    try {
        $stream=[IO.File]::OpenRead($Path)
        return [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-','').ToLowerInvariant()
    } finally {if($stream){$stream.Dispose()};$algorithm.Dispose()}
}

# R88l (audit: a game under C:\Program Files cannot hold BunkerVR\logs; the launcher threw and the runtime DLL
# refused to start): the run-log folder is BunkerVR\logs while this user can create files there, else
# %LOCALAPPDATA%\BunkerVR\logs; an explicit BUNKER_VR_LOG_DIR wins. When it had to fall back,
# Launch-Bunker-VR.ps1 sets BUNKER_VR_LOG_DIR (the injector starts the game with its own environment); the
# DLL applies the same rule when the variable is absent.
function Test-BunkerWritableDirectory([string]$Directory) {
    try {
        [void][IO.Directory]::CreateDirectory($Directory)
        $probe=Join-Path $Directory ('write-probe-'+[Guid]::NewGuid().ToString('N')+'.tmp')
        $stream=[IO.File]::Open($probe,[IO.FileMode]::CreateNew);$stream.Dispose()
        try {[IO.File]::Delete($probe)} catch {}
        return $true
    } catch {return $false}
}
function Get-BunkerLogDirectory([string]$Runtime) {
    # The DLL's rule: BUNKER_VR_LOG_DIR when set (absolute), else BunkerVR\logs, else %LOCALAPPDATA%\BunkerVR\logs.
    $explicit=[Environment]::GetEnvironmentVariable('BUNKER_VR_LOG_DIR')
    if($explicit -and [IO.Path]::IsPathRooted($explicit)){[void][IO.Directory]::CreateDirectory($explicit);return [IO.Path]::GetFullPath($explicit)}
    $preferred=Join-Path ([IO.Path]::GetFullPath($Runtime)) 'logs'
    if(Test-BunkerWritableDirectory $preferred){return $preferred}
    $local=[Environment]::GetFolderPath([Environment+SpecialFolder]::LocalApplicationData,[Environment+SpecialFolderOption]::DoNotVerify)
    if(!$local){throw ('Bunker VR cannot write its logs: '+$preferred+' is not writable and %LOCALAPPDATA% is unavailable')}
    $fallback=Join-Path $local 'BunkerVR\logs'
    [void][IO.Directory]::CreateDirectory($fallback)
    return $fallback
}

function New-BunkerSupportReceipt([string]$Game,[string]$Runtime,[string]$Config='config\main_init.cfg',[string]$Logs='') {
    $gamePath=[IO.Path]::GetFullPath($Game);$runtimePath=[IO.Path]::GetFullPath($Runtime)
    # The native log of the profile actually launched (test range: its own profile).
    $native=Get-BunkerNativeLog $gamePath $Config
    $before=if(Test-Path -LiteralPath $native){(Get-Item -LiteralPath $native).LastWriteTimeUtc.ToString('o')}else{''}
    return [pscustomobject][ordered]@{
        SessionId=[Guid]::NewGuid().ToString('N');StartUtc=[DateTime]::UtcNow.ToString('o')
        Game=$gamePath;Runtime=$runtimePath;GameProcessId=0;ProcessStartUtc=''
        ExecutableSha256=Get-BunkerFileHash (Join-Path $gamePath 'AmnesiaTheBunker.exe')
        RuntimeSha256=Get-BunkerFileHash (Join-Path $runtimePath 'bunker_vr.dll')
        NativeLog=$native;NativeBeforeUtc=$before
        # R88l: the run-log folder of this session (Get-BunkerLogDirectory); empty means Runtime\logs.
        LogDirectory=$Logs
    }
}
function Get-BunkerSessionLogDirectory($Session) {
    if($Session.LogDirectory){return [string]$Session.LogDirectory}
    return Join-Path $Session.Runtime 'logs'
}

function Save-BunkerNativeLog($Session,[string]$Destination) {
    [void][IO.Directory]::CreateDirectory($Destination)
    $status=[ordered]@{SessionId=$Session.SessionId;CollectedUtc=[DateTime]::UtcNow.ToString('o');Source=$Session.NativeLog;Status='missing';Truncated=$false}
    $target=Join-Path $Destination 'Bunker-native.log'
    try {
        if($Session.NativeLog -and (Test-Path -LiteralPath $Session.NativeLog -PathType Leaf)){
            $source=Get-Item -LiteralPath $Session.NativeLog
            $status.SourceWriteUtc=$source.LastWriteTimeUtc.ToString('o')
            $fresh=$source.LastWriteTimeUtc -ge ([DateTime]::Parse($Session.StartUtc).ToUniversalTime().AddSeconds(-2)) -and $status.SourceWriteUtc -ne $Session.NativeBeforeUtc
            $status.Truncated=Copy-BunkerLogTail $source.FullName $target
            $status.Status=if($fresh){'current-session-candidate'}else{'stale-not-confirmed-current'}
        }
    } catch {$status.Status='unavailable';$status.Error=$_.Exception.Message}
    if($status.Status -in @('missing','unavailable')){[IO.File]::WriteAllText($target,('[support collector: native log '+$status.Status+'; see status JSON]'))}
    $status.Note='Timestamp association does not prove no concurrent game wrote the shared native log.'
    $status|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $Destination 'Bunker-native-status.json') -Encoding UTF8
}

# R88i (audit: BunkerVR\logs grew without limit, 198 entries / 41 MB, and uninstall left it): keep the newest
# $Keep of each generated record kind. Strict name patterns only; personal files and anything else are never
# touched. A native-<session> folder is removed only when it holds nothing but the two collected files.
function Remove-BunkerOldLogs([string]$Logs,[int]$Keep=20) {
    if($Keep -lt 1 -or !(Test-Path -LiteralPath $Logs -PathType Container)){return}
    $files=@(Get-ChildItem -LiteralPath $Logs -File -ErrorAction Stop)
    $kinds=@(
        @{Pattern='^session-[0-9a-f]{32}\.json$';Keep=$Keep},
        @{Pattern='^bunker-vr-[0-9]+-crash\.log$';Keep=$Keep},
        @{Pattern='^bunker-vr-[0-9]+\.dmp$';Keep=3},
        # R88l: the developer CPU profile report (Launch-Bunker-VR-Profile.cmd, not shipped to players).
        @{Pattern='^bunker-vr-[0-9]+-cpu\.txt$';Keep=3})
    foreach($kind in $kinds){
        @($files|Where-Object{$_.Name -match $kind.Pattern}|Sort-Object LastWriteTimeUtc -Descending|Select-Object -Skip $kind.Keep)|
            ForEach-Object{Remove-Item -LiteralPath $_.FullName -Force}
    }
    # A runtime log run: bunker-vr-<pid>.log with its rotations and before-copies, kept or removed together.
    # R88l: rotations are bunker-vr-<pid>.log.N (N 1-3); runtimes before R88l wrote bunker-vr-<pid>.log-<tick>.N.
    $runs=@($files|Where-Object{$_.Name -match '^bunker-vr-[0-9]+\.log$'}|Sort-Object LastWriteTimeUtc -Descending|Select-Object -Skip $Keep)
    foreach($run in $runs){
        $stem=[IO.Path]::GetFileNameWithoutExtension($run.Name)
        @($files|Where-Object{$_.Name -eq $run.Name -or $_.Name -match ('^'+[regex]::Escape($run.Name)+'(-[0-9]+)?\.[1-3]$') -or
            $_.Name -match ('^'+[regex]::Escape($stem)+'-before-[0-9a-f]+-[0-9]+\.log(\.[1-3])?$')})|ForEach-Object{Remove-Item -LiteralPath $_.FullName -Force}
    }
    # R88l: old-style rotations whose current log is already gone (bunker-vr-<pid>.log-<tick>.N): kept with the
    # newest runs by their own time.
    @($files|Where-Object{$_.Name -match '^bunker-vr-([0-9]+)\.log-[0-9]+\.[1-3]$' -and !(Test-Path -LiteralPath (Join-Path $Logs ('bunker-vr-'+$Matches[1]+'.log')))}|
        Sort-Object LastWriteTimeUtc -Descending|Select-Object -Skip ($Keep*3))|ForEach-Object{if(Test-Path -LiteralPath $_.FullName){Remove-Item -LiteralPath $_.FullName -Force}}
    $native=@(Get-ChildItem -LiteralPath $Logs -Directory -ErrorAction Stop|Where-Object{$_.Name -match '^native-[0-9a-f]{32}$'}|
        Sort-Object LastWriteTimeUtc -Descending|Select-Object -Skip $Keep)
    foreach($folder in $native){
        if(($folder.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0){continue}
        $content=@(Get-ChildItem -LiteralPath $folder.FullName -Force)
        if(@($content|Where-Object{$_.PSIsContainer -or $_.Name -notin @('Bunker-native.log','Bunker-native-status.json')}).Count){continue}
        $content|ForEach-Object{Remove-Item -LiteralPath $_.FullName -Force}
        [IO.Directory]::Delete($folder.FullName)
    }
}
function Get-BunkerSupportKey([string]$Runtime) {
    $algorithm=[Security.Cryptography.SHA256]::Create()
    try {
        $bytes=[Text.Encoding]::UTF8.GetBytes([IO.Path]::GetFullPath($Runtime).TrimEnd('\').ToUpperInvariant())
        return [BitConverter]::ToString($algorithm.ComputeHash($bytes)).Replace('-','').ToLowerInvariant()
    } finally {$algorithm.Dispose()}
}
function Get-BunkerSupportFallbackDirectory([string]$Runtime) {
    $documents=[Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments,[Environment+SpecialFolderOption]::DoNotVerify)
    if(!$documents){throw 'Windows Documents location is unavailable for support files'}
    return Join-Path (Join-Path $documents 'Bunker VR Support') (Get-BunkerSupportKey $Runtime)
}
function Get-BunkerSupportOutput([string]$Runtime) {
    $directory=Join-Path $Runtime 'support'
    $probe=Join-Path $directory ('write-probe-'+[Guid]::NewGuid().ToString('N')+'.tmp')
    try {
        [void][IO.Directory]::CreateDirectory($directory)
        $stream=[IO.File]::Open($probe,[IO.FileMode]::CreateNew);$stream.Dispose()
        return $directory
    } catch {
        $directory=Get-BunkerSupportFallbackDirectory $Runtime
        [void][IO.Directory]::CreateDirectory($directory)
        return $directory
    } finally {if([IO.File]::Exists($probe)){[IO.File]::Delete($probe)}}
}
function Remove-BunkerOldSupport([string]$Directory,[string]$Current) {
    $parent=[IO.Path]::GetFullPath($Directory).TrimEnd('\')
    $old=@(Get-ChildItem -LiteralPath $parent -File|Where-Object {
        $_.Name -match '^Bunker-VR-support-[0-9]{8}-[0-9]{6}-[0-9a-f]{32}\.zip$' -and
        $_.FullName -ne $Current -and !($_.Attributes -band [IO.FileAttributes]::ReparsePoint)
    }|Sort-Object LastWriteTimeUtc -Descending|Select-Object -Skip 2)
    foreach($file in $old){
        if([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($file.FullName)) -eq $parent){
            Remove-Item -LiteralPath $file.FullName
        }
    }
}
function Export-BunkerSupportCore([string]$Runtime,[string]$Game) {
    $root=[IO.Path]::GetFullPath($Runtime);$logs=Get-BunkerLogDirectory $root
    $receipts=@(Get-ChildItem -LiteralPath $logs -Filter 'session-*.json' -File -ErrorAction SilentlyContinue|Where-Object {$_.Name -match '^session-[0-9a-f]{32}\.json$'}|Sort-Object LastWriteTimeUtc -Descending|Select-Object -First 3)
    $out=Get-BunkerSupportOutput $root
    $zip=Join-Path $out ('Bunker-VR-support-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'-'+[Guid]::NewGuid().ToString('N')+'.zip')
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $file=[IO.File]::Open($zip,[IO.FileMode]::CreateNew);$archive=New-Object IO.Compression.ZipArchive($file,[IO.Compression.ZipArchiveMode]::Create)
    $stage=Join-Path ([IO.Path]::GetTempPath()) ('BunkerSupport-'+[Guid]::NewGuid().ToString('N'));[void][IO.Directory]::CreateDirectory($stage)
    $collected=New-Object 'System.Collections.Generic.HashSet[string]'
    try {
        foreach($receiptFile in $receipts){
            $session=Get-Content -LiteralPath $receiptFile.FullName -Raw|ConvertFrom-Json
            if($receiptFile.Name -ne ('session-'+$session.SessionId+'.json')){continue}
            $prefix='sessions/'+$session.SessionId+'/'
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$receiptFile.FullName,$prefix+'session.json')
            # Completed-session native copies are immutable. Do not overwrite
            # an earlier session with a later game's shared hpl.log.
            $saved=Join-Path $logs ('native-'+$session.SessionId)
            if(!(Test-Path -LiteralPath (Join-Path $saved 'Bunker-native-status.json'))){$saved=$stage;Save-BunkerNativeLog $session $saved}
            foreach($name in @('Bunker-native.log','Bunker-native-status.json')){[void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path $saved $name),$prefix+$name)}
        }
        # Strict basename allowlist; never collect saves or arbitrary files.
        $logFiles=@(Get-ChildItem -LiteralPath $logs -File -ErrorAction SilentlyContinue)
        $runs=@($logFiles|Where-Object {$_.Name -match '^bunker-vr-[0-9]+(?:-before-[0-9a-f]+-[0-9]+)?\.log$'}|Sort-Object LastWriteTimeUtc -Descending|Select-Object -First 3)
        foreach($run in $runs){
            # R88l: rotations bunker-vr-<pid>.log.N, and bunker-vr-<pid>.log-<tick>.N from runtimes before R88l.
            $names=@('','.1','.2','.3'|ForEach-Object{$run.Name+$_})
            $names+=@($logFiles|Where-Object {$_.Name -match ('^'+[regex]::Escape($run.Name)+'-[0-9]+\.[1-3]$')}|Sort-Object Name|ForEach-Object{$_.Name})
            foreach($name in $names){
                $path=Join-Path $logs $name
                if((Test-Path -LiteralPath $path -PathType Leaf) -and $collected.Add($name)){
                    $temp=Join-Path $stage 'runtime-tail.log';[void](Copy-BunkerLogTail $path $temp)
                    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$temp,('runtime/'+$name))
                }
            }
        }
        # Crash/hang trace (bunker-vr-<pid>-crash.log) and its single minidump
        # (bunker-vr-<pid>.dmp, at most 64 MiB) for the three latest sessions.
        $traces=@(Get-ChildItem -LiteralPath $logs -File -ErrorAction SilentlyContinue|Where-Object {$_.Name -match '^bunker-vr-[0-9]+-crash\.log$'}|Sort-Object LastWriteTimeUtc -Descending|Select-Object -First 3)
        foreach($trace in $traces){
            if($collected.Add($trace.Name)){[void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$trace.FullName,('crash/'+$trace.Name))}
            $dump=Join-Path $logs ($trace.Name -replace '-crash\.log$','.dmp')
            if((Test-Path -LiteralPath $dump -PathType Leaf) -and (Get-Item -LiteralPath $dump).Length -le 64MB -and $collected.Add([IO.Path]::GetFileName($dump))){
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$dump,('crash/'+[IO.Path]::GetFileName($dump)))
            }
        }
        if(!$receipts.Count -and $Game){
            $session=New-BunkerSupportReceipt $Game $root;Save-BunkerNativeLog $session $stage
            foreach($name in @('Bunker-native.log','Bunker-native-status.json')){[void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path $stage $name),$name)}
        }
    } finally {
        $archive.Dispose();$file.Dispose()
        # Only this invocation's generated flat staging files; no recursive deletion.
        foreach($name in @('runtime-tail.log','Bunker-native.log','Bunker-native-status.json')){$path=Join-Path $stage $name;if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}}
        [IO.Directory]::Delete($stage)
    }
    Remove-BunkerOldSupport $out $zip
    return $zip
}
function Export-BunkerSupport([string]$Runtime,[string]$Game) {
    $mutex=New-Object Threading.Mutex($false,('Local\BunkerVRSupport-'+(Get-BunkerSupportKey $Runtime)))
    $acquired=$false
    try {
        try {$acquired=$mutex.WaitOne(15000)} catch [Threading.AbandonedMutexException] {$acquired=$true}
        if(!$acquired){throw 'Another support collection is still running. Try again after it finishes.'}
        return Export-BunkerSupportCore $Runtime $Game
    } finally {if($acquired){$mutex.ReleaseMutex()};$mutex.Dispose()}
}

if($Watch){
    $session=Get-Content -LiteralPath $Receipt -Raw|ConvertFrom-Json
    $process=$null
    try {$process=[Diagnostics.Process]::GetProcessById($session.GameProcessId)} catch [ArgumentException] {}
    if($process){
        try {
            if($process.StartTime.ToUniversalTime().ToString('o') -ne $session.ProcessStartUtc -or
               $process.MainModule.FileName -ne (Join-Path $session.Game 'AmnesiaTheBunker.exe')){throw 'Watcher process identity differs; refusing to attach'}
            $process.WaitForExit()
        } finally {$process.Dispose()}
    }
    Save-BunkerNativeLog $session (Join-Path (Get-BunkerSessionLogDirectory $session) ('native-'+$session.SessionId))
}
if($Collect){Write-Output (Export-BunkerSupport $RuntimeDirectory $GameDirectory)}
