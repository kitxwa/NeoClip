$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$csc="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
[void](New-Item -ItemType Directory -Force -Path "$root\build")
& $csc /nologo /target:exe /platform:x64 /optimize+ /codepage:65001 "/out:$root\build\brand.exe" /reference:System.Drawing.dll "$PSScriptRoot\brand.cs"
if($LASTEXITCODE){throw 'Resource tool build failed'}
& "$root\build\brand.exe" --icon "$root\build\NeoClip.ico"
if($LASTEXITCODE){throw 'Icon generation failed'}
& $csc /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 "/win32icon:$root\build\NeoClip.ico" "/out:$root\build\NeoClip.exe" "$PSScriptRoot\launcher.cs"
if($LASTEXITCODE){throw 'Resource template build failed'}
