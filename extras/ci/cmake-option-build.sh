#!/usr/bin/env bash
#
# Configures, builds and checks Slang once, in one configuration, with one CMake
# option set to its non-default value. This is the body of the weekly CMake
# options build (see .github/workflows/weekly-cmake-options-build.yml).
#
# We keep the steps in a script, and not in workflow steps, because two kinds of
# job run them: the jobs that use the composite action
# .github/actions/cmake-option-build, and the jobs that build inside an old
# glibc container with `docker run`, where no workflow action can run.
#
# Run it from the root of the repository. The environment configures it:
#
#   WEEKLY_CONFIG             debug or release.
#   WEEKLY_OS                 linux, macos or windows.
#   WEEKLY_BUILDTOOL          Optional. A CMake -G value, such as
#                             "Visual Studio 17 2022". When it is empty, the
#                             script uses `cmake --preset default`.
#   WEEKLY_OPTION             The CMake option to set, such as SLANG_ENABLE_TESTS.
#   WEEKLY_VALUE              Optional. The value to set it to. When it is empty,
#                             the script sets the opposite of the CMake default.
#   WEEKLY_VALUE_DEBUG        Optional. Used when the value is empty and the
#                             configuration is debug.
#   WEEKLY_VALUE_RELEASE      Optional. Used when the value is empty and the
#                             configuration is not debug.
#   WEEKLY_EXTRA_CMAKE_FLAGS  Optional. More CMake arguments, separated by spaces.
#   WEEKLY_INSTALL_TEST       Optional. When it is "true", the script also installs
#                             Slang and checks that find_package(slang) works.
#   WEEKLY_CPACK              Optional. When it is "true", the script also runs CPack.
#                             The default is "false".
#
# The names have the prefix WEEKLY_ because Windows environment variables are
# not case-sensitive. A name such as CONFIG is lost on Windows when an earlier
# step has set `config` (common-setup does), and OS is set by Windows itself.
# The script also keeps its own copies in lowercase variables, so that it never
# changes an exported variable that CMake can read.
set -euo pipefail

build_config="${WEEKLY_CONFIG:?WEEKLY_CONFIG is not set}"
target_os="${WEEKLY_OS:?WEEKLY_OS is not set}"
option_name="${WEEKLY_OPTION:?WEEKLY_OPTION is not set}"
buildtool="${WEEKLY_BUILDTOOL:-}"
value_arg="${WEEKLY_VALUE:-}"
value_debug="${WEEKLY_VALUE_DEBUG:-}"
value_release="${WEEKLY_VALUE_RELEASE:-}"
extra_cmake_flags="${WEEKLY_EXTRA_CMAKE_FLAGS:-}"
install_test="${WEEKLY_INSTALL_TEST:-}"
run_cpack="${WEEKLY_CPACK:-false}"

case "$build_config" in
debug) cmake_config=Debug ;;
release) cmake_config=Release ;;
*)
  echo "ERROR: unknown configuration '$build_config'"
  exit 1
  ;;
esac
bin_dir="$PWD/build/$cmake_config/bin"
lib_dir="$PWD/build/$cmake_config/lib"
tmp_dir="${RUNNER_TEMP:-${TMPDIR:-/tmp}}"

# Keep macOS option sweeps from building DXC from source. The
# SLANG_DXC_BUILD_FROM_SOURCE matrix entry still tests OFF.
dxc_flag=""
if [[ "$target_os" == "macos" ]]; then
  dxc_flag="-DSLANG_DXC_BUILD_FROM_SOURCE=OFF"
fi

echo "::group::Configure CMake ($build_config, $option_name)"
value="$value_arg"

# Options whose preset default varies by config use value_debug /
# value_release instead of a single value field.
if [[ -z "$value" && "$build_config" == "debug" && -n "$value_debug" ]]; then
  value="$value_debug"
elif [[ -z "$value" && "$build_config" != "debug" && -n "$value_release" ]]; then
  value="$value_release"
fi

# For options with no explicit value in the matrix, query the current
# cmake default and test the opposite so the matrix stays in sync
# automatically when defaults change.
# Handles both BOOL (ON/OFF) and STRING (TRUE/FALSE) cache types,
# the latter being used by auto_option (SLANG_ENABLE_CUDA etc.).
if [[ -z "$value" ]]; then
  defaultVal=$(
    cmake --preset default --fresh \
      -DSLANG_SLANG_LLVM_FLAVOR=DISABLE \
      -DSLANG_USE_SCCACHE=OFF \
      $dxc_flag \
      -LA |
      sed -n -E "s/^${option_name}:(BOOL|STRING)=//p" |
      tr '[:upper:]' '[:lower:]'
  )
  case "$defaultVal" in
  on | true) value=OFF ;;
  off | false) value=ON ;;
  *)
    echo "ERROR: could not detect default for ${option_name} (got '${defaultVal}')"
    exit 1
    ;;
  esac
  echo "Detected default=${defaultVal}, testing ${option_name}=${value}"
  rm -fr build
fi

