#!/usr/bin/env bash
# 编译 results/src/ 下全部程序，运行分块与大矩阵的正确性测试，检查计时框架的参数校验。不运行任何计时程序。
# 用法（仓库根目录）：bash results/tests/smoke.sh
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# large-matrix.hpp 含 AVX2 intrinsic（C0-P02），g++ 必须加 -mavx2 才能编译。CI 只验正确性，不计时。
avx2=(-mavx2)

shopt -s nullglob
files=("$root"/src/*.cpp)
if ((${#files[@]} == 0)); then
  echo "results/src/ has no .cpp files" >&2
  exit 1
fi
for src in "${files[@]}"; do
  g++ -std=c++17 -O2 "${avx2[@]}" -o "$tmp/$(basename "$src" .cpp)" "$src"
done

g++ -std=c++17 -O2 -Wall -Wextra -pedantic -o "$tmp/blocking-correctness" "$root/tests/blocking-correctness.cpp"
"$tmp/blocking-correctness"

# 非法参数必须在访问固定容量数组之前被拒绝（退出码 2）。
for args in "0 32" "257 32" "70 0" "70 -1" "70 258" "70 1x" "1" "1 2 3"; do
  read -r -a values <<< "$args"
  set +e
  "$tmp/blocking-correctness" "${values[@]}" >/dev/null 2>&1
  status=$?
  set -e
  if ((status != 2)); then
    echo "Expected usage exit 2, got $status: $args" >&2
    exit 1
  fi
done

# C0-P01：大矩阵版 ikj 与分块的正确性测试（测试本体由零醛写，这里只编译运行）。
g++ -std=c++17 -O2 -Wall -Wextra -pedantic "${avx2[@]}" -o "$tmp/large-matrix-correctness" "$root/tests/large-matrix-correctness.cpp"
"$tmp/large-matrix-correctness" | tail -n 1

# 计时框架只编译、只检查参数校验，不计时：非法参数必须以退出码 2 拒绝，并且不写 CSV。
g++ -std=c++17 -O2 -Wall -Wextra -pedantic "${avx2[@]}" -o "$tmp/scale-sweep" "$root/harness/scale-sweep.cpp"
for args in "--n 0 --algo ikj" "--n 2049 --algo ikj" "--n 64x --algo ikj" "--n 64 --algo nope" "--n 64 --algo blocked" "--n 64 --algo ikj --block 8" "--n 64 --algo ikj --runs 0" "--n 64 --algo ikj --runs 101"; do
  read -r -a values <<< "$args"
  set +e
  "$tmp/scale-sweep" "${values[@]}" --out "$tmp/should-not-exist.csv" >/dev/null 2>&1
  status=$?
  set -e
  if ((status != 2)) || [[ -e "$tmp/should-not-exist.csv" ]]; then
    echo "scale-sweep: expected usage exit 2 without writing CSV, got $status: $args" >&2
    exit 1
  fi
done

echo "smoke ok: compiled ${#files[@]} programs; blocking and large-matrix correctness passed; scale-sweep args checked (timing not run)"
