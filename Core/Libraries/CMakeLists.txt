# Base headers shared by all libraries
add_subdirectory(Include)

# WW common libraries decended from earliest C&C games
add_subdirectory(Source/WWVegas)

# profiling and debug libraries are the legacy Windows implementations.
if(NOT ANDROID)
    add_subdirectory(Source/profile)
    add_subdirectory(Source/debug)
endif()

add_subdirectory(Source/EABrowserDispatch)
add_subdirectory(Source/EABrowserEngine)
add_subdirectory(Source/Compression)
