#!/bin/sh
# 实验三 构建脚本：qmake -> 修正 Makefile 中的 Windows 反斜杠路径 -> mingw32-make
set -e

QT_ROOT=/e/Qt/Qt5.12.11
export PATH="$QT_ROOT/Tools/mingw730_64/bin:$QT_ROOT/5.12.11/mingw73_64/bin:$PATH"
export MSYS_NO_PATHCONV=1

SRC_DIR=/e/ClinicSystem
BUILD_DIR=/e/ClinicSystem/build

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

"$QT_ROOT/5.12.11/mingw73_64/bin/qmake.exe" -o Makefile ../ClinicSystem.pro -spec win32-g++ "CONFIG+=release"

python - "E:/ClinicSystem/build/Makefile" <<'PYEOF'
import sys
p = sys.argv[1]
s = open(p, 'r', encoding='utf-8', errors='replace').read()
s = s.replace('E:\\Qt\\Qt5.12.11', 'E:/Qt/Qt5.12.11')
s = s.replace('\\bin\\', '/bin/')
s = s.replace('\\include\\', '/include/')
s = s.replace('\\mkspecs\\', '/mkspecs/')
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('[build.sh] Makefile paths normalized')
PYEOF

mingw32-make -j4 "$@"
