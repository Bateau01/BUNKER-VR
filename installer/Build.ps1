param([switch]$Tests, [int]$BuildNumber, [string]$EpicExecutable)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$game=Split-Path -Parent $root
$output=Join-Path $root 'build\installer'
[void][IO.Directory]::CreateDirectory($output)
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if(!(Test-Path -LiteralPath $compiler)){throw '.NET Framework C# compiler is unavailable.'}
$artifacts=@()
foreach($entry in @('PackageCommand','TransactionTests','PackageTests','StorefrontPayloadTests','PayloadCompositionTests','LongPathTests','DiscoveryTests','SetupCommand','SetupTests')){
    $sources=@((Join-Path $PSScriptRoot 'Transaction.cs'),(Join-Path $PSScriptRoot ($entry+'.cs')))
    if($entry -in @('PackageCommand','PackageTests','StorefrontPayloadTests','PayloadCompositionTests','SetupCommand','SetupTests')){$sources+=(Join-Path $PSScriptRoot 'Package.cs')}
    if($entry -in @('PackageCommand','DiscoveryTests','SetupCommand','SetupTests')){$sources+=(Join-Path $PSScriptRoot 'Discovery.cs')}
    if($entry -in @('SetupCommand','SetupTests')){$sources+=(Join-Path $PSScriptRoot 'SetupWindow.cs')}
    $name=if($entry -eq 'PackageCommand'){'BunkerVR-Package-Development'}else{$entry}
    if($entry -eq 'SetupCommand'){$name='BunkerVR-Setup-Development'}
    $binary=Join-Path $output ($name+'.exe')
    $target=if($entry -eq 'SetupCommand'){'winexe'}else{'exe'}
    $art=@()
    if($entry -in @('SetupCommand','SetupTests')){
        $art=@("/win32icon:$PSScriptRoot/art/bunker.ico","/resource:$PSScriptRoot/art/poster.jpg,BunkerVR.poster.jpg","/resource:$PSScriptRoot/art/capsule.jpg,BunkerVR.capsule.jpg")
    }
    & $compiler /nologo "/target:$target" /platform:x64 /optimize+ "/out:$binary" "/win32manifest:$PSScriptRoot\installer.manifest" /r:System.IO.Compression.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll $art $sources
    if($LASTEXITCODE -ne 0){throw "Compilation failed: $entry"}
    $artifacts+=@{path=$binary;sha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash.ToLowerInvariant()}
}
$report=[ordered]@{status='development components only; not a release installer';artifacts=$artifacts;inputs=@();tests=@()}
foreach($path in @(Get-ChildItem -LiteralPath $PSScriptRoot -File)){
    $report.inputs+=@{path=$path.Name;sha256=(Get-FileHash -LiteralPath $path.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
}
if($Tests){
    if(!$BuildNumber){
        $BuildNumber=Get-ChildItem -LiteralPath $output -Directory |
            Where-Object { $_.Name -match '^candidate[0-9]+$' -and (Test-Path -LiteralPath (Join-Path $_.FullName 'installer-manifest.json')) } |
            ForEach-Object { [int]$_.Name.Substring(9) } | Sort-Object -Descending | Select-Object -First 1
    }
    if(!$BuildNumber){throw 'Stage a candidate before running the payload tests.'}
    $suite=Join-Path $output ('batch-'+[Guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($suite)
    foreach($entry in @('TransactionTests','PackageTests','StorefrontPayloadTests','LongPathTests','PayloadCompositionTests','DiscoveryTests')){
        $argsForTest=@((Join-Path $suite $entry))
        if($entry -eq 'PackageTests'){$argsForTest+=(Join-Path $game 'AmnesiaTheBunker.exe')}
        if($entry -eq 'StorefrontPayloadTests'){
            # Steam also distributes this exact Epic binary as its alternate offline executable.
            if(!$EpicExecutable){$EpicExecutable=Join-Path $game 'AmnesiaTheBunker_NoSteam.exe'}
            $argsForTest+=@((Join-Path $game 'AmnesiaTheBunker.exe'),$EpicExecutable)
        }
        if($entry -eq 'PayloadCompositionTests'){$argsForTest=@($game,(Join-Path $output "candidate$BuildNumber"),(Join-Path $suite $entry))}
        $log=Join-Path $suite ($entry+'.txt')
        & (Join-Path $output ($entry+'.exe')) @argsForTest *> $log
        $exitCode=$LASTEXITCODE
        $report.tests+=@{name=$entry;exit_code=$exitCode;log=$log}
        if($exitCode -ne 0){$report|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $output 'component-build.json') -Encoding UTF8;throw "Test failed: $log"}
    }
}
$report|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $output 'component-build.json') -Encoding UTF8
$report|ConvertTo-Json -Depth 6
