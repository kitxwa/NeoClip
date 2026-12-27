param([string]$ObsRoot = "$env:ProgramFiles\obs-studio")
$ErrorActionPreference = 'Stop'
$root = Join-Path (Split-Path $PSScriptRoot) 'dist'
$bin = Join-Path $root 'bin\64bit'
$modules = Join-Path $root 'obs-plugins\64bit'
$data = Join-Path $root 'data\obs-plugins'
foreach ($dir in @($bin,$modules,$data)) { [void](New-Item -ItemType Directory -Force -Path $dir) }
foreach ($file in 'obs.dll','obs-ffmpeg-mux.exe','obs-nvenc-test.exe','obs-amf-test.exe','obs-qsv-test.exe','libobs-d3d11.dll','libobs-winrt.dll','libx264-164.dll','avcodec-61.dll','avformat-61.dll','avutil-59.dll','swscale-8.dll','swresample-5.dll','avfilter-10.dll','avdevice-61.dll','srt.dll','librist.dll','libcurl.dll','zlib.dll','w32-pthreads.dll') {
 Copy-Item -LiteralPath "$ObsRoot\bin\64bit\$file" -Destination $(if($file.EndsWith(".exe")){$root}else{$bin})
}
Copy-Item -LiteralPath "$ObsRoot\data\libobs" -Destination "$root\data" -Recurse -Force
foreach ($plugin in 'obs-outputs','obs-ffmpeg','obs-nvenc','obs-x264','obs-qsv11','win-capture','win-wasapi','image-source') {
 Copy-Item -LiteralPath "$ObsRoot\obs-plugins\64bit\$plugin.dll" -Destination $modules
 [void](New-Item -ItemType Directory -Path "$data\$plugin\locale" -Force)
 foreach ($lang in 'en-US','ru-RU') {
  if(Test-Path -LiteralPath "$ObsRoot\data\obs-plugins\$plugin\locale\$lang.ini") {
   Copy-Item -LiteralPath "$ObsRoot\data\obs-plugins\$plugin\locale\$lang.ini" -Destination "$data\$plugin\locale"
  }
 }
}
Copy-Item -LiteralPath "$ObsRoot\data\obs-plugins\win-capture\compatibility.json" -Destination "$data\win-capture"

'NeoClip • offline' | Set-Content -LiteralPath "$bin\offline.config"
