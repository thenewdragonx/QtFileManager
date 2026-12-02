param([string]$Exe, [switch]$CFG)
$ErrorActionPreference = 'Stop'
$b = [IO.File]::ReadAllBytes((Resolve-Path $Exe))
$p = [BitConverter]::ToInt32($b,60)
if ([BitConverter]::ToUInt32($b,$p) -ne 0x4550 -or [BitConverter]::ToUInt16($b,$p+4) -ne 0x8664) { throw 'Invalid x64 PE' }
$o=$p+24
if ([BitConverter]::ToUInt16($b,$o) -ne 0x20b) { throw 'Not PE32+' }
$f=[BitConverter]::ToUInt16($b,$o+70)
if (($f -band 0x160) -ne 0x160) { throw 'ASLR/DEP missing' }
if ($CFG -and (($f -band 0x4000) -eq 0)) { throw 'CFG missing' }
if ([BitConverter]::ToUInt32($b,$o+128) -eq 0) { throw 'Resources missing' }
$v=(Get-Item $Exe).VersionInfo.ProductVersion
if ($v -ne (Get-Content QFM_VERSION.txt -Raw).Trim()) { throw "Version mismatch: $v" }
Write-Host "PE checks passed: $v"
if ([BitConverter]::ToUInt16($b,$o+68) -ne 2) { throw 'Not GUI subsystem' }
if ([BitConverter]::ToUInt32($b,$o+152) -eq 0) { throw 'Relocations missing' }
$n=[BitConverter]::ToUInt16($b,$p+6)
$section=$o+[BitConverter]::ToUInt16($b,$p+20)
for ($i=0;$i -lt $n;$i++) {
 $offset=$section+40*$i
 $flags=[BitConverter]::ToUInt32($b,$offset+36)
 if (($flags -band 0xA0000000L) -eq 0xA0000000L) { throw 'Writable executable section' }
}
