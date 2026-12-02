param([Parameter(Mandatory)][ValidateSet('win64_mingw','win64_msvc2022_64')][string]$Arch)
$ErrorActionPreference = 'Stop'
$python = (Get-Command python.exe).Source
& $python -c "import sys; assert sys.version_info[:2] == (3,12), sys.version"
if ($LASTEXITCODE) { throw 'Python 3.12 required' }
& $python -m pip install 'aqtinstall==3.3.0'
if ($LASTEXITCODE) { throw 'aqt installation failed' }
$root = Join-Path $env:RUNNER_TEMP 'qfm-qt'
$qt = $null
# Optional trusted, preinstalled SDK on a self-hosted runner.
if ($env:QFM_PREINSTALLED_QT) {
 $candidate = Get-Item -LiteralPath $env:QFM_PREINSTALLED_QT
 $v = & (Join-Path $candidate.FullName "bin/qmake.exe") -query QT_VERSION
 if ($LASTEXITCODE -or $v -notmatch "^6\.11\.\d+$") { throw "Invalid preinstalled Qt SDK" }
 $spec = & (Join-Path $candidate.FullName "bin/qmake.exe") -query QMAKE_XSPEC
 if (($Arch -eq "win64_mingw" -and $spec -ne "win32-g++") -or ($Arch -ne "win64_mingw" -and $spec -notlike "win32-msvc*")) { throw "Wrong SDK compiler" }
 $qt = $candidate
}
& $python -m aqt version
& $python -m aqt list-qt windows desktop
foreach ($version in @('6.11.2','6.11.0')) {
 if ($qt) { break }
 foreach ($mirror in @('https://download.qt.io','https://mirrors.ocf.berkeley.edu/qt')) {
  Write-Host "Checking $mirror for Qt $version / $Arch"
  $digits = $version.Replace('.','')
  $url = "$mirror/online/qtsdkrepository/windows_x86/desktop/qt6_$digits/qt6_$digits/Updates.xml"
  foreach ($probe in @($url, "$url.sha1", "$mirror/online/qtsdkrepository/windows_x86/desktop/qt6_$digits/Updates.xml", "$mirror/online/qtsdkrepository/windows_x86/desktop/qt6_$digits/Updates.xml.sha1")) {
   try { $r = Invoke-WebRequest -Uri $probe -Method Head -TimeoutSec 30; Write-Host "$probe : $($r.StatusCode)" } catch { Write-Warning "${probe}: $_" }
  }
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
if (!$qt -and $env:QFM_SDK_URL -and $env:QFM_SDK_SHA256) {
 if ($env:QFM_SDK_URL -notmatch '^https://' -or $env:QFM_SDK_SHA256 -notmatch '^[a-fA-F0-9]{64}$') { throw 'Invalid SDK archive configuration' }
 $zip = Join-Path $env:RUNNER_TEMP 'qfm-sdk.zip'
 Invoke-WebRequest -Uri $env:QFM_SDK_URL -OutFile $zip
 if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $env:QFM_SDK_SHA256) { throw 'SDK archive checksum mismatch' }
 Expand-Archive -LiteralPath $zip -DestinationPath $root -Force
 $qmake = Get-ChildItem $root -Recurse -Filter qmake.exe | Select-Object -First 1
 if (!$qmake) { throw 'Missing qmake in SDK archive' }
 $qt = $qmake.Directory.Parent
 $v = & $qmake.FullName -query QT_VERSION
 $spec = & $qmake.FullName -query QMAKE_XSPEC
 if ($v -notmatch '^6\.11\.\d+$' -or ($Arch -eq 'win64_mingw' -and $spec -ne 'win32-g++') -or ($Arch -ne 'win64_mingw' -and $spec -notlike 'win32-msvc*')) { throw 'Wrong SDK archive version or compiler' }
 $archiveSdk = $true
}
if (!$qt) {
 $qt = & "$PSScriptRoot/build-qt-source.ps1" -Arch $Arch -Root $root
 $sourceSdk = $true
}
if ($Arch -eq 'win64_mingw' -and !$env:QFM_PREINSTALLED_QT) {
 if (!$archiveSdk -and !$sourceSdk) {
  & $python -m aqt install-tool windows desktop tools_mingw1310 --outputdir $root
  if ($LASTEXITCODE) { throw 'MinGW installation failed' }
 }
 if (!$sourceSdk) {
 $gcc = Get-ChildItem (Join-Path $root 'Tools') -Recurse -Filter g++.exe | Select-Object -First 1
 if (!$gcc) { throw 'MinGW compiler missing' }
 $gcc.Directory.FullName | Out-File $env:GITHUB_PATH -Append -Encoding utf8
 }
}
($qt.FullName + '/bin') | Out-File $env:GITHUB_PATH -Append -Encoding utf8
"CMAKE_PREFIX_PATH=$($qt.FullName)" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
"QT_ROOT_DIR=$($qt.FullName)" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
