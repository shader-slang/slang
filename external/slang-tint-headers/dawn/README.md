# Dawn header that the release packages omit

`src/utils/compiler.h` is an unmodified copy of the file with the same path in
[google/dawn](https://github.com/google/dawn) at commit
`55d0e94a63fa660f155e43702e4671d2e625346d` (release `v20261201.210833`).
The license is the one in the header of the file.

The public Tint header `tint/tint.h` of the Dawn release packages includes
`src/tint/utils/macros/compiler.h`, and that file includes `src/utils/compiler.h`.
The release packages do not contain `src/utils/compiler.h`, so `slang-tint` takes it from here.

When you change the pinned Dawn release in `cmake/FetchDawnTint.cmake`, copy the file again from the new commit.
