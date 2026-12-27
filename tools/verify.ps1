param([string]$Compiler="$env:ProgramFiles\Windhawk\Compiler\bin\clang++.exe",[switch]$Long)
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
 $out=Join-Path (Get-Location) 'dist'
 [void](New-Item -ItemType Directory -Force -Path 'build')
 foreach ($test in @('performance','presents','launch','panel','cues','jobs','smoke','toast','controls','recovery','routes','export','studio','profiles','continuity')) {
  $exe=Join-Path $out "$test.exe"
  & $Compiler --target=x86_64-w64-mingw32 -std=c++20 -static -O1 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 "tests\$test.cpp" -o $exe -luser32 -lgdi32 -lgdiplus -ld2d1 -ldwrite -lwinmm -ladvapi32 -ldwmapi -lole32 -luuid -lshell32 -lpsapi -lshcore -lcomdlg32
  if ($LASTEXITCODE){throw "Build failed: $test"}
  if ($test -eq 'continuity'){
   & $exe rolling
   if($LASTEXITCODE){throw 'Rolling buffer failed'}
   if($Long){& $exe long}else{& $exe}
  }
  elseif ($test -ne 'smoke') { & $exe }
  else {
   foreach ($mode in @('dual','mix','system','mic')){
    & $exe 60 2 4 $mode
    if($LASTEXITCODE){throw "60 FPS failed ($mode)"}
   }
   & $exe 120 10 5 mix
   if($LASTEXITCODE){throw '120 FPS failed'}
   & $exe 120 4 5 mix interval noise
   if($LASTEXITCODE){throw '120 FPS interval failed'}
   & $exe 60 2 14 dual interval noise
   if($LASTEXITCODE){throw '60 FPS stereo test failed'}
   if($Long){& $exe 60 2 120 dual}
  }
  if($LASTEXITCODE){throw "Test failed: $test"}
  Move-Item -LiteralPath $exe -Destination "build\$test.exe" -Force
 }
} finally {Pop-Location}
