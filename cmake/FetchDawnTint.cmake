# Fetches the release package of Dawn that has Tint, the WGSL compiler, for the slang-tint wrapper.
#
# Slang does not build Tint. The Dawn project publishes static-library packages of each release
# at https://github.com/google/dawn/releases, and the slang-tint wrapper in source/slang-tint links
# with `webgpu_dawn`, the library of the package that has all of Tint.
#
# To change the version of Tint, change `slang_tint_dawn_release_tag` and
# `slang_tint_dawn_commit`, change the hashes below to the `digest` of each asset of the release,
# and the hash of `src/utils/compiler.h` of that commit.
# A new version of Tint can need changes in source/slang-tint/slang-tint.cpp, because the C++
# interface of Tint is not stable.
set(slang_tint_dawn_release_tag "v20261201.210833")
set(slang_tint_dawn_commit "55d0e94a63fa660f155e43702e4671d2e625346d")

# The public header tint/tint.h of the packages includes src/tint/utils/macros/compiler.h, and that
# file includes src/utils/compiler.h of Dawn. The packages do not have the last one, so we fetch
# it from the commit of the release.
set(slang_tint_dawn_compiler_header_hash
    "da2f06fe146a5ac645e0b7f74a697895f107debd337f1f7ee59e2679f83d834a"
)

# Returns the name of the package asset (without "Dawn-<commit>-" and "-Release.tar.gz") and its
# SHA-256 hash for the platform that we build for, or an empty name if the Dawn project does not
# publish a package for the platform.
#
# We always use the Release package. The Debug packages are 2 to 25 times larger, and the Tint
# code of the wrapper does not need them.
function(_slang_tint_select_dawn_package out_platform out_hash)
    set(platform "")
    set(hash "")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
            set(platform "ubuntu-latest")
            set(hash
                "9cd2faa062de115b73229b708979f8d0334c682898f9d13779f72f5c0b3a99c0"
            )
        endif()
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
            set(platform "windows-latest")
            set(hash
                "8a8a3a70bc27e72af1f313f20badf74fe2067a6c38d329f055511346127a27c0"
            )
        endif()
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64|ARM64)$")
            set(platform "macos-latest")
            set(hash
                "87a994d1769abcb5ad8d296ee0b5b7a632207cd061690e901825cedd3c47eed8"
            )
        elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
            set(platform "macos-15-intel")
            set(hash
                "653e2c068918f9974d4c43c60c72f3cd545c47bfc8e7969151e197fb95e2c575"
            )
        endif()
    endif()
    set(${out_platform} "${platform}" PARENT_SCOPE)
    set(${out_hash} "${hash}" PARENT_SCOPE)
endfunction()

