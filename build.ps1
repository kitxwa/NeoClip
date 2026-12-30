param([string]$Compiler, [string]$ObsRoot = "$env:ProgramFiles\obs-studio", [switch]$SkipRuntime, [switch]$SkipSetup)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 if (!$Compiler) {
   $clang=Get-Command 'clang++.exe' -ErrorAction SilentlyContinue
   if($clang){$Compiler=$clang.Source}else{$Compiler="$env:ProgramFiles\Windhawk\Compiler\bin\clang++.exe"}
 }
 if(!(Test-Path -LiteralPath $Compiler)){throw "Provide the path to LLVM-MinGW clang++.exe with -Compiler"}
 [void](New-Item -ItemType Directory -Force -Path 'build')
 if(!$SkipRuntime){& .\tools\runtime.ps1 -ObsRoot $ObsRoot}
 & $Compiler --target=x86_64-w64-mingw32 -std=c++20 -static -O2 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -mwindows -municode src\app.cpp -o dist\NeoClip.exe -luser32 -lgdi32 -lgdiplus -ld2d1 -ldwrite -lwinmm -ladvapi32 -ldwmapi -lole32 -luuid -lshell32 -lpsapi -lshcore -lcomdlg32
 if($LASTEXITCODE){throw 'C++ build failed'}
 & .\tools\icon.ps1
 $csc="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
 & .\build\brand.exe build\NeoClip.exe dist\NeoClip.exe
 if($LASTEXITCODE){throw 'Native branding failed'}
 foreach($f in 'README.md','AUTHORS.md','THIRD-PARTY.txt','COPYING'){Copy-Item -LiteralPath $f -Destination dist -Force}
 if(!$SkipSetup){
  Add-Type -AssemblyName System.IO.Compression
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $previous=Join-Path $PSScriptRoot 'tools\previous.manifest'
  $sha=[Security.Cryptography.SHA256]::Create()
  function Get-InventoryRow([string]$path,[string]$relative){
    $stream=[IO.File]::OpenRead($path)
    try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}
    finally{$stream.Dispose()}
    return "$hash $relative"
  }
  $rows=@()
  $external=@{}
  foreach($line in Get-Content tools/obs31.manifest){$external[$line.Substring(65)]=$line.Substring(0,64)}
  $dest=Join-Path $PSScriptRoot ("build\payload.zip")
  $zip=[IO.Compression.ZipArchive]::new([IO.File]::Create($dest),[IO.Compression.ZipArchiveMode]::Create)
  $root=(Resolve-Path -LiteralPath dist).Path
  try{
   & $csc /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /win32icon:build\NeoClip.ico /out:dist\NeoClip.Update.exe /resource:tools\release-public.txt,PublicKey /resource:tools\revision.txt,Revision tools\update.cs
   if($LASTEXITCODE){throw 'Updater failed'}
   foreach ($file in (Get-ChildItem -LiteralPath dist -File -Recurse)) {
    $sub=$file.FullName.Substring($root.Length+1).Replace('\','/')
    if($sub -match '^(README\.md|AUTHORS\.md|THIRD-PARTY.txt|COPYING|NeoClip.exe|NeoClip\.Update\.exe|obs-(nvenc-test|amf-test|qsv-test|ffmpeg-mux)\.exe|bin/64bit/(offline\.config|[\w.-]+\.dll)|obs-plugins/64bit/[\w.-]+\.dll|data/[\w./-]+\.(ini|json|effect|txt))$'){
      if($sub -match '^(bin/|data/|obs-plugins/|obs-)' -and $sub -notin @("bin/64bit/offline.config")){
       $source=if($sub -like "obs-*.exe"){"bin/64bit/$sub"}else{$sub}
       if(!(Test-Path -LiteralPath (Join-Path $ObsRoot $source) -PathType Leaf)){throw "Unexpected runtime file: $sub"}
      }
      $row=Get-InventoryRow $file.FullName $sub
      $rows+=$row
      if($external.ContainsKey($sub)){
       if($row.Substring(0,64) -cne $external[$sub]){throw "Use stock OBS Studio 31.0.1 x64. Hash mismatch: $sub"}
       $external.Remove($sub)
      }elseif($sub -match "^(bin/|data/|obs-)" -and $sub -ne "bin/64bit/offline.config"){throw "Unlisted file: $sub"}
      [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$file.FullName,$sub)
    }
   }
   if($external.Count){throw "Missing required OBS files"}
   foreach($file in (Get-ChildItem -LiteralPath src,tools,tests,build.ps1,CMakeLists.txt,README.md,AUTHORS.md,TESTS.md,COPYING,THIRD-PARTY.txt -Recurse -File)){
    $sub=$file.FullName.Substring($PSScriptRoot.Length+1).Replace('\','/')
    if($sub -match '\.(inl|hpp|cpp|cs|ps1|txt|md|manifest)$' -or $sub -eq 'COPYING'){
     $rows+=Get-InventoryRow $file.FullName ('source/'+$sub)
     [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$file.FullName,('source/'+$sub))
    }
   }
   $manifest=Join-Path $PSScriptRoot ("build\inventory.txt")
   $uninstaller=Join-Path $PSScriptRoot ("build\Uninstall.exe")
   [IO.File]::WriteAllLines($manifest,[string[]]$rows)
   & $csc /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /win32icon:build\NeoClip.ico "/out:$uninstaller" "/resource:$manifest,Inventory" tools\uninstall.cs tools\package.cs
   if($LASTEXITCODE){throw 'Uninstaller build failed'}
   Copy-Item -LiteralPath $uninstaller -Destination 'dist\Uninstall.exe' -Force
   [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$uninstaller,'Uninstall.exe')
   $rows+=Get-InventoryRow $uninstaller 'Uninstall.exe'
   [IO.File]::WriteAllLines($manifest,[string[]]$rows)
  }finally{$zip.Dispose()}
  # Previous inventories allow both legacy packages to upgrade to the same build.
  $patches=@(Get-ChildItem -LiteralPath tools -Filter '???-*.manifest' -File | Where-Object { $_.Name -match '^\d{3}-' } | Sort-Object Name | ForEach-Object { "/resource:$($_.FullName),Patch-$($_.BaseName)" })
  & $csc /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /win32icon:build\NeoClip.ico /out:NeoClip_Setup.exe /resource:tools\revision.txt,Revision /reference:System.IO.Compression.dll "/resource:$dest,Payload" "/resource:$manifest,Inventory" "/resource:$previous,Previous" "/resource:src\studio.inl,StudioMark" @patches /reference:System.Drawing.dll tools\setupview.cs tools\setup.cs tools\package.cs
  if($LASTEXITCODE){throw 'Setup build failed'}
 }
} finally {Pop-Location}
