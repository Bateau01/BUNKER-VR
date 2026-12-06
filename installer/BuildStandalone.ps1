param([Parameter(Mandatory)][ValidateRange(1,99999)][int]$BuildNumber,[string]$OutputDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$stage=Join-Path $root "build/installer/candidate$BuildNumber"
$manifest=Get-Content -Raw -LiteralPath (Join-Path $stage 'installer-manifest.json') | ConvertFrom-Json
if($manifest.Build -ne $BuildNumber){throw 'Candidate identity mismatch'}
if ($manifest.Version -cnotmatch '^[0-9]+\.[0-9]{2}-(R26[A-Z]{2,}|S26AA|[0-9]{5})$' -and $manifest.Version -cnotmatch '^[0-9]+\.[0-9]+\.[0-9]+-R26[A-Z]{2,}$'){throw 'Invalid public release version'}
# The window shows the full version like SOMA VR ("Bunker VR | 1.01-R26NZ"); file version <major>.<minor>.0.<build>
# (1.01 -> 1.1.0.<build>; SetupCommand checks only the revision). The single 1954 release used "v1.0.1".
if ($manifest.Version -cmatch '^([0-9]+\.[0-9]+\.[0-9]+)-R26'){$displayVersion='v'+$Matches[1];$fileVersion=$Matches[1]}
elseif ($manifest.Version -cmatch '^([0-9]+)\.([0-9]{2})-'){$displayVersion=$manifest.Version;$fileVersion=('{0}.{1}.0' -f [int]$Matches[1],[int]$Matches[2])}
else {throw 'Invalid public release version'}
$fileName="BUNKER-VR-$($manifest.Version)-Setup.exe"
if(!$OutputDirectory){$OutputDirectory=Join-Path $root 'build/installer/standalone'}
[void][IO.Directory]::CreateDirectory($OutputDirectory)
$out=Join-Path $OutputDirectory $fileName
if((Test-Path -LiteralPath $out) -or (Test-Path -LiteralPath ($out+'.build.json'))){throw "Existing installer: $out"}
$archive=Join-Path $root ("build/installer/payload-$BuildNumber-"+[guid]::NewGuid().ToString('N')+'.zip')
Add-Type -AssemblyName System.IO.Compression.FileSystem
$compiler=Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$sources=@('SetupCommand.cs','SetupWindow.cs','Transaction.cs','Discovery.cs','Package.cs') | ForEach-Object {Join-Path $PSScriptRoot $_}
$candidateExe=[IO.Path]::ChangeExtension($archive,'exe')
$metadata=[IO.Path]::ChangeExtension($archive,'cs')
$inputHashes=[ordered]@{}
foreach($relative in @('BuildStandalone.ps1','SetupCommand.cs','SetupWindow.cs','Transaction.cs','Discovery.cs','Package.cs','installer.manifest','art/bunker.ico','art/poster.jpg','art/capsule.jpg')){
    $inputHashes["installer/$relative"]=(Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $relative)).Hash.ToLowerInvariant()
}
$manifestHash=(Get-FileHash -LiteralPath (Join-Path $stage 'installer-manifest.json')).Hash.ToLowerInvariant()
$receiptScratch=[IO.Path]::ChangeExtension($archive,'json')
try {
[IO.Compression.ZipFile]::CreateFromDirectory($stage,$archive)
[IO.File]::WriteAllText($metadata,('[assembly:System.Reflection.AssemblyCompany("Bateau1")][assembly:System.Reflection.AssemblyProduct("Amnesia: The Bunker VR")][assembly:System.Reflection.AssemblyTitle("Bunker VR Setup")][assembly:System.Reflection.AssemblyFileVersion("{2}.{1}")][assembly:System.Reflection.AssemblyInformationalVersion("{0}")]' -f $displayVersion,$BuildNumber,$fileVersion))
$art=@("/win32icon:$PSScriptRoot/art/bunker.ico","/resource:$PSScriptRoot/art/poster.jpg,BunkerVR.poster.jpg","/resource:$PSScriptRoot/art/capsule.jpg,BunkerVR.capsule.jpg")
& $compiler /nologo /target:winexe /platform:x64 /optimize+ "/out:$candidateExe" "/resource:$archive,BunkerVR.payload.zip" "/win32manifest:$PSScriptRoot/installer.manifest" /r:System.IO.Compression.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll $art $metadata $sources
if($LASTEXITCODE -ne 0){throw 'Standalone installer compilation failed'}
foreach($name in $inputHashes.Keys){
    if((Get-FileHash -LiteralPath (Join-Path $root $name)).Hash -ine $inputHashes[$name]){throw "Installer input changed while compiling: $name"}
}
$checkArchive=[IO.Compression.ZipFile]::OpenRead($archive)
try {
    $entry=$checkArchive.GetEntry('installer-manifest.json')
    $stream=$entry.Open()
    $sha=[Security.Cryptography.SHA256]::Create()
    try {
        $embedded=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()
        if($embedded -cne $manifestHash){throw 'Embedded manifest changed during compilation'}
    } finally {$sha.Dispose();$stream.Dispose()}
} finally {$checkArchive.Dispose()}
$binaryHash=Get-FileHash -LiteralPath $candidateExe
$buildReceipt=[ordered]@{build=$BuildNumber;version=$manifest.Version;installer_sha256=$binaryHash.Hash.ToLowerInvariant()
    payload_sha256=$manifestHash
    source_sha256=$inputHashes}
[IO.File]::WriteAllText($receiptScratch,($buildReceipt | ConvertTo-Json -Depth 4))
[IO.File]::Move($receiptScratch,$out+'.build.json')
try {
    [IO.File]::Move($candidateExe,$out)
} catch {
    [IO.File]::Delete($out+'.build.json')
    throw
}
Get-FileHash -LiteralPath $out
} finally {
    # Only remove unique scratch files created during this compilation.
    foreach($scratch in @($archive,$metadata,$candidateExe,$receiptScratch)){
        if([IO.File]::Exists($scratch)){[IO.File]::Delete($scratch)}
    }
}
