param([switch]$Rebuild)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if(!(Test-Path -LiteralPath $vswhere)){throw 'Install Visual Studio 2022 or Build Tools with Desktop development with C++.'}
$msbuild=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if(!$msbuild){throw 'MSVC x86/x64 build tools were not found.'}
$target=if($Rebuild){'Rebuild'}else{'Build'}
& $msbuild (Join-Path $root 'build-config\BuffRegistrationPlugin.vcxproj') "/t:$target" /p:Configuration=Release /p:Platform=Win32 /v:minimal /nologo
if($LASTEXITCODE -ne 0){throw "Build failed ($LASTEXITCODE)."}
$release=Join-Path $root 'Release'
New-Item -ItemType Directory -Path $release -Force|Out-Null
$files=@{
 'BuffRegistrationPlugin.dll'='build\Win32\Release\BuffRegistrationPlugin.dll'
 'BuffRegistration.ini'='config\BuffRegistration.ini'
 'BuffRegistration.xui'='resources\BuffRegistration.xui'
 'README.txt'='docs\USAGE.txt'
 'LICENSE'='LICENSE'
}
foreach($name in $files.Keys){Copy-Item -LiteralPath (Join-Path $root $files[$name]) -Destination (Join-Path $release $name) -Force}
$hashes=foreach($name in @($files.Keys|Sort-Object)){((Get-FileHash -LiteralPath (Join-Path $release $name) -Algorithm SHA256).Hash.ToLowerInvariant())+'  '+$name}
[IO.File]::WriteAllLines((Join-Path $release 'SHA256SUMS.txt'),[string[]]$hashes,[Text.UTF8Encoding]::new($false))
Write-Output "Release ready: $release"
