@call "..\edksetup.bat"
Build -t VS2013 -a X64 -p OkrPkg\OkrPkg.dsc -m OkrPkg\okr.inf -b RELEASE

rem pause
