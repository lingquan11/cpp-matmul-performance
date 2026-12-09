@echo off
rem [ai] 规模扫描 / SIMD 测量的运行脚本。kernel 来自零醛写的 results\src\large-matrix.hpp。
rem 用法（x64 Native Tools Command Prompt，仓库根目录）：
rem   results\scripts\run-scale-sweep.bat 输出CSV P核掩码 [dry-run]
rem   P核掩码：十六进制、不带 0x，用 Coreinfo 查一个 P 核。例如 1 表示逻辑处理器 0。
rem 可用环境变量覆盖默认值（先 set 再运行）：
rem   N_LIST=512 1024 2048   ALGOS=ikj blocked   BLOCK=64   BUILDS=default avx2   RUNS=5
rem   build：default = /O2；avx2 = /O2 /arch:AVX2。两个 exe 编到 build\ 下（已被 .gitignore 忽略）。
rem   C0-H04 的 SIMD 对照：set ALGOS=ikj ikj_avx2（ikj_avx2 是手写 intrinsic，两个 build 里跑的是同一段 256 位代码）。
rem 计时规则（campaign.md）：只在零醛说"开始测量"后运行；接电源、Windows 电源模式"最佳性能"、关掉其他程序。
rem 每个配置单独一个进程：start /b /wait /high /affinity 掩码。预热 1 次 + 正式 RUNS 次在 scale-sweep.exe 里完成。
rem dry-run：只打印要跑的命令，不编译、不计时。
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul 2>&1

if "%~2"=="" goto :usage
set "OUT=%~f1"
set "MASK=%~2"
set "MODE=%~3"
if not "%MODE%"=="" if /I not "%MODE%"=="dry-run" goto :usage
echo %MASK%| findstr /r /i "^[0-9a-f][0-9a-f]*$" >nul || (echo 掩码必须是十六进制、不带 0x：%MASK% & exit /b 2)

if not defined N_LIST set "N_LIST=512 1024 2048"
if not defined ALGOS set "ALGOS=ikj blocked"
if not defined BLOCK set "BLOCK=64"
if not defined BUILDS set "BUILDS=default avx2"
if not defined RUNS set "RUNS=5"

set "ROOT=%~dp0..\.."
pushd "%ROOT%" || exit /b 1
set "ROOT=%CD%"
popd

for %%B in (%BUILDS%) do (
  if /I not "%%B"=="default" if /I not "%%B"=="avx2" (echo 未知 build：%%B，只能是 default 或 avx2 & exit /b 2)
)

echo 输出：%OUT%
echo 掩码：%MASK%  n：%N_LIST%  algo：%ALGOS%  block：%BLOCK%  build：%BUILDS%  runs：%RUNS%

if /I "%MODE%"=="dry-run" goto :run
where cl >nul 2>&1 || (echo 找不到 cl：请在 x64 Native Tools Command Prompt 里运行 & exit /b 1)
if not exist "%ROOT%\build" mkdir "%ROOT%\build"
for %%F in ("%OUT%") do if not exist "%%~dpF" mkdir "%%~dpF"
for %%B in (%BUILDS%) do (
  set "FLAGS="
  if /I "%%B"=="avx2" set "FLAGS=/arch:AVX2"
  cl /nologo /std:c++17 /O2 /EHsc /utf-8 !FLAGS! "%ROOT%\results\harness\scale-sweep.cpp" /Fe:"%ROOT%\build\scale-sweep-%%B.exe" /Fo:"%ROOT%\build\scale-sweep-%%B.obj" > "%ROOT%\build\scale-sweep-%%B.log" 2>&1
  if errorlevel 1 (echo 编译失败，见 build\scale-sweep-%%B.log & exit /b 1)
  echo 已编译：build\scale-sweep-%%B.exe（/O2 !FLAGS!）
)

:run
for %%N in (%N_LIST%) do (
  for %%A in (%ALGOS%) do (
    for %%B in (%BUILDS%) do (
      set "ARGS=--n %%N --algo %%A --runs %RUNS% --out "%OUT%""
      if /I "%%A"=="blocked" set "ARGS=!ARGS! --block %BLOCK%"
      echo [%%B] scale-sweep !ARGS!
      if /I not "%MODE%"=="dry-run" (
        start "" /b /wait /high /affinity %MASK% "%ROOT%\build\scale-sweep-%%B.exe" !ARGS!
        if errorlevel 1 (echo 失败：[%%B] !ARGS!，退出码 !errorlevel! & exit /b 1)
      )
    )
  )
)
echo 完成。作图：python results\scripts\plot-scale-sweep.py "%OUT%"
exit /b 0

:usage
echo 用法：results\scripts\run-scale-sweep.bat 输出CSV P核掩码 [dry-run]
exit /b 2
