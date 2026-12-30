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
   $links=@($form.Controls | Where-Object { $_.AccessibleRole -eq [Windows.Forms.AccessibleRole]::Link })
   if($links.Count -ne 1 -or $links[0].AccessibleName -cne 'Kitxwa Studio' -or $links[0].AccessibleDescription -ne 'https://kitxwa.com/'){throw 'Missing Kitxwa Studio link'}
   $link=$links[0]
   $bitmap=[Drawing.Bitmap]::new($link.Width,$link.Height)
   try{
    $link.DrawToBitmap($bitmap,$link.ClientRectangle)
    # Check that both parts of the wordmark rendered, including the Studio badge.
    foreach($part in 0.1,0.6){
     $ink=0
     for($x=[int]($part*$bitmap.Width);$x -lt ($part+0.2)*$bitmap.Width;$x++){
      for($y=0;$y -lt $bitmap.Height;$y++){if($bitmap.GetPixel($x,$y).R -gt 160){$ink++}}
     }
     if($ink -lt 30){throw 'Incomplete studio logo'}
    }
   }finally{$bitmap.Dispose()}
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
