# Expands the option list into one matrix entry per option, and lists the
# platforms that the option applies to.
#
# Input:  .github/cmake-options-matrix.json
# Arg:    $platforms, the content of .github/cmake-options-platforms.json
# Output: {include: [{entry, hosted: {include: [platform, ...]}, has_hosted,
#                    glibc: {include: [platform, ...]}, has_glibc, container}, ...]}
#
# An option applies to a platform unless one of its flags excludes that platform.
# Excluding an option here means that no runner is started for it, instead of a
# runner that starts and then skips every step.

# True when the entry (the input) applies to $platform.
def applies($platform):
  (.macos_only != "true" or $platform.os == "macos")
  and (.linux_only != "true" or $platform.os == "linux")
  and (.windows_only != "true" or $platform.os == "windows")
  and (.container_only != "true" or $platform.container == true)
  and (.skip_linux_aarch64 != "true" or $platform.os != "linux" or $platform.platform != "aarch64");

{
  include: [
    .include[]
    | . as $entry
    | [$platforms.hosted[] | . as $platform | select($entry | applies($platform))] as $hosted
    | [$platforms.glibc[] | . as $platform | select($entry | applies($platform))] as $glibc
    | {
        entry: $entry,
        hosted: {include: $hosted},
        has_hosted: ($hosted | length > 0),
        glibc: {include: $glibc},
        has_glibc: ($glibc | length > 0),
        container: ($entry | applies($platforms.container))
      }
  ]
}
