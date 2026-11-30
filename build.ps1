# One-shot build: Qt 6.12 MinGW + Ninja (+ optional OpenCV).
# Usage:  .\build.ps1              build (links D:\libs\opencv-mingw)
#         .\build.ps1 -Test        build, then run ctest
#         .\build.ps1 -NoOpenCV    Qt decoding only, no OpenCV
#         .\build.ps1 -Clean       wipe the build directory first

param(
  [switch]$Test,
  [switch]$NoOpenCV,
  [switch]$Clean,
  [string]$OpenCVDir = 'D:\libs\opencv-mingw'
)

$ErrorActionPreference = 'Stop'
$QtRoot   = 'D:\Qt\6.12.0\mingw_64'
$MingwBin = 'D:\Qt\Tools\mingw1310_64\bin'
$env:PATH = "$QtRoot\bin;$MingwBin;D:\Qt\Tools\Ninja;D:\Qt\Tools\CMake_64\bin;$env:PATH"
$build = Join-Path $PSScriptRoot 'build'

if ($Clean -and (Test-Path $build)) {
  Remove-Item -Recurse -Force $build
}

$extra = @('-DHEMOVIEW_WITH_OPENCV=OFF')
if (-not $NoOpenCV) {
  # OpenCV layouts differ: <prefix>/OpenCVConfig.cmake, <prefix>/lib/cmake/opencv4,
  # and static packs often live one level deeper (x64/mingw/staticlib).
  $candidates = @(
    $OpenCVDir,
    (Join-Path $OpenCVDir 'lib\cmake\opencv4'),
    (Join-Path $OpenCVDir 'x64\mingw\staticlib')
  )
  $configDir = $candidates | Where-Object { Test-Path (Join-Path $_ 'OpenCVConfig.cmake') } | Select-Object -First 1
  if (-not $configDir) {
    throw "OpenCVConfig.cmake not found under $OpenCVDir; install OpenCV or use -NoOpenCV"
  }
  Write-Host "OpenCV config: $configDir"
  $extra = @('-DHEMOVIEW_WITH_OPENCV=ON', "-DOpenCV_DIR=$configDir")
  if (Test-Path (Join-Path $OpenCVDir 'x64\mingw\staticlib\OpenCVConfig.cmake')) {
    $extra += '-DOpenCV_STATIC=ON'
  }
}

cmake -S $PSScriptRoot -B $build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_CXX_COMPILER="$MingwBin\g++.exe" `
  -DCMAKE_PREFIX_PATH="$QtRoot" @extra
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

cmake --build $build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($Test) {
  ctest --test-dir $build --output-on-failure
  exit $LASTEXITCODE
}

Write-Host "Build OK: $build\hemoview.exe"
