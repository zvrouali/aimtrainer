$root = $PSScriptRoot
$bin = Split-Path (Get-Command g++).Source
$pre = Split-Path $bin
g++ -std=c++17 -O2 "$root\src\main.cpp" -o "$root\aimtrainer.exe" "-I$pre\include" "-L$pre\lib" -lSDL3 -lopengl32 -lz -mwindows -static-libgcc "-static-libstdc++"
if ($LASTEXITCODE -ne 0) { exit 1 }
Copy-Item "$bin\SDL3.dll" $root -Force
if (Test-Path "$bin\zlib1.dll") { Copy-Item "$bin\zlib1.dll" $root -Force }
Start-Process "$root\aimtrainer.exe" -WorkingDirectory $root
