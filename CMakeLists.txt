cmake_minimum_required(VERSION 3.20)
project(ChaosLegionPort CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)
pkg_check_modules(AVCODEC REQUIRED libavcodec)
pkg_check_modules(AVFORMAT REQUIRED libavformat)
pkg_check_modules(AVUTIL REQUIRED libavutil)
pkg_check_modules(SWSCALE REQUIRED libswscale)

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
    ${AVCODEC_INCLUDE_DIRS}
    ${AVFORMAT_INCLUDE_DIRS}
    ${AVUTIL_INCLUDE_DIRS}
    ${SWSCALE_INCLUDE_DIRS}
)

set(COMMON_LIBS
    ${SDL2_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
    ${OPENGL_LIBRARIES}
    GLEW
    avcodec avformat avutil swscale
)

# ─── Core del motor ───
set(ENGINE_SOURCES
    src/render/Texture.cpp
    src/render/TextRenderer.cpp
    src/render/StageRenderer.cpp
    src/render/Renderer.cpp          # ← AGREGADO
    src/render/RenderStates.cpp      # ← AGREGADO
    src/render/Shaders.cpp           # ← AGREGADO
    src/video/VideoPlayer.cpp
    src/entity/Entity.cpp
    src/formats/CpcFile.cpp
    src/formats/GcsFile.cpp
    src/formats/PacFile.cpp
)

set(GAME_SOURCES
    src/game/Game.cpp
    src/game/Stage.cpp
    src/game/StageLoader.cpp
    src/game/Player.cpp
    src/game/Enemy.cpp
    src/game/Legion.cpp
    src/game/Door.cpp
    src/game/ItemSprite.cpp
    src/game/Hud.cpp
)

# ─── Main executable ───
add_executable(ChaosLegion
    src/main.cpp
    ${ENGINE_SOURCES}
    ${GAME_SOURCES}
)
target_link_libraries(ChaosLegion ${COMMON_LIBS})

# Copia glsl/ junto al binario
add_custom_command(TARGET ChaosLegion POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/glsl
        $<TARGET_FILE_DIR:ChaosLegion>/glsl
)

# ─── ModelDebugger (moderno) ───
add_executable(ModelDebugger
    src/debug/main_model_debugger.cpp
    src/entity/Entity.cpp
    src/formats/CpcFile.cpp
    src/render/Texture.cpp
    src/render/Renderer.cpp       # ← para el Renderer moderno
    src/render/Shaders.cpp        # ← shader mgr
    src/render/RenderStates.cpp   # ← por si referenciás
)
target_link_libraries(ModelDebugger ${COMMON_LIBS})

add_custom_command(TARGET ModelDebugger POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/glsl
        $<TARGET_FILE_DIR:ModelDebugger>/glsl
)

# ─── Otras herramientas (sin cambios) ───
add_executable(TextureViewer
    src/debug/main_texture_viewer.cpp
    src/render/Texture.cpp
)
target_link_libraries(TextureViewer ${COMMON_LIBS})

add_executable(DebugUV
    src/debug/main_debug_uv.cpp
    src/render/Texture.cpp
)
target_link_libraries(DebugUV ${COMMON_LIBS})

add_executable(TgaViewer
    src/debug/tga_viewer.cpp
    src/render/Texture.cpp
)
target_link_libraries(TgaViewer ${COMMON_LIBS})

add_executable(UVViewer
    src/debug/main_uv_viewer.cpp
    src/render/Texture.cpp
)
target_link_libraries(UVViewer ${COMMON_LIBS})

add_executable(TestGcs
    tools/test_gcs.cpp
    src/formats/GcsFile.cpp
    src/formats/CpcFile.cpp
    src/entity/Entity.cpp
    src/render/Texture.cpp
    src/game/Stage.cpp
    src/game/Enemy.cpp
    src/game/Door.cpp
)
target_link_libraries(TestGcs ${COMMON_LIBS})

add_executable(TestPac
    tools/test_pac.cpp
    src/formats/PacFile.cpp
    src/formats/CpcFile.cpp
    src/formats/GcsFile.cpp
    src/entity/Entity.cpp
    src/render/Texture.cpp
    src/game/Stage.cpp
    src/game/Enemy.cpp
    src/game/Door.cpp
)
target_link_libraries(TestPac ${COMMON_LIBS})

# Copiar assets al build (si existe la carpeta)
if(EXISTS ${CMAKE_SOURCE_DIR}/assets)
    file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})
endif()