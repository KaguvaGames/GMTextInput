# Tries Windows' own input methods with the extension's code. Run it in the desktop session; -Task does that from SSH.
# The input methods join this user's list for the minute that it takes and are removed again; the script compares the settings.
param([string]$Work = 'C:\gmx\gmtextinput\ime', [switch]$Task)
$ErrorActionPreference = 'Continue'
New-Item -ItemType Directory -Force $Work | Out-Null
if ($Task) {
    Remove-Item "$Work\done", "$Work\log.txt" -ErrorAction SilentlyContinue
    Set-Content "$Work\task.cmd" -Encoding ascii "@echo off`r`npowershell -NoProfile -WindowStyle Minimized -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Work `"$Work`""
    schtasks /Create /TN gmx_gmtextinput_ime /TR "`"$Work\task.cmd`"" /SC ONCE /ST 00:00 /RU $env:USERNAME /IT /F | Out-Null
    schtasks /Run /TN gmx_gmtextinput_ime | Out-Null
    $t = Get-Date; while (-not (Test-Path "$Work\done") -and ((Get-Date) - $t).TotalSeconds -lt 480) { Start-Sleep 1 }
    schtasks /Delete /TN gmx_gmtextinput_ime /F | Out-Null
    [Console]::OutputEncoding = [Text.Encoding]::UTF8
    Get-Content "$Work\log.txt" -Encoding utf8
    exit
}
function Read-Settings {
    $out = @((Get-WinUserLanguageList | ForEach-Object { "$($_.LanguageTag) $($_.InputMethodTips -join ' ')" }))
    foreach ($k in 'HKCU\Keyboard Layout', 'HKCU\Software\Microsoft\CTF\SortOrder', 'HKCU\Software\Microsoft\CTF\TIP', 'HKCU\Control Panel\International\User Profile') { $out += (reg query $k /s 2>$null) }
    $out -join "`n"
}
$before = Read-Settings
$S = Resolve-Path "$PSScriptRoot\..\source\GMTextInput_gml\extensions\GMTextInput\source"
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
Set-Location $Work; Remove-Item *.bmp, *.obj, *.exe, added.txt -ErrorAction SilentlyContinue
$i = "/I`"$S\third_party`" /I`"$S\third_party\sheenbidi\Headers`" /I`"$S\src\core`" /I`"$S\src\platform`" /I`"$S\src`""
Set-Content build.cmd -Encoding ascii "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul`r`ncl /nologo /O1 /c $i `"$S\third_party\gmtextinput_sheenbidi.c`"`r`ncl /nologo /O1 /EHsc /std:c++17 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX $i `"$S\src\core\*.cpp`" `"$S\src\platform\ti_platform_win.cpp`" `"$PSScriptRoot\ime_win.cpp`" gmtextinput_sheenbidi.obj /Fe:ime_win.exe"
cmd /c build.cmd *> build.log
# The three input methods that Windows has on its disk. They join the user's list while the program runs and leave it in the finally
$tips = '0412:{A028AE76-01B1-46C2-99C4-ACD9858AE02F}{B5FE1F02-D5F2-4445-9C03-C568F23C99A1}', '0411:{03B5835F-F03C-411B-9CE2-AA23E1171E36}{A76C93D9-5523-4E90-AAFA-4DB112F9AC76}', '0804:{81D4E9C9-1D3B-41BC-9E6C-4B40BF79E35E}{FA550B04-5AD7-411F-A5AC-CA038EC515D7}'
$input_dll = Add-Type -PassThru -Namespace GMTI -Name Input -MemberDefinition '[DllImport("input.dll", CharSet = CharSet.Unicode)] public static extern bool InstallLayoutOrTip(string tip, uint flags);'
$list = Get-WinUserLanguageList
$had = @($list | ForEach-Object { $_.InputMethodTips })
foreach ($k in 'HKCU\Keyboard Layout', 'HKCU\Software\Microsoft\CTF', 'HKCU\Control Panel\International\User Profile') { reg export $k "$Work\before_$($k -replace '\W', '_').reg" /y | Out-Null }
$mine = @($tips | Where-Object { $had -notcontains $_ })
try {
foreach ($t in $mine) { "added: $($input_dll::InstallLayoutOrTip($t, 0))" | Add-Content added.txt }
Start-Sleep 2
if (Test-Path ime_win.exe) { $p = Start-Process .\ime_win.exe -WorkingDirectory $Work -RedirectStandardOutput out.txt -NoNewWindow -PassThru; if (-not $p.WaitForExit(150000)) { $p.Kill(); 'TIMED OUT' | Add-Content out.txt }; $log = Get-Content out.txt -Encoding utf8 }
else { $log = @('BUILD FAILED') + (Select-String build.log -Pattern 'error' | ForEach-Object { $_.Line }) }
}
finally {
    foreach ($t in $mine) { $input_dll::InstallLayoutOrTip($t, 1) | Out-Null }
    Start-Sleep 2
    # Windows leaves entries of its own for them: what is new under CTF goes, what went comes back
    $file = "$Work\before_HKCU_Software_Microsoft_CTF.reg"
    $keys = @(Get-Content $file | Where-Object { $_ -match '^\[(.+)\]$' } | ForEach-Object { $_.Trim('[', ']') })
    foreach ($k in @(Get-ChildItem 'HKCU:\Software\Microsoft\CTF' -Recurse | ForEach-Object Name | Where-Object { $keys -notcontains $_ } | Sort-Object Length)) {
        if (Test-Path -LiteralPath "Registry::$k") { Remove-Item -LiteralPath "Registry::$k" -Recurse -Confirm:$false }
    }
    Start-Sleep 5
    reg import $file 2>&1 | Out-Null
    if ((Get-WinUserLanguageList | ForEach-Object { "$($_.LanguageTag) $($_.InputMethodTips -join ' ')" }) -join '|' -ne (($list | ForEach-Object { "$($_.LanguageTag) $($_.InputMethodTips -join ' ')" }) -join '|')) { Set-WinUserLanguageList $list -Force -WarningAction SilentlyContinue }
}
$log = @(Get-Content added.txt) + $log
$after = Read-Settings
$log += if ($after -eq $before) { 'input settings: as before' } else { @('INPUT SETTINGS CHANGED'); Compare-Object ($before -split "`n") ($after -split "`n") | Out-String }
[IO.File]::WriteAllLines("$Work\log.txt", $log, (New-Object Text.UTF8Encoding $false))
Set-Content "$Work\done" done
