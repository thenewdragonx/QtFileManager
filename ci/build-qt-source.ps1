param([string]$Arch,[string]$Root)
$ErrorActionPreference='Stop'
# Сборка qtbase: Widgets, Concurrent, Test, qmake, windeployqt.
$v='6.11.0'
$base="https://download.qt.io/official_releases/qt/6.11/$v/submodules"
$name="qtbase-everywhere-src-$v.zip"
$zip=Join-Path $env:RUNNER_TEMP $name
$hash=$env:QFM_QT_SOURCE_SHA256
if (!$hash) {
 $response=Invoke-WebRequest -Uri "$base/$name.sha256"
 $hash=($response.Content -split '\s+')[0]
}
if ($hash -notmatch '^[0-9a-fA-F]{64}$') { throw 'Invalid source SHA256' }
Invoke-WebRequest -Uri "$base/$name" -OutFile $zip
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $hash) { throw 'Qt source checksum mismatch' }
Expand-Archive -LiteralPath $zip -DestinationPath $Root -Force
$src=Join-Path $Root "qtbase-everywhere-src-$v"
$build=Join-Path $Root 'source-build'
$prefix=Join-Path $Root 'source-sdk'
if ($Arch -eq 'win64_mingw') {
 $gcc=Get-Command g++.exe -ErrorAction SilentlyContinue
 if (!$gcc) { throw 'Source fallback requires a preinstalled MinGW compiler' }
 $argsCompiler=@('-DCMAKE_C_COMPILER=gcc','-DCMAKE_CXX_COMPILER=g++')
 $gcc.Source | Split-Path | Out-File $env:GITHUB_PATH -Append -Encoding utf8
} else { $argsCompiler=@() }
& cmake -S $src -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$prefix" -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DQT_FEATURE_openssl=OFF @argsCompiler | Out-Host
if ($LASTEXITCODE) { throw 'Qt configure failed' }
& cmake --build $build --parallel 2 | Out-Host
if ($LASTEXITCODE) { throw 'Qt build failed' }
& cmake --install $build | Out-Host
if ($LASTEXITCODE) { throw 'Qt install failed' }
if (!(Test-Path "$prefix/bin/qmake.exe")) { throw 'Missing qmake' }
Get-Item $prefix