# SLANG_USE_SCCACHE=OFF prevents the env-var auto-activation path in
# CMakeLists.txt from silently enabling sccache and polluting the
# shared cache with objects built under non-default CMake options.
if [[ -n "$buildtool" ]]; then
  cmake --fresh \
    -G "$buildtool" \
    -B build \
    -DSLANG_SLANG_LLVM_FLAVOR=DISABLE \
    -DSLANG_USE_SCCACHE=OFF \
    -DCMAKE_COMPILE_WARNING_AS_ERROR=ON \
    $dxc_flag \
    "-D${option_name}=${value}" \
    $extra_cmake_flags
else
  cmake --preset default --fresh \
    -DSLANG_SLANG_LLVM_FLAVOR=DISABLE \
    -DSLANG_USE_SCCACHE=OFF \
    -DCMAKE_COMPILE_WARNING_AS_ERROR=ON \
    $dxc_flag \
    "-D${option_name}=${value}" \
    $extra_cmake_flags
fi
echo "::endgroup::"

echo "::group::Build Slang ($build_config, $option_name)"
cmake --build build --config "$cmake_config"
echo "::endgroup::"

# Run CPack on the build tree, so that an option set to its non-default
# value cannot break packaging. `cmake --install` can work while CPack
# fails (for example, a component with no files, or a missing install
# rule), and only the release workflow would find it. We make a ZIP
# archive (enough for a test; the release workflow makes ZIP and TGZ)
# and check that it exists and is not empty.
# CPack is OFF for now. To run it again, set run_cpack to true, or set
# WEEKLY_CPACK=true in the environment of the step. The first run failed with
# "file INSTALL cannot find .../build/generators/Release/bin/slang-core-module-cache"
# in the `generators` component (SLANG_DXC_BUILD_FROM_SOURCE, linux-aarch64).
if [[ "$run_cpack" == "true" ]]; then
  echo "::group::Package Slang with CPack ($build_config, $option_name)"
  rm -rf cpack-out
  cpack --config build/CPackConfig.cmake -C "$cmake_config" \
    -G ZIP -B cpack-out
  archive=$(find cpack-out -maxdepth 1 -name '*.zip' | head -n1)
  if [[ -z "$archive" || ! -s "$archive" ]]; then
    echo "ERROR: CPack did not produce a non-empty ZIP archive"
    ls -la cpack-out || true
    exit 1
  fi
  echo "CPack produced: $archive"
  ls -la "$archive"
  echo "::endgroup::"
fi

# slang-static-unit-test only exists when SLANG_LIB_TYPE=STATIC, which is
# exactly this matrix entry.
# Gated on the option's *value*, not only its name: the target is defined for
# SLANG_LIB_TYPE=STATIC and does not exist for SHARED. Testing the name alone
# happens to work while the matrix carries a single STATIC entry, and would turn
# a future SHARED entry into a spurious "expected slang-static-unit-test at ..."
# job failure rather than a skipped step.
if [[ "$option_name" == "SLANG_LIB_TYPE" && "$value_arg" == "STATIC" ]]; then
  echo "::group::Run slang-static-unit-test ($build_config, $option_name)"
  if [[ "$target_os" == "windows" ]]; then
    test_path="$bin_dir/slang-static-unit-test.exe"
  else
    test_path="$bin_dir/slang-static-unit-test"
  fi
  if [[ ! -f "$test_path" ]]; then
    echo "ERROR: expected slang-static-unit-test at $test_path"
    ls -la "$bin_dir" || true
    exit 1
  fi
  "$test_path"
  echo "::endgroup::"
fi

# Runs the slangc that the build made, unless the option turned slangc off.
echo "::group::Verify slangc version ($build_config, $option_name)"
slangc_enabled=$(
  sed -n 's/^SLANG_ENABLE_SLANGC:[^=]*=//p' build/CMakeCache.txt |
    tr '[:upper:]' '[:lower:]'
)
case "$slangc_enabled" in
on | true | 1 | yes)
  if [[ "$target_os" == "windows" ]]; then
    slangc_path="$bin_dir/slangc.exe"
  else
    slangc_path="$bin_dir/slangc"
  fi

  if [[ ! -f "$slangc_path" ]]; then
    echo "ERROR: expected slangc at $slangc_path"
    ls -la "$bin_dir" || true
    exit 1
  fi

  # The subshell keeps the library paths out of the checks that follow.
  (
    export PATH="$bin_dir:$PATH"
    if [[ -d "$lib_dir" ]]; then
      if [[ "$target_os" == "macos" ]]; then
        export DYLD_LIBRARY_PATH="$lib_dir:${DYLD_LIBRARY_PATH:-}"
      else
        export LD_LIBRARY_PATH="$lib_dir:${LD_LIBRARY_PATH:-}"
      fi
    fi
    "$slangc_path" -v
  )
  ;;
off | false | 0 | no)
  echo "SLANG_ENABLE_SLANGC is ${slangc_enabled}; skipping slangc runtime check."
  ;;
