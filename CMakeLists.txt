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

if(CMAKE_TOOLCHAIN_FILE MATCHES "vita.toolchain.cmake")
    # Vita-specific setup
    set(IS_VITA_BUILD TRUE)
    include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
    find_package(SDL2 REQUIRED)

    set(VITA_APP_NAME "Voxels")
    set(VITA_TITLEID "vxlsS0001")
    set(VITA_VERSION "00.01")

    # Isolate Vita build environment
    set(CMAKE_FIND_ROOT_PATH "$ENV{VITASDK}/arm-vita-eabi")
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11 -Wno-psabi")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -Wno-psabi")

    add_executable(${PROJECT_NAME} 
       src/main.c
        src/customPerlinNoise.c
        src/customPerlinNoise.h
        src/ecs.h
        src/ecs.c
        src/gameData.h
        src/gameLogic.c
        src/gameLogic.h
        src/system.c
        src/system.h
    )
    
    target_compile_definitions(${PROJECT_NAME} PRIVATE VITA_BUILD)
    target_link_libraries(${PROJECT_NAME}
        SceDisplay_stub
        SceCtrl_stub
        SDL2::SDL2
        SDL2_image
        webp 
        webpdemux
        pthread
        #SDL2_ttf
        #m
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
else()
    # Linux-specific setup
    find_package(SDL2 REQUIRED)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")

    add_executable(${PROJECT_NAME} 
        src/main.c
        src/customPerlinNoise.c
        src/customPerlinNoise.h
        src/ecs.h
        src/ecs.c
        src/gameData.h
        src/gameLogic.c
        src/gameLogic.h
        src/system.c
        src/system.h
    )
    
    target_compile_definitions(${PROJECT_NAME} PRIVATE LINUX_BUILD)
    target_link_libraries(${PROJECT_NAME} 
        SDL2::SDL2
        SDL2_image
        #SDL2_ttf
        m
    )
endif()