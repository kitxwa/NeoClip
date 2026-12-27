param([string]$Setup=(Join-Path (Split-Path $PSScriptRoot) 'NeoClip_Setup.exe'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
$asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($Setup))
$view=$asm.GetType('SetupView')
$lang=$asm.GetType('Lang')
$folder=Join-Path ([IO.Path]::GetTempPath()) ('NeoClipLocale-'+[Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($folder)
foreach($update in $false,$true){
 if($update){[IO.File]::WriteAllText("$folder/NeoClip.exe",'fixture')}
 $form=[Activator]::CreateInstance($view,@([string]$folder,"NeoClip 1.0",$null))
 try{
  $boxes=@($form.Controls |Where-Object {$_ -is [Windows.Forms.CheckBox]})
  if($boxes.Count -ne 2){throw 'Missing options'}
  $boxes[0].Checked=$false
  if($update -and !$lang.GetField('English').GetValue($null)){throw 'Installer forgot language'}
  foreach($english in $false,$true){
   [void]$view.GetMethod('SwitchLanguage',[Reflection.BindingFlags]'Instance,NonPublic').Invoke($form,@($english))
   $expected=if($english){if($update){'Update'}else{'Install'}}else{if($update){'Обновить'}else{'Установить'}}
   if($form.Controls.Text -notcontains $expected -or $boxes[0].Checked){throw 'Language or checkbox state mismatch'}
   foreach($a in $form.Controls){
    if(!$form.ClientRectangle.Contains($a.Bounds)){throw $a.Text}
    foreach($c in $form.Controls){if($a -ne $c -and $a.Bounds.IntersectsWith($c.Bounds)){throw "$($a.Text) overlaps $($c.Text)"}}
   }
   if(!$lang.GetMethod('Save').Invoke($null,@([string]$folder))){throw 'Language save failed'}
   $lang.GetField('English').SetValue($null,!$english)
   $lang.GetMethod('Load').Invoke($null,@([string]$folder))
   if($lang.GetField('English').GetValue($null) -ne $english){throw 'Language round-trip'}
  }
 }finally{$form.Dispose()}
}
'Setup RU/EN, existing install, layout and persistence OK'