# Finds the root of an extracted Dawn package: the directory that has include/tint/tint.h. The
# archives have one top-level directory, so the root is `dir` or a child of `dir`.
function(_slang_tint_find_package_root dir out_root)
    set(${out_root} "" PARENT_SCOPE)
    if(EXISTS "${dir}/include/tint/tint.h")
        set(${out_root} "${dir}" PARENT_SCOPE)
        return()
    endif()
    file(GLOB candidates LIST_DIRECTORIES TRUE "${dir}/*")
    foreach(candidate ${candidates})
        if(EXISTS "${candidate}/include/tint/tint.h")
            set(${out_root} "${candidate}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

# Downloads and extracts the archive at `url` into `extract_dir`, unless `extract_dir` has files.
# `url` can also be a path to a local archive. `hash` is optional; with a hash, the download
# fails if the archive has another SHA-256 hash. Sets `${out_ok}` to TRUE or FALSE.
function(_slang_tint_download_and_extract url hash extract_dir out_ok)
    set(${out_ok} FALSE PARENT_SCOPE)
    file(GLOB existing "${extract_dir}/*")
    if(existing)
        message(STATUS "slang-tint: using the Dawn package in ${extract_dir}")
        set(${out_ok} TRUE PARENT_SCOPE)
        return()
    endif()

    if(EXISTS "${url}")
        set(archive "${url}")
    else()
        cmake_path(GET url FILENAME archive_name)
        set(archive "${extract_dir}/../${archive_name}")
        cmake_path(NORMAL_PATH archive)
        if(NOT EXISTS "${archive}")
            message(
                STATUS
                "slang-tint: downloading the Dawn package from ${url}"
            )
            if(hash)
                set(hash_argument EXPECTED_HASH SHA256=${hash})
            else()
                set(hash_argument)
            endif()
            file(DOWNLOAD "${url}" "${archive}" ${hash_argument} STATUS status)
            list(GET status 0 status_code)
            list(GET status 1 status_string)
            if(NOT status_code EQUAL 0)
                # A failed download can leave a partial file that the next configure would trust.
                file(REMOVE "${archive}")
                message(
                    STATUS
                    "slang-tint: unable to download ${url}: ${status_string}"
                )
                return()
            endif()
        endif()
    endif()

    file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${extract_dir}")
    set(${out_ok} TRUE PARENT_SCOPE)
endfunction()

# Sets `${out_include_dir}` to an include directory that has src/utils/compiler.h, and `${out_ok}`
# to TRUE or FALSE. A package that has the header (a future package can have it) is used as it is.
# Otherwise we download the header of the pinned Dawn commit, and check its SHA-256 hash.
function(
    _slang_tint_get_dawn_compiler_header
    package_root
    out_include_dir
    out_ok
)
    set(${out_ok} FALSE PARENT_SCOPE)
    if(EXISTS "${package_root}/include/src/utils/compiler.h")
        set(${out_include_dir} "${package_root}/include" PARENT_SCOPE)
        set(${out_ok} TRUE PARENT_SCOPE)
        return()
    endif()

    set(include_dir
        "${CMAKE_BINARY_DIR}/dawn-tint/utils-${slang_tint_dawn_commit}"
    )
    set(header "${include_dir}/src/utils/compiler.h")
    if(NOT EXISTS "${header}")
        set(url
            "https://raw.githubusercontent.com/google/dawn/${slang_tint_dawn_commit}/src/utils/compiler.h"
        )
        message(STATUS "slang-tint: downloading ${url}")
        file(
            DOWNLOAD "${url}" "${header}"
            EXPECTED_HASH SHA256=${slang_tint_dawn_compiler_header_hash}
            STATUS status
        )
        list(GET status 0 status_code)
        list(GET status 1 status_string)
        if(NOT status_code EQUAL 0)
            file(REMOVE "${header}")
            message(
                STATUS
                "slang-tint: unable to download ${url}: ${status_string}"
            )
            return()
        endif()
    endif()
    set(${out_include_dir} "${include_dir}" PARENT_SCOPE)
    set(${out_ok} TRUE PARENT_SCOPE)
endfunction()

# Sets SLANG_TINT_DAWN_PACKAGE_DIR to the root of the Dawn release package, SLANG_TINT_DAWN_UTILS_INCLUDE_DIR
# to the include directory with src/utils/compiler.h, and creates the imported
# target `slang_tint_dawn_library` for the library of the package. All of them are unset if there is no
# package.
#
# SLANG_TINT_FLAVOR selects the behavior:
# - DISABLE: do nothing.
# - FETCH_DAWN_PACKAGE_IF_POSSIBLE: use the package if there is one for this platform and it can be
#   fetched, and print a status message and continue without Tint if not.
# - FETCH_DAWN_PACKAGE: like the above, but it is an error if there is no package.
#
# SLANG_TINT_DAWN_PACKAGE_URL replaces the URL of the package. It can be an URL, or a path to
# a local archive or to a local directory with an extracted package. We do not check the hash of
# such a package.
function(fetch_dawn_package_for_slang_tint)
    set(SLANG_TINT_DAWN_PACKAGE_DIR "" PARENT_SCOPE)
    set(SLANG_TINT_DAWN_UTILS_INCLUDE_DIR "" PARENT_SCOPE)
    if(SLANG_TINT_FLAVOR STREQUAL "DISABLE")
        return()
    endif()

    if(SLANG_TINT_FLAVOR STREQUAL "FETCH_DAWN_PACKAGE")
        set(failure_type FATAL_ERROR)
    else()
        set(failure_type STATUS)
    endif()

    set(url "${SLANG_TINT_DAWN_PACKAGE_URL}")
    set(hash "")
    if(NOT url)
        _slang_tint_select_dawn_package(platform hash)
        if(NOT platform)
            message(
                ${failure_type}
                "slang-tint: the Dawn project has no release package for ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR}, so Slang is built without Tint. Set SLANG_TINT_DAWN_PACKAGE_URL to use another package."
            )
            return()
        endif()
        set(package_name "Dawn-${slang_tint_dawn_commit}-${platform}-Release")
        set(url
            "https://github.com/google/dawn/releases/download/${slang_tint_dawn_release_tag}/${package_name}.tar.gz"
        )
    endif()

    if(IS_DIRECTORY "${url}")
        set(extract_dir "${url}")
    else()
        # The headers of Tint have deep directories, and the packages have a long top-level
        # directory, so the path of the longest header is close to the limit of 260 characters
        # of Windows. Therefore the directory of each package has a short name: the first
        # characters of the hash of its URL.
        string(SHA256 url_hash "${url}")
        string(SUBSTRING "${url_hash}" 0 8 url_hash)
        set(extract_dir "${CMAKE_BINARY_DIR}/dawn-tint/${url_hash}")
        _slang_tint_download_and_extract("${url}" "${hash}" "${extract_dir}" ok)
        if(NOT ok)
            message(
                ${failure_type}
                "slang-tint: unable to get the Dawn package from ${url}, so Slang is built without Tint."
            )
            return()
        endif()
    endif()

    _slang_tint_find_package_root("${extract_dir}" package_root)
    if(NOT package_root)
        message(
            ${failure_type}
            "slang-tint: ${extract_dir} does not have include/tint/tint.h, so Slang is built without Tint."
        )
        return()
    endif()

    file(
        GLOB slang_tint_dawn_library_files
        "${package_root}/lib/webgpu_dawn.lib"
        "${package_root}/lib/libwebgpu_dawn.a"
        "${package_root}/lib64/libwebgpu_dawn.a"
    )
    list(GET slang_tint_dawn_library_files 0 slang_tint_dawn_library_file)
    if(NOT slang_tint_dawn_library_file)
        message(
            ${failure_type}
            "slang-tint: ${package_root} does not have the webgpu_dawn library, so Slang is built without Tint."
        )
        return()
    endif()

    _slang_tint_get_dawn_compiler_header("${package_root}" utils_include_dir ok)
    if(NOT ok)
        message(
            ${failure_type}
            "slang-tint: unable to get src/utils/compiler.h of Dawn, so Slang is built without Tint."
        )
        return()
    endif()

    add_library(slang_tint_dawn_library STATIC IMPORTED GLOBAL)
    set_target_properties(
        slang_tint_dawn_library
        PROPERTIES IMPORTED_LOCATION "${slang_tint_dawn_library_file}"
    )
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Dawn uses these system libraries (see lib64/cmake/Dawn/DawnTargets.cmake).
        set_property(
            TARGET slang_tint_dawn_library
            PROPERTY
                INTERFACE_LINK_LIBRARIES ${CMAKE_DL_LIBS} rt Threads::Threads
        )
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        set_property(
            TARGET slang_tint_dawn_library
            PROPERTY INTERFACE_LINK_LIBRARIES "-framework CoreFoundation"
        )
    endif()
    set(SLANG_TINT_DAWN_PACKAGE_DIR "${package_root}" PARENT_SCOPE)
    set(SLANG_TINT_DAWN_UTILS_INCLUDE_DIR "${utils_include_dir}" PARENT_SCOPE)
    message(STATUS "slang-tint: using the Dawn package in ${package_root}")
endfunction()
