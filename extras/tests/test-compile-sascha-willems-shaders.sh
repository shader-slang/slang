#!/usr/bin/env bash

# Exercise classification and per-sample flags without building the compiler.
set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
repo="$work/corpus with spaces"
mkdir -p "$repo/shaders/slang/descriptorheapuntyped" "$repo/shaders/slang/triangle"
export MOCK_LOG="$work/arguments"
export MOCK_FAILURE=""
cat >"$work/slangc" <<'EOF'
#!/usr/bin/env bash
if [ "$1" = -version ]; then exit 0; fi
case "$1" in
*/preflight.slang)
  [ "${SLANG_RUN_SPIRV_VALIDATION:-}" = 1 ] || exit 99
  [ "$MOCK_FAILURE" != preflight ]
  exit $?
  ;;
esac
printf '%s\n' "$*" >> "$MOCK_LOG"
case "$1" in
  */descriptorheapuntyped/*) [[ "$*" = *'-capability spvDescriptorHeapEXT'* ]] || exit 98 ;;
  *) [[ "$*" != *'-capability spvDescriptorHeapEXT'* ]] || exit 97 ;;
esac
if [ "$MOCK_FAILURE" = corpus ]; then
  echo 'mock shader error' >&2
  exit 1
fi
exit 0
EOF
chmod +x "$work/slangc"

# Check exit status as well as messages: even a corpus where every shader fails
# must be classified as a shader failure rather than an empty/setup failure.
check_result() {
  expected=$1
  message=$2
  shift 2
  actual=0
  bash "$root/extras/compile-sascha-willems-shaders.sh" \
    --slangc "$work/slangc" --repo "$repo" --spirv-val "$@" >"$work/output" 2>&1 || actual=$?
  if [ "$actual" != "$expected" ] || ! grep -q "$message" "$work/output"; then
    cat "$work/output"
    echo "Expected exit $expected and '$message', got exit $actual" >&2
    exit 1
  fi
}

check_result 2 'No .slang files found'
for sample in descriptorheapuntyped triangle; do
  printf '[shader("vertex")]\nvoid vertexMain() {}\n' >"$repo/shaders/slang/$sample/test.slang"
done
check_result 0 'All 2 shaders compiled successfully'
[ "$(wc -l <"$MOCK_LOG" | tr -d ' ')" = 2 ]
MOCK_FAILURE=preflight
check_result 2 'preflight failed'
MOCK_FAILURE=corpus
check_result 1 '2 shader(s) failed unexpectedly'
MOCK_FAILURE=""
check_result 2 'slangc not found' --slangc "$work/missing"
printf 'triangle/test.slang\n' >"$work/skiplist"
check_result 0 'All 1 shaders compiled successfully' --skiplist "$work/skiplist"
echo 'Sascha Willems harness tests passed'
