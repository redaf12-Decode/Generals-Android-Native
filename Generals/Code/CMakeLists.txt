# g stands for Generals, i stands for Interface
add_library(gi_gameengine_include INTERFACE)
add_library(gi_libraries_source_wwvegas INTERFACE)
add_library(gi_main INTERFACE)
add_library(gi_always INTERFACE)
add_library(gi_always_no_pch INTERFACE) # Use this for Shared Libs with MFC AFX

target_include_directories(gi_gameengine_include INTERFACE "GameEngine/Include")
target_include_directories(gi_libraries_source_wwvegas INTERFACE "Libraries/Source/WWVegas")
target_include_directories(gi_main INTERFACE "Main")

target_compile_definitions(gi_always INTERFACE
    RTS_GENERALS=1
)
target_compile_definitions(gi_always_no_pch INTERFACE
    RTS_GENERALS=1
)
target_link_libraries(gi_gameengine_include INTERFACE
    corei_gameengine_include
)
target_link_libraries(gi_always INTERFACE
    corei_always # Must stay below so headers from game are included first
)
target_link_libraries(gi_always_no_pch INTERFACE
    corei_always_no_pch # Must stay below so headers from game are included first
)

# Contains internal libraries
add_subdirectory(Libraries)

# Base GameEngine library
add_subdirectory(GameEngine)

# Platform specific GameEngine code.  Android's device is the Vulkan renderer;
# the Win32/D3D8 W3DDevice is not part of the Android build yet.
if(NOT ANDROID)
    add_subdirectory(GameEngineDevice)
endif()

# Contains the main game exe target.  Android supplies its own entry point.
if(NOT ANDROID)
    add_subdirectory(Main)
endif()

if ((RTS_BUILD_GENERALS_TOOLS OR RTS_BUILD_GENERALS_EXTRAS) AND NOT ANDROID)
    add_subdirectory(Tools)
endif()
