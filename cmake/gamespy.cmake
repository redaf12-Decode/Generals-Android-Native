set(GS_OPENSSL FALSE)
set(GS_SECURECONNECT FALSE)
set(GS_BUILD_TESTS FALSE)
set(GS_INCLUDE_VOICE FALSE)
set(GAMESPY_SERVER_NAME "server.cnc-online.net")

FetchContent_Declare(
    gamespy
    GIT_REPOSITORY https://github.com/TheSuperHackers/GamespySDK.git
    GIT_TAG        07e3d15c500415abc281efb74322ab6d9c857eb8
    # Reset the checkout so reconfiguring does not fail on already-applied patches.
    PATCH_COMMAND  git checkout -- .
                   COMMAND git clean -fdq
                   COMMAND git apply --ignore-whitespace
                   "${CMAKE_CURRENT_LIST_DIR}/patches/gamespy-gsi-unix.patch"
                   "${CMAKE_CURRENT_LIST_DIR}/patches/gamespy-strlwr-c-only.patch"
                   "${CMAKE_CURRENT_LIST_DIR}/patches/gamespy-android-thread.patch"
)

FetchContent_MakeAvailable(gamespy)

if(ANDROID)
    # The SDK pins PIC to BUILD_SHARED_LIBS; these objects end up in the Android shared library.
    foreach(_gs_target gscdkey gschat gscommon gsgp gsgstats gsgt2 gshttp gsnatneg gspeer gspinger
                       gspt gsqr gsqr2 gssake gssc gsserverbrowsing gsvoice2 gswebservices gamespy)
        if(TARGET ${_gs_target})
            set_target_properties(${_gs_target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
        endif()
    endforeach()
endif()
