@echo off
chcp 65001 >nul
rem Сборка. Нужен gcc (MSYS2, пакет mingw-w64-ucrt-x86_64-gcc)
cd /d "%~dp0"
if not exist bin mkdir bin

set CFLAGS=-O2 -std=gnu11 -I . -I gost
set GOST=gost\stribog.c gost\hmac.c gost\kdf.c gost\random.c
set LIBS=-lbcrypt

gcc %CFLAGS% -o bin\kdf_bench.exe kdf_bench\main.c %GOST% %LIBS% -lpsapi || exit /b 1
gcc %CFLAGS% -o bin\bbs_gen.exe bbs\main.c bbs\bbs.c gost\random.c %LIBS% || exit /b 1
gcc %CFLAGS% -o bin\test_gost.exe tests\test_gost.c bbs\bbs.c %GOST% %LIBS% || exit /b 1
echo Готово. Программы собраны в bin\
