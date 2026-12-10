set(WWDOWNLOAD_SRC
    Download.h
    DownloadDebug.h
    downloaddefs.h
    ftp.h
    ftpdefs.h
    hresult_compat.h
    Registry.h
    urlBuilder.cpp
    urlBuilder.h
)

if(WIN32)
    list(APPEND WWDOWNLOAD_SRC
        Download.cpp
        FTP.cpp
        registry.cpp
    )
else()
    # Android/POSIX: patch downloads are stubbed; the Windows FTP client is not built.
    list(APPEND WWDOWNLOAD_SRC
        Download_posix.cpp
        ftp_posix.cpp
        registry_posix.cpp
    )
endif()

add_library(corei_wwdownload INTERFACE)

target_sources(corei_wwdownload INTERFACE ${WWDOWNLOAD_SRC})

target_link_libraries(corei_wwdownload INTERFACE
    core_wwcommon
)
