# Record the binary's source revision when linking, before the checkout can move.
# Discovery reads this sidecar without executing code from candidate builds.
set(metadata "{}")
if(VERSION)
    string(JSON metadata SET "${metadata}" version "\"${VERSION}\"")
endif()
if(EXISTS "${SOURCE_DIR}/.git")
    find_program(git NAMES git)
    if(git)
        execute_process(
            COMMAND "${git}" rev-parse --verify HEAD
            WORKING_DIRECTORY "${SOURCE_DIR}"
            OUTPUT_VARIABLE commit
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            RESULT_VARIABLE status
        )
        if(status EQUAL 0 AND commit MATCHES "^[0-9a-f]+$")
            string(JSON metadata SET "${metadata}" commit "\"${commit}\"")
            execute_process(
                COMMAND
                    "${git}" --no-optional-locks status --porcelain
                    --untracked-files=normal
                WORKING_DIRECTORY "${SOURCE_DIR}"
                OUTPUT_VARIABLE changes
                ERROR_QUIET
                RESULT_VARIABLE status
            )
            if(status EQUAL 0)
                if(changes)
                    string(JSON metadata SET "${metadata}" dirty true)
                else()
                    string(JSON metadata SET "${metadata}" dirty false)
                endif()
            endif()
        endif()
    endif()
endif()
file(WRITE "${OUTPUT}" "${metadata}\n")
