cmake_minimum_required(VERSION 3.16)

# Option to force Linux build
option(FORCE_LINUX_BUILD "Force Linux build even if VITASDK exists" OFF)

if(NOT FORCE_LINUX_BUILD AND DEFINED ENV{VITASDK})
    # Vita build configuration
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
    message(STATUS "Configuring for PlayStation Vita build")
else()
    # Linux build configuration
    message(STATUS "Configuring for Linux build")
    set(IS_VITA_BUILD FALSE)
endif()

project(voxels)

find_package(SDL2 REQUIRED)
add_executable(${PROJECT_NAME}
    src/customPerlinNoise.h
    src/ecs.h
    src/gameData.h
    src/gameLogic.h
    src/system.h

    src/system.c
    src/main.c
    src/customPerlinNoise.c
    src/gameLogic.c
    src/ecs.c
)

target_link_libraries(${PROJECT_NAME}
    SDL2::SDL2
    SDL2_image
    #SDL2_ttf
    m
)

if(CMAKE_TOOLCHAIN_FILE MATCHES "vita.toolchain.cmake")
    # Vita-specific setup
    set(IS_VITA_BUILD TRUE)
    include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

    set(VITA_APP_NAME "Voxels")
    set(VITA_TITLEID "VOXEL0001")
    set(VITA_VERSION "00.04")

    # Isolate Vita build environment
    set(CMAKE_FIND_ROOT_PATH "$ENV{VITASDK}/arm-vita-eabi")
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11 -Wno-psabi")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -Wno-psabi")


    target_compile_definitions(${PROJECT_NAME} PRIVATE VITA_BUILD)
    target_link_libraries(${PROJECT_NAME}
        SceDisplay_stub
        SceCtrl_stub
        webp
        webpdemux
        pthread
        #freetype
        #freetype2
    )
    target_include_directories(${PROJECT_NAME} PRIVATE
        "$ENV{VITASDK}/arm-vita-eabi/include/freetype2/freetype"
        "$ENV{VITASDK}/arm-vita-eabi/include/freetype2"
        "$ENV{VITASDK}/arm-vita-eabi/include/freetype2/freetype/config"
    )
    vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME})
    vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
        VERSION ${VITA_VERSION}
        NAME ${VITA_APP_NAME}
        FILE ${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/icon0.png sce_sys/icon0.png
        FILE ${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/pic0.png sce_sys/pic0.png
        FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
        FILE sce_sys/livearea/contents/logo0.png sce_sys/livearea/contents/logo0.png
        FILE sce_sys/livearea/contents/logo1.png sce_sys/livearea/contents/logo1.png
        FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
        FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
    )
else() # Linux-specific setup

    find_package(Doxygen REQUIRED)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11 -g")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -g")

    if(DOXYGEN_FOUND)
        set(DOXYGEN_PROJECT_NAME "SimpleCalc")
        set(DOXYGEN_PROJECT_NUMBER "${PROJECT_VERSION}")
        set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/docs")
        set(DOXYGEN_RECURSIVE YES)
        set(DOXYGEN_EXTRACT_ALL YES)
        set(DOXYGEN_EXTRACT_PRIVATE YES)
        set(DOXYGEN_EXTRACT_STATIC YES)
        set(DOXYGEN_GENERATE_HTML YES)
        set(DOXYGEN_HAVE_DOT YES)
        set(DOXYGEN_CALL_GRAPH YES)
        set(DOXYGEN_CALLER_GRAPH YES)
        set(DOXYGEN_GENERATE_LATEX NO)
        set(DOXYGEN_FILE_PATTERNS "*.c" "*.h")

        # Use modern doxygen_add_docs - pass input directories directly
        doxygen_add_docs(docs
            ${CMAKE_SOURCE_DIR}/src
            COMMENT "Generating API documentation with Doxygen"
        )
    endif()

    target_compile_definitions(${PROJECT_NAME} PRIVATE LINUX_BUILD)
    target_link_libraries(${PROJECT_NAME}

    )
endif()

target_include_directories(${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
