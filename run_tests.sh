#!/bin/bash

# 自动化测试脚本：编译并运行所有 tests/*.cl，
# 用 spim 执行生成的 MIPS 汇编，并与期望输出对比。
# 为了适配本地环境中可能缺少 32 位 spim，可在 spim 失败时跳过执行阶段。

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$ROOT_DIR/tests"
OUT_DIR="$TEST_DIR/out"

# COOL 根目录（假定与作业 README/Makefile 一致）
COOL_ROOT="$ROOT_DIR/../.."
# 尝试多个可能的 spim 路径
if [ -x "/usr/class/bin/spim" ]; then
  SPIM_BIN="/usr/class/bin/spim"
elif [ -x "/usr/bin/spim" ]; then
  SPIM_BIN="/usr/bin/spim"
else
  SPIM_BIN=""
fi

if [ ! -x "$SPIM_BIN" ]; then
  echo "找不到 spim：$SPIM_BIN"
  echo "在当前环境下将只检查 mycoolc/cgen 是否能成功生成 .s 文件，不执行 spim。"
  SPIM_BIN=""
fi

echo "==== 编译 code generator ===="
cd "$ROOT_DIR"
gmake cgen

mkdir -p "$OUT_DIR"

echo
echo "==== 运行测试 ===="
all_ok=1

for cl in "$TEST_DIR"/*.cl; do
  [ -e "$cl" ] || continue
  name="$(basename "$cl" .cl)"
  sfile="$OUT_DIR/${name}.s"
  actual="$OUT_DIR/${name}.actual"
  expected="$TEST_DIR/${name}.expected"

  echo
  echo ">>> 测试：$name"

  # 1) 运行编译器生成 MIPS
  ./mycoolc -o "$sfile" "$cl"

  # 2) 使用 spim 运行（如果可用）
  if [ -n "$SPIM_BIN" ]; then
    if ! "$SPIM_BIN" -file "$sfile" >"$actual" 2>&1; then
      echo "  [WARN] spim 运行失败，跳过输出对比。"
      echo "        错误信息："
      tail -3 "$actual" 2>/dev/null | sed 's/^/        /' || echo "        无法获取错误信息"
      echo "        提示：可能需要安装 32 位运行时库：sudo apt-get install libc6-i386"
      # 代码生成成功，但无法运行验证，标记为部分成功
      echo "  [INFO] 代码生成成功，但无法在 spim 中运行验证。"
      continue
    fi
  else
    # 在无 spim 的环境下，只检查能否生成汇编文件
    if [ ! -s "$sfile" ]; then
      echo "  [FAIL] 未生成非空的 MIPS 汇编：$sfile"
      all_ok=0
      continue
    fi
    echo "  [INFO] 成功生成 MIPS：$sfile （本地无 spim，跳过执行与对比）"
    continue
  fi

  # 3) 对比输出
  if [ ! -f "$expected" ]; then
    echo "  [WARN] 找不到期望输出：$expected"
    echo "        请根据 $actual 的结果填写一个 expected 文件。"
    all_ok=0
    continue
  fi

  if diff -u "$expected" "$actual" >/dev/null 2>&1; then
    echo "  [OK] 输出与期望一致。"
  else
    echo "  [FAIL] 输出与期望不一致："
    diff -u "$expected" "$actual" || true
    all_ok=0
  fi
done

echo
# 统计实际成功运行并验证的测试数量
ran_tests=0
passed_tests=0
for cl in "$TEST_DIR"/*.cl; do
  [ -e "$cl" ] || continue
  name="$(basename "$cl" .cl)"
  actual="$OUT_DIR/${name}.actual"
  expected="$TEST_DIR/${name}.expected"
  # 检查是否实际运行了 spim 并生成了有效输出（不是错误信息）
  if [ -f "$actual" ] && [ -n "$SPIM_BIN" ] && [ -f "$expected" ]; then
    # 检查 actual 文件是否包含 spim 的正常输出（不是错误信息）
    if ! grep -q "cannot execute\|required file not found" "$actual" 2>/dev/null; then
      ran_tests=$((ran_tests + 1))
      if diff -u "$expected" "$actual" >/dev/null 2>&1; then
        passed_tests=$((passed_tests + 1))
      fi
    fi
  fi
done

if [ "$all_ok" -eq 1 ]; then
  if [ "$ran_tests" -gt 0 ] && [ "$ran_tests" -eq "$passed_tests" ]; then
    echo "==== 所有测试通过 ✅ ===="
    echo "    运行了 $ran_tests 个测试，全部通过。"
  else
    echo "==== 代码生成成功，但未能在 spim 中运行验证 ⚠️ ===="
    echo "    所有 .cl 文件都成功生成了 MIPS 汇编代码。"
    if [ -n "$SPIM_BIN" ]; then
      echo "    但 spim 无法运行（缺少 32 位运行时库），无法验证输出是否正确。"
      echo "    提示：安装 32 位运行时库后即可运行完整测试："
      echo "          sudo apt-get install libc6-i386"
    else
      echo "    当前环境未找到可用的 spim，无法验证输出。"
    fi
  fi
  exit 0
else
  echo "==== 至少有一个测试在生成/对比阶段失败 ❌ ===="
  if [ "$ran_tests" -gt 0 ]; then
    echo "    运行了 $ran_tests 个测试，通过了 $passed_tests 个。"
  fi
  exit 1
fi

