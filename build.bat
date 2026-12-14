@echo off
REM Standalone Release build for MaxSuPowerAttackControl (CommonLibSSE-NG, Skyrim SE 1.6.1170).
setlocal
set "VC=C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207"
set "SDK=C:/Program Files (x86)/Windows Kits/10"
set "SDKV=10.0.26100.0"
set "VPI=C:/dev/vcpkg/installed/x64-windows-static"
set "NINJA=C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe"
set "CMAKE=C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
set "NG=C:/ftlib/CommonLibSSE-NG"
set "HDE64=D:/git/LegSeatFix/build/_deps/hde64-src"
set "PATH=%VC%\bin\Hostx64\x64;%PATH%"
set "INCLUDE=%VC%\include;%SDK%\Include\%SDKV%\ucrt;%SDK%\Include\%SDKV%\shared;%SDK%\Include\%SDKV%\um;%SDK%\Include\%SDKV%\winrt;%SDK%\Include\%SDKV%\cppwinrt;%VPI%\include;%VPI%\include\directxtk"
set "LIB=%VC%\lib\x64;%SDK%\Lib\%SDKV%\ucrt\x64;%SDK%\Lib\%SDKV%\um\x64"
if not exist build\build.ninja (
  "%CMAKE%" -B build -S . -G Ninja -DCMAKE_MAKE_PROGRAM="%NINJA%" -DCMAKE_C_COMPILER="%VC%\bin\Hostx64\x64\cl.exe" -DCMAKE_CXX_COMPILER="%VC%\bin\Hostx64\x64\cl.exe" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_MANIFEST_MODE=OFF -DVCPKG_TARGET_TRIPLET=x64-windows-static -DENABLE_SKYRIM_VR=OFF -DBUILD_TESTS=OFF -DCOMMONLIBSSE_NG_DIR="%NG%" -DFETCHCONTENT_SOURCE_DIR_HDE64="%HDE64%" || exit /b 1
)
"%CMAKE%" --build build || exit /b 1
echo.
echo Output: build\MaxsuPowerAttackControl.dll
