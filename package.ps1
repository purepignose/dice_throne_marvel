param([string]$Executable='Panther.exe')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$sfml=if($env:SFML_HOME){$env:SFML_HOME}else{'C:\SFML-2.6.2'}
$target=Join-Path $PSScriptRoot 'Panther-LAN.zip'
$dest=Join-Path $PSScriptRoot 'Panther-LAN.new.zip'
$base='assets/charactors/black_panther'
$files=@('Panther.exe','openal32.dll','assets/audio/roll.wav','assets/audio/stop.wav','assets/audio/card.wav','assets/audio/skill.wav','assets/audio/hit.wav','assets/audio/pulse.wav','README.md','NOTICE.txt','assets/heroes/black_panther.json')
$files+=@(Get-ChildItem -Path 'assets/marvel/*/portrait.png' -File | ForEach-Object { 'assets/marvel/'+$_.Directory.Name+'/portrait.png' })
$files+=@(Get-ChildItem -Path 'assets/ui/skylines-*.png' -File | ForEach-Object { 'assets/ui/'+$_.Name })
$files+=@(Get-ChildItem -Path 'assets/season1/*/portrait.png' -File | ForEach-Object { 'assets/season1/'+$_.Directory.Name+'/portrait.png' })
$files+=@(Get-ChildItem -LiteralPath 'assets/marvel','assets/season1' -Recurse -File | Where-Object {
    $_.FullName -notlike '*\black_panther\*' -and ($_.BaseName -in @('deck','reference','dice','board','illusions') -or $_.Directory.Name -eq 'tokens')
} | ForEach-Object { $_.FullName.Substring($PSScriptRoot.Length+1).Replace('\','/') })
$files+=@(Get-ChildItem -LiteralPath $base -Recurse -File | Where-Object { $_.Name -notin @('cards.png','dice.png','box.jpg') } | ForEach-Object { $_.FullName.Substring($PSScriptRoot.Length+1).Replace('\','/') })
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::Open($dest,[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach($file in $files){
        $source=if($file -eq 'Panther.exe'){$Executable}else{$file}
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path $PSScriptRoot $source),$file,[IO.Compression.CompressionLevel]::Fastest)
    }
    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path $sfml 'license.md'),'SFML-license.md')
} finally { $archive.Dispose() }
Move-Item -LiteralPath $dest -Destination $target -Force
Get-Item $target | Select-Object Name,Length
