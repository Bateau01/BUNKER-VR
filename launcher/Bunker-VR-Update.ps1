# Official stable releases only. No download or install until the player agrees.
function Test-BunkerVrReleaseAsset([string]$Url,[string]$Name) {
    $uri=$null
    if (![Uri]::TryCreate($Url,[UriKind]::Absolute,[ref]$uri)) {return $false}
    return $uri.Scheme -ceq 'https' -and $uri.Host -ieq 'github.com' -and $uri.IsDefaultPort -and
        !$uri.UserInfo -and !$uri.Query -and !$uri.Fragment -and
        $uri.AbsolutePath -cmatch ('^/Bateau01/BUNKER-VR/releases/download/[A-Za-z0-9._-]+/'+[regex]::Escape($Name)+'$')
}
# R88l (audit: the manifest's storefronts list was never compared with this game): steam, epic or gog, or $null
# when the folder cannot be identified (the installer then decides by the executable's identity).
function Get-BunkerVrLocalEdition([string]$GameDirectory) {
    try {
        if (Test-Path -LiteralPath (Join-Path $GameDirectory 'goggame-1186009992.info') -PathType Leaf) { return 'gog' }
        $exe=Join-Path $GameDirectory 'AmnesiaTheBunker.exe'
        if (Test-Path -LiteralPath $exe -PathType Leaf) {
            $hash=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant()
            if ($hash -eq '0ff4a67d332fe8490f69d3a8219bacef120195729a7fcd62b1399455256ae519') { return 'steam' }
            if ($hash -eq '377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5') { return 'epic' }
        }
        if (Test-Path -LiteralPath (Join-Path $GameDirectory '.egstore') -PathType Container) { return 'epic' }
        if ([IO.Path]::GetFullPath($GameDirectory) -match '\\steamapps\\common\\') { return 'steam' }
    } catch {}
    return $null
}
function Get-BunkerVrUpdatePlan($Release,$Manifest,[long]$CurrentBuild,[string]$Edition='') {
    if ($Release.draft -or $Release.prerelease) { return $null }
    if ($Manifest.schema -ne 1 -or $Manifest.product -ne 'BUNKER-VR' -or $Manifest.protocol -ne 1) { throw 'Unsupported update manifest.' }
    $build=[long]$Manifest.build
    if ($build -le $CurrentBuild) { return $null }
    if ($Edition -and $null -ne $Manifest.storefronts -and @($Manifest.storefronts) -notcontains $Edition) {
        throw ('Bunker VR '+$Manifest.version+' does not support the '+$Edition+' edition of Amnesia: The Bunker; it was not downloaded.')
    }
    if ([string]$Manifest.version -notmatch '^\d+\.\d+(?:\.\d+)?-R26[A-Z]{2,}$') { throw 'Invalid update version.' }
    if ([string]$Manifest.sha256 -notmatch '^[a-fA-F0-9]{64}$') { throw 'Invalid installer checksum.' }
    $name=[string]$Manifest.asset
    if ($name -cne ('BUNKER-VR-'+$Manifest.version+'-Setup.exe')) { throw 'Unexpected installer asset name.' }
    $assets=@($Release.assets | Where-Object { $_.name -ceq $name })
    if ($assets.Count -ne 1) { throw 'Release must contain exactly one matching installer.' }
    $asset=$assets[0]
    $size=[long]$Manifest.size
    if ($size -le 0 -or $size -gt 536870912 -or [long]$asset.size -ne $size) { throw 'Unexpected installer size.' }
    if (!(Test-BunkerVrReleaseAsset $asset.browser_download_url $name)) { throw 'Installer is not an official repository release asset.' }
    [pscustomobject]@{Build=$build;Version=[string]$Manifest.version;Url=[string]$asset.browser_download_url;Size=$size;Hash=([string]$Manifest.sha256).ToLowerInvariant();Name=$name}
}
function Test-BunkerVrDownloadedUpdate([string]$Path,$Plan) {
    if ((Get-Item -LiteralPath $Path).Length -ne $Plan.Size) { throw 'Downloaded installer size does not match the release.' }
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $Plan.Hash) { throw 'Downloaded installer checksum does not match the release.' }
}
function Get-BunkerVrUpdateJson([string]$Url) {
    # Decode raw bytes explicitly: Windows PowerShell misdecodes octet-stream UTF-8 as Latin-1.
    # R88l: no progress display (it makes Invoke-WebRequest very slow in Windows PowerShell 5.1); function scope.
    $ProgressPreference='SilentlyContinue'
    $response=Invoke-WebRequest -UseBasicParsing -Uri $Url -Headers @{'User-Agent'='BUNKER-VR-Updater';'Accept'='application/vnd.github+json'} -TimeoutSec 8 -ErrorAction Stop
    $stream=$response.RawContentStream
    if (!$stream) { throw 'Update response has no content stream.' }
    $stream.Position=0
    $reader=New-Object IO.StreamReader($stream,(New-Object Text.UTF8Encoding($false,$true)),$true)
    try { $json=$reader.ReadToEnd() } finally { $reader.Dispose() }
    return ($json | ConvertFrom-Json -ErrorAction Stop)
}
function Confirm-BunkerVrUpdate([string]$Current,[string]$Next) {
    Add-Type -AssemblyName System.Windows.Forms
    [Windows.Forms.MessageBox]::Show("Bunker VR $Next is available. You have $Current.`n`nDownload and install this update now? Your saves and settings will be kept.`n`nChoose No to play your current version.",'Bunker VR update',[Windows.Forms.MessageBoxButtons]::YesNo,[Windows.Forms.MessageBoxIcon]::Information) -eq [Windows.Forms.DialogResult]::Yes
}
# R88l: refused or failed updates are logged here (bounded) and shown once; the launch then continues.
function Write-BunkerVrUpdateLog([string]$Message) {
    try {
        $folder=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'BunkerVR\Installer'
        [void][IO.Directory]::CreateDirectory($folder)
        $path=Join-Path $folder 'updater.log'
        if ((Test-Path -LiteralPath $path) -and (Get-Item -LiteralPath $path).Length -gt 1MB) { Remove-Item -LiteralPath $path -Force }
        [IO.File]::AppendAllText($path,([DateTime]::UtcNow.ToString('o')+' '+$Message+"`r`n"),(New-Object Text.UTF8Encoding($false)))
    } catch {}
}
function Show-BunkerVrUpdateFailure([string]$Message) {
    try {
        Add-Type -AssemblyName System.Windows.Forms
        [void][Windows.Forms.MessageBox]::Show($Message,'Bunker VR update',[Windows.Forms.MessageBoxButtons]::OK,[Windows.Forms.MessageBoxIcon]::Warning)
    } catch {}
}
function Invoke-BunkerVrUpdate([string]$GameDirectory) {
    $stage=$null;$installStarted=$false;$local=$null
    try {
        # Never update underneath a running game. Check-only and stop-only skip this function entirely.
        if (@(Get-Process -Name AmnesiaTheBunker,AmnesiaTheBunker_NoSteam -ErrorAction SilentlyContinue).Count) { return $false }
        $local=Get-Content -LiteralPath (Join-Path $GameDirectory '.bunker-vr-installer\receipt.json') -Raw | ConvertFrom-Json
        [Net.ServicePointManager]::SecurityProtocol=[Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $release=Get-BunkerVrUpdateJson 'https://api.github.com/repos/Bateau01/BUNKER-VR/releases/latest'
        if ($release.draft -or $release.prerelease) { return $false }
        $meta=@($release.assets | Where-Object { $_.name -ceq 'BUNKER-VR-update.json' })
        if ($meta.Count -ne 1) { return $false }
        $url=[string]$meta[0].browser_download_url
        if (!(Test-BunkerVrReleaseAsset $url 'BUNKER-VR-update.json') -or [long]$meta[0].size -gt 16384) { throw 'Invalid update manifest asset.' }
        $plan=Get-BunkerVrUpdatePlan $release (Get-BunkerVrUpdateJson $url) ([long]$local.build) ([string](Get-BunkerVrLocalEdition $GameDirectory))
        if (!$plan) { return $false }
        if (!(Confirm-BunkerVrUpdate ([string]$local.version) $plan.Version)) { return $false }
        $stage=Join-Path ([IO.Path]::GetTempPath()) ('BUNKER-VR-Update-'+[Guid]::NewGuid().ToString('N'))
        [void][IO.Directory]::CreateDirectory($stage)
        $installer=Join-Path $stage $plan.Name
        Write-Host ('Downloading Bunker VR '+$plan.Version+'...')
        $ProgressPreference='SilentlyContinue'   # R88l: function scope; the PS 5.1 progress bar slows the download
        Invoke-WebRequest -UseBasicParsing -Uri $plan.Url -OutFile $installer -TimeoutSec 300 -ErrorAction Stop
        Test-BunkerVrDownloadedUpdate $installer $plan
        $info=New-Object Diagnostics.ProcessStartInfo
        $info.FileName=$installer
        # Windows paths cannot contain quotes; trim the trailing separator before quoting.
        $root=[IO.Path]::GetFullPath($GameDirectory).TrimEnd('\')
        if ($root.Contains('"')) { throw 'Invalid game directory.' }
        $info.Arguments='--update "'+$root+'" --expected-build '+$plan.Build
        $info.UseShellExecute=$false;$info.CreateNoWindow=$true
        Write-Host 'Installing the update...'
        $process=[Diagnostics.Process]::Start($info)
        $installStarted=$true
        try { $process.WaitForExit();if ($process.ExitCode -ne 0) { throw ('Installer failed (code '+$process.ExitCode+'). See %LOCALAPPDATA%\BunkerVR\Installer.') } } finally { $process.Dispose() }
        $installed=Get-Content -LiteralPath (Join-Path $root '.bunker-vr-installer\receipt.json') -Raw | ConvertFrom-Json
        if ([long]$installed.Build -ne $plan.Build) { throw 'The installer did not confirm the requested build.' }
        Write-Host ('Bunker VR '+$plan.Version+' installed successfully. Starting the updated launcher...')
        return $true
    } catch {
        if (Test-Path -LiteralPath (Join-Path $GameDirectory '.bunker-vr-installer\pending')) { throw 'Update recovery is required. Run the installer and select Recover interrupted install.' }
        $failure=$_.Exception.Message
        if ($installStarted) {
            # R88l (audit: a refused or failed update stopped this and every later launch until the update was
            # declined): the installer's transaction leaves the previous installation intact, so the launch continues
            # on it. If the receipt changed anyway, restart the launcher so its check runs on what is installed now.
            Write-BunkerVrUpdateLog ('Update to '+$plan.Version+' failed: '+$failure)
            $now=$null
            try { $now=[long](Get-Content -LiteralPath (Join-Path $GameDirectory '.bunker-vr-installer\receipt.json') -Raw | ConvertFrom-Json).Build } catch {}
            if ($null -ne $now -and $local -and $now -ne [long]$local.build) {
                Write-Warning ('Bunker VR update reported a failure but the installation changed: '+$failure+' Restarting the launcher to check it.')
                return $true
            }
            Show-BunkerVrUpdateFailure ('Bunker VR '+$plan.Version+' was not installed: '+$failure+"`n`nBunker VR starts with your installed version "+[string]$local.version+'. Details: %LOCALAPPDATA%\BunkerVR\Installer.')
            Write-Warning ('Bunker VR update was not installed: '+$failure+' Continuing with the installed version.')
            return $false
        }
        Write-BunkerVrUpdateLog ('Update not applied: '+$failure)
        Write-Warning ('Bunker VR update was not applied: '+$failure+' Continuing with the installed version.')
        return $false
    } finally {
        if ($stage -and (Test-Path -LiteralPath $stage)) { try { $resolved=[IO.Path]::GetFullPath($stage); $tempRoot=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')+'\'; if (!$resolved.StartsWith($tempRoot,[StringComparison]::OrdinalIgnoreCase) -or [IO.Path]::GetFileName($resolved) -notmatch '^BUNKER-VR-Update-[a-f0-9]{32}$') { throw 'Unexpected download directory.' }; Remove-Item -LiteralPath $resolved -Recurse -Force -ErrorAction Stop } catch { Write-Warning ('Update download retained at '+$stage) } }
    }
}
