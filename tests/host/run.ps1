$ErrorActionPreference = "Stop"
$buildDir = Join-Path (Resolve-Path (Join-Path $PSScriptRoot "..\..")) "build-host"
cmake -S $PSScriptRoot -B $buildDir -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build $buildDir
ctest --test-dir $buildDir --output-on-failure
node --test (Join-Path (Join-Path $PSScriptRoot "..") "web\core.test.mjs")
