@echo OFF

setlocal ENABLEEXTENSIONS

set KEY_NAME=HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\DevDiv\VC\Servicing\14.0\RuntimeMinimum
set VALUE_NAME=Version
FOR /F "usebackq tokens=1-3" %%A IN (`REG QUERY %KEY_NAME% /reg:64 /v %VALUE_NAME% 2^>nul`) DO (
    set ValueName=%%A
    set ValueType=%%B
    set ValueValue=%%C
)

if defined ValueName (
    if /i "%ValueValue:~0,2%" NEQ "14" (
		"%~dp0VC_redist.x64.exe"
    )
) else (
	"%~dp0VC_redist.x64.exe"
)
