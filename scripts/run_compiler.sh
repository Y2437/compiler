#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
SRC_DIR="$SCRIPT_DIR/sysy_test/src"
OUT_DIR="$SCRIPT_DIR/output"
EXE="$BUILD_DIR/Compiler"
MARS_JAR="$SCRIPT_DIR/mars/mars-2026-BUAA.jar"
INPUT_DIR="$SCRIPT_DIR/sysy_test/input"
EXPECT_DIR="$SCRIPT_DIR/sysy_test/output"

if ! command -v java >/dev/null 2>&1; then
    echo "未找到 java, MARS 需要 Java 17 或更高版本"
    exit 1
fi
if [ ! -f "$MARS_JAR" ]; then
    echo "未找到 MARS: $MARS_JAR"
    exit 1
fi

echo "===== 开始构建 Compiler ====="
cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DONLINE_JUDGE=OFF
cmake --build "$BUILD_DIR"
echo "===== 构建完成 ====="

if [ -f "$EXE.exe" ]; then
    EXE="$EXE.exe"
fi

mkdir -p "$OUT_DIR"
pass=0
fail=0
skip=0

shopt -s nullglob
for src in "$SRC_DIR"/testfile*.c; do
    name="$(basename "$src" .c)"
    id="${name#testfile}"
    prefix="$OUT_DIR/${name}_"
    input="$INPUT_DIR/input$id.txt"
    expect="$EXPECT_DIR/output$id.txt"
    mips="${prefix}mips.txt"
    actual="${prefix}actual.txt"
    mars_err="${prefix}mars_error.txt"
    error_out="${prefix}error.txt"

    echo "===== 测试 $name ====="
    if (cd "$SCRIPT_DIR" && "$EXE" "$prefix" < "$src" > /dev/null 2> /dev/null); then
        compile_exit=0
    else
        compile_exit=$?
    fi

    if [ "$compile_exit" -ne 0 ] || [ ! -f "$mips" ]; then
        echo "[失败] $name: 编译器退出码为 $compile_exit"
        fail=$((fail+1))
        continue
    fi
    if [ -s "$error_out" ]; then
        echo "[失败] $name: 编译器报告了错误"
        fail=$((fail+1))
        continue
    fi
    if [ ! -f "$input" ] || [ ! -f "$expect" ]; then
        echo "[跳过] $name: 缺少输入文件或期望输出"
        skip=$((skip+1))
        continue
    fi

    if (cd "$OUT_DIR" && java -jar "$MARS_JAR" --no-copyright --max-steps 10000000 "$mips" < "$input" > "$actual" 2> "$mars_err"); then
        mars_exit=0
    else
        mars_exit=$?
    fi
    if [ "$mars_exit" -ne 0 ]; then
        echo "[失败] $name: MARS 退出码为 $mars_exit"
        fail=$((fail+1))
        continue
    fi

    actual_text="$(tr -d '\r' < "$actual")"
    expected_text="$(tr -d '\r' < "$expect")"
    if [ "$actual_text" = "$expected_text" ]; then
        echo "[通过] $name"
        pass=$((pass+1))
    else
        echo "[失败] $name: 输出不一致"
        echo "期望输出: $expect"
        echo "实际输出: $actual"
        fail=$((fail+1))
    fi
done

echo "=============================="
echo "通过 $pass 个, 失败 $fail 个, 跳过 $skip 个"
echo "结果保存在 $OUT_DIR"
[ "$fail" -eq 0 ]
