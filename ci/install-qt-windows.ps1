param([Parameter(Mandatory)][ValidateSet('win64_mingw','win64_msvc2022_64')][string]$Arch)
$ErrorActionPreference = 'Stop'
$python = (Get-Command python.exe).Source
& $python -c "import sys; assert sys.version_info[:2] == (3,12), sys.version"
if ($LASTEXITCODE) { throw 'Python 3.12 required' }
& $python -m pip install 'aqtinstall==3.3.0'
if ($LASTEXITCODE) { throw 'aqt installation failed' }
$root = Join-Path $env:RUNNER_TEMP 'qfm-qt'
$qt = $null
foreach ($version in @('6.11.2','6.11.0')) {
 foreach ($mirror in @('https://download.qt.io','https://mirrors.ocf.berkeley.edu/qt')) {
  & $python -m aqt list-qt windows desktop --arch $version
  & $python -m aqt install-qt windows desktop $version $Arch --base $mirror --outputdir $root
  if ($LASTEXITCODE -eq 0) {
   $qt = Get-ChildItem (Join-Path $root $version) -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'bin/qmake.exe') } | Select-Object -First 1
   if ($qt) { break }
  }
  Remove-Item (Join-Path $root $version) -Recurse -Force -ErrorAction SilentlyContinue
 }
 if ($qt) { break }
}
if (!$qt) { throw 'Qt SDK unavailable' }
if ($Arch -eq 'win64_mingw') {
 & $python -m aqt install-tool windows desktop tools_mingw1310 --outputdir $root
 if ($LASTEXITCODE) { throw 'MinGW installation failed' }
 $gcc = Get-ChildItem (Join-Path $root 'Tools') -Recurse -Filter g++.exe | Select-Object -First 1
 if (!$gcc) { throw 'MinGW compiler missing' }
 $gcc.Directory.FullName | Out-File $env:GITHUB_PATH -Append -Encoding utf8
}
($qt.FullName + '/bin') | Out-File $env:GITHUB_PATH -Append -Encoding utf8
"CMAKE_PREFIX_PATH=$($qt.FullName)" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
"QT_ROOT_DIR=$($qt.FullName)" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
