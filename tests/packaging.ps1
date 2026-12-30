param([switch]$Upgrade,[switch]$Patch1,[switch]$Patch2,[switch]$Patch3,[switch]$Patch4,[switch]$From090,[switch]$From091,[switch]$From092,[switch]$From093,[switch]$From094,[switch]$From095,[switch]$From096,[switch]$From097,[switch]$From098,[switch]$From099)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Split-Path $PSScriptRoot)).Path
$work=Join-Path $root ('build\Install-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $work)
function Invoke-SetupCheck([string]$Exe,[string]$Mode,[string]$Target){
 $line=if($Target){"$Mode ""$Target"""}else{$Mode}
 $p=Start-Process -FilePath $Exe -ArgumentList $line -WindowStyle Hidden -Wait -PassThru
 if($p.ExitCode){throw "$Exe $Mode exited with $($p.ExitCode)"}
}
$origins=if($Upgrade -or $Patch1 -or $Patch2 -or $Patch3 -or $Patch4 -or $From090 -or $From091 -or $From092 -or $From093 -or $From094){@('Local','Lite')}else{@('Local')}
if(Test-Path -LiteralPath (Join-Path $root 'NeoClip_Lite_Setup.exe')){throw 'Unexpected second setup'}
foreach($flavor in $origins){
 $app=if($flavor -eq 'Local'){'NeoClip_Setup.exe'}else{'NeoClip_Lite_Setup.exe'}
 $setup=Join-Path $root 'NeoClip_Setup.exe'
 $dest=Join-Path $work ("NeoClip 0.8 "+$flavor)
 if($From099){
  Invoke-SetupCheck (Join-Path $root "build\backup099\$app") '--verify' $dest
 }elseif($From098){
  Invoke-SetupCheck (Join-Path $root "build\backup098\$app") '--verify' $dest
 }elseif($From097){
  Invoke-SetupCheck (Join-Path $root "build\backup097\$app") '--verify' $dest
 }elseif($From096){
  Invoke-SetupCheck (Join-Path $root "build\backup096\$app") '--verify' $dest
 }elseif($From095){
  Invoke-SetupCheck (Join-Path $root "build\backup095\$app") '--verify' $dest
 }elseif($From094){
  Invoke-SetupCheck (Join-Path $root "build\backup094\$app") '--verify' $dest
 }elseif($From093){
  Invoke-SetupCheck (Join-Path $root "build\backup093\$app") '--verify' $dest
 }elseif($From092){
  Invoke-SetupCheck (Join-Path $root "build\backup092\$app") '--verify' $dest
 }elseif($From091){
  Invoke-SetupCheck (Join-Path $root "build\backup091\$app") '--verify' $dest
 }elseif($From090){
  Invoke-SetupCheck (Join-Path $root "build\backup090\$app") '--verify' $dest
 }elseif($Patch4){
  Invoke-SetupCheck (Join-Path $root "build\backup084\$app") '--verify' $dest
 }elseif($Patch3){
  Invoke-SetupCheck (Join-Path $root "build\v083$flavor.exe") '--verify' $dest
 }elseif($Patch2){
  Invoke-SetupCheck (Join-Path $root "build\v082$flavor.exe") '--verify' $dest
 }elseif($Patch1){
  Invoke-SetupCheck (Join-Path $root "build\v081$flavor.exe") '--verify' $dest
 }elseif($Upgrade){
  Invoke-SetupCheck (Join-Path $root "build\v080$flavor.exe") '--verify' $dest
 }else{
  [void](New-Item -ItemType Directory -Path $dest)
  Invoke-SetupCheck $setup '--verify' $dest
 }
 $clips=Join-Path $dest 'Clips'
 [void](New-Item -ItemType Directory -Path $clips)
 $safe=@('Clips\personal.mp4','NeoClip.ini','notes.txt')
 if($From092 -and $flavor -eq 'Lite'){$safe+='source\src\autoview.inl'}
 foreach($file in $safe){[IO.File]::WriteAllText((Join-Path $dest $file),'keep')}
 Invoke-SetupCheck $setup '--verify-upgrade' $dest
 Invoke-SetupCheck $setup '--verify-upgrade' $dest
 if(Get-ChildItem -LiteralPath $dest -Filter '.update-*' -Force){throw 'Staging files remain'}
 $engine=Join-Path $dest 'bin\64bit\NeoClip08.exe'
 if(Test-Path -LiteralPath $engine){throw 'Legacy executable still installed'}
 $launcher=Join-Path $dest 'NeoClip.exe'
 if((Get-FileHash -LiteralPath $launcher).Hash -ne (Get-FileHash -LiteralPath (Join-Path $root 'dist\NeoClip.exe')).Hash){throw 'Wrong executable'}
 if(Test-Path -LiteralPath (Join-Path $dest 'runtime-files.txt')){throw 'Legacy inventory still present'}
 if(!(Select-String -LiteralPath (Join-Path $dest 'AUTHORS.md') -SimpleMatch 'kitxwa')){throw 'Missing credits'}
 foreach($binary in @($setup,$launcher,(Join-Path $dest 'Uninstall.exe'))){
  $info=(Get-Item -LiteralPath $binary).VersionInfo
  $company=if($binary -eq $setup){'Kitxwa Studio'}else{'kitxwa'}
  if($info.FileDescription -ne 'NeoClip' -or $info.FileVersion -ne '1.0.0.0' -or $info.CompanyName -cne $company){throw "Incorrect branding in $binary"}
 }
 Invoke-SetupCheck $launcher '--check' ''
 $safe+='README.md'
 [IO.File]::WriteAllText((Join-Path $dest 'README.md'),'keep')
 $u=Join-Path $dest 'Uninstall.exe'
 # Exercise the inventory code solely against our disposable local fixture.
 $targetRoot=(Resolve-Path -LiteralPath $dest).Path+'\'
 if(!$targetRoot.StartsWith($work+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid fixture'}
 $module=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($u))
 # Exercise the same shortcut implementation, with a disposable Programs folder.
 $programs=Join-Path $work ('Programs '+$flavor)
 [void](New-Item -ItemType Directory -Path $programs)
 $link=Join-Path $programs 'NeoClip.lnk'
 $owner=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($setup)).GetType('StartMenu')
 if(!$owner){throw 'Installer has no Start menu integration'}
 $writer=$owner.GetMethod('Register')
 $reader=$module.GetType('StartMenu').GetMethod('Unregister')
 if(!$writer.Invoke($null,@([string]$dest,[string]$programs)) -or !$writer.Invoke($null,@([string]$dest,[string]$programs))){throw 'Shortcut failed'}
 $ws=New-Object -ComObject WScript.Shell
 $entry=$ws.CreateShortcut($link)
 if(!(Test-Path -LiteralPath $link) -or $entry.TargetPath -ne $launcher -or $entry.WorkingDirectory -ne $dest -or $entry.Arguments){throw 'Wrong Start menu entry'}
 $reader.Invoke($null,@([string]$work,[string]$programs))
 if(!(Test-Path -LiteralPath $link)){throw 'Removed another installation shortcut'}
 $reader.Invoke($null,@([string]$dest,[string]$programs))
 if(Test-Path -LiteralPath $link){throw 'Orphaned shortcut'}
 $entry.TargetPath=(Join-Path $env:SystemRoot 'explorer.exe')
 $entry.Save()
 $digest=(Get-FileHash -LiteralPath $link).Hash
 if(!$writer.Invoke($null,@([string]$dest,[string]$programs))){throw 'Name conflict'}
 $reader.Invoke($null,@([string]$dest,[string]$programs))
 if((Get-FileHash -LiteralPath $link).Hash -ne $digest -or @(Get-ChildItem -LiteralPath $programs -Filter '*.lnk').Count -ne 1){throw 'Foreign link changed'}
 $method=$module.GetType('Uninstall').GetMethod('RemovePackage',[Reflection.BindingFlags]'Static,NonPublic')
 $kept=$method.Invoke($null,@($targetRoot))
 if($kept -ne 1 -or (Test-Path -LiteralPath $engine) -or (Test-Path -LiteralPath $launcher)){throw "Incorrect removal $kept"}
 foreach($file in $safe){if([IO.File]::ReadAllText((Join-Path $dest $file)) -ne 'keep'){throw "File was changed: $file"}}
 $remaining=Get-ChildItem -LiteralPath $dest -Recurse -File -Force
 if($remaining.Count -ne ($safe.Count+1)){throw "Unexpected file count $($remaining.Count)"}
 Write-Output "$flavor OK. Launch, update, second update, removal, preservation."
}
