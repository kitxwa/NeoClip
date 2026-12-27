param([string]$Setup = (Join-Path (Split-Path $PSScriptRoot) 'NeoClip_Setup.exe'))
$ErrorActionPreference='Stop'
$asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($Setup))
if($asm.GetType('ObsRuntime')){throw 'Download fallback still compiled'}
$zip=[IO.Compression.ZipArchive]::new($asm.GetManifestResourceStream('Payload'))
try {
 $rows=Get-Content "$PSScriptRoot/../tools/obs31.manifest"
 if($rows.Count -ne 66){throw 'Unexpected runtime file count'}
 foreach($row in $rows){
  $file=$row.Substring(65)
  $entry=$zip.GetEntry($file)
  if(!$entry){throw "Missing $file"}
  $s=$entry.Open()
  try{if((Get-FileHash -InputStream $s).Hash -ne $row.Substring(0,64)){throw "Invalid $file"}}finally{$s.Dispose()}
 }
 'Offline payload: 66/66 OK'
}finally{$zip.Dispose()}