*)
  echo "ERROR: could not determine SLANG_ENABLE_SLANGC from build/CMakeCache.txt"
  exit 1
  ;;
esac
echo "::endgroup::"

# Exercise `cmake --install` and a `find_package(slang)` consumer for
# entries that opt in via install_test. The static-lib build
# (SLANG_LIB_TYPE=STATIC) used to skip the install(EXPORT ...) step
# entirely, so a broken export would not have been caught by a plain
# configure+build. The find_package smoke test additionally guards the
# consumer path that actually broke in #11359: `cmake --install` can
# succeed while silently omitting slangTargets.cmake, and that only
# surfaces when a downstream calls find_package(slang). See issue #11359.
if [[ "$install_test" == "true" ]]; then
  echo "::group::Install Slang and verify find_package ($build_config, $option_name)"
  cmake --install build --config "$cmake_config" --prefix install
  # The monolithic standard-module library must be installed *in place of*
  # the loose module tree: the single library is present and no loose
  # *.slang-module files are installed. Exclusivity is checked on the
  # install prefix: the build tree intentionally contains both forms, so
  # the absence of loose modules is only meaningful after install.
  # See SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY.
  if [[ "$option_name" == "SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY" ]]; then
    loose=$(find install -name '*.slang-module')
    if [[ -n "$loose" ]]; then
      echo "ERROR: loose .slang-module files were installed alongside the monolithic library:"
      echo "$loose"
      exit 1
    fi
    lib=$(find install \( -name 'slang-standard-modules*.dll' -o -name 'libslang-standard-modules*.so' -o -name 'libslang-standard-modules*.dylib' \))
    if [[ -z "$lib" ]]; then
      echo "ERROR: the monolithic standard-modules library was not installed"
      find install -iname '*standard-modules*' || true
      exit 1
    fi
    echo "Monolithic install OK: loose modules absent, library present:"
    echo "$lib"
  fi
  # Minimal consumer that resolves the exported slang::slang target.
  mkdir -p consumer
  cat >consumer/CMakeLists.txt <<'EOF'
cmake_minimum_required(VERSION 3.25)
project(slang-find-package-smoke LANGUAGES CXX)
find_package(slang CONFIG REQUIRED)
if(NOT TARGET slang::slang)
    message(FATAL_ERROR "find_package(slang) did not define slang::slang")
endif()
EOF
  # CMAKE_PREFIX_PATH lets find_package locate the package config under
  # the install prefix regardless of the OS-specific config dir
  # (`cmake` on Windows, `${CMAKE_INSTALL_LIBDIR}/cmake/slang`
  # elsewhere; see SLANG_CMAKE_CONFIG_DIR in CMakeLists.txt).
  cmake -S consumer -B consumer/build -DCMAKE_PREFIX_PATH="$PWD/install"
  echo "::endgroup::"
fi

# Compile a shader that imports standard modules (slang.numerics,
# slang.functional) with the *installed* compiler, so the modules are
# resolved through the monolithic library -- exercising its lookup, LZ4
# decompression, and IR deserialization end to end. The install-prefix
# file checks above prove presence/absence but cannot catch an incomplete
# payload, an export mismatch, or a decompression failure; this does. The
# negative case removes the library and requires the same import to fail,
# proving the library (not a stray loose file) was the source.
if [[ "$option_name" == "SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY" ]]; then
  echo "::group::Verify monolithic library import at runtime ($build_config, $option_name)"
  if [[ "$target_os" == "windows" ]]; then
    slangc="install/bin/slangc.exe"
  else
    slangc="install/bin/slangc"
  fi
  export PATH="$PWD/install/bin:$PATH"
  export LD_LIBRARY_PATH="$PWD/install/lib:$PWD/install/bin:${LD_LIBRARY_PATH:-}"
  export DYLD_LIBRARY_PATH="$PWD/install/lib:$PWD/install/bin:${DYLD_LIBRARY_PATH:-}"
  shader="tests/functional/numerics-interoperability.slang"
  args=(-target hlsl -entry computeMain -stage compute -experimental-feature)

  echo "== positive: standard-module import must succeed through the installed library =="
  "$slangc" "$shader" "${args[@]}" -o "$tmp_dir/monolithic-positive.hlsl"

  lib=$(find install \( -name 'slang-standard-modules*.dll' -o -name 'libslang-standard-modules*.so' -o -name 'libslang-standard-modules*.dylib' \) | head -n1)
  if [[ -z "$lib" ]]; then
    echo "ERROR: could not locate the installed monolithic library for the negative test"
    exit 1
  fi
  echo "== negative: with $lib removed, the same import must fail =="
  mv "$lib" "$lib.disabled"
  if "$slangc" "$shader" "${args[@]}" -o "$tmp_dir/monolithic-negative.hlsl" 2>/dev/null; then
    echo "ERROR: import unexpectedly succeeded with the monolithic library removed"
    mv "$lib.disabled" "$lib"
    exit 1
  fi
  mv "$lib.disabled" "$lib"
  echo "Runtime import check passed: import works via the library and fails without it."
  echo "::endgroup::"
fi
