$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
$opts = @("-S", ".", "-B", "build", "-DCMAKE_BUILD_TYPE=Release")
if ($env:VCPKG_ROOT) { $opts += "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" }
& cmake @opts
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& ctest --test-dir build -C Release --output-on-failure
exit $LASTEXITCODE
