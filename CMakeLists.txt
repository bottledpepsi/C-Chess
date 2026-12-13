cmake_minimum_required(VERSION 3.31)

project(C_Chess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

include(FetchContent)

FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        3.1.0
)

FetchContent_MakeAvailable(SFML)

add_executable(C_Chess MACOSX_BUNDLE
        src/core/Game.cpp
        include/core/Game.hpp
        include/core/MoveOutcome.hpp
        src/core/TimeControl.cpp
        src/core/SaveGame.cpp
        src/core/Pgn.cpp
        src/core/Clock.cpp
        src/core/Animation.cpp
        src/core/SoundCue.cpp
        src/core/Arrows.cpp
        include/core/Arrows.hpp
        include/core/SoundCue.hpp
        include/core/Animation.hpp
        include/core/Clock.hpp
        include/core/Pgn.hpp
        include/core/SaveGame.hpp
        include/core/TimeControl.hpp
        src/ui/Widgets.cpp
        include/ui/Widgets.hpp
        src/ui/MenuScreen.cpp
        include/ui/MenuScreen.hpp
        src/ui/PreferencesScreen.cpp
        src/ui/Slider.cpp
        include/ui/Slider.hpp
        include/ui/PreferencesScreen.hpp
        src/ui/TimeControlScreen.cpp
        include/ui/TimeControlScreen.hpp
        src/ui/ActionBar.cpp
        include/ui/ActionBar.hpp
        src/ui/Overlays.cpp
        include/ui/Overlays.hpp
        src/ui/Toast.cpp
        include/ui/Toast.hpp
        src/app/App.cpp
        src/render/BoardRenderer.cpp
        src/render/ArrowRenderer.cpp
        include/render/ArrowRenderer.hpp
        include/render/BoardRenderer.hpp
        src/render/BoardLayout.cpp
        include/render/BoardLayout.hpp
        src/app/AssetManager.cpp
        include/app/AssetManager.hpp
        src/app/Config.cpp
        src/app/OpenUrl.cpp
        include/app/OpenUrl.hpp
        include/app/Config.hpp
        src/input/InputHandler.cpp
        include/input/InputHandler.hpp
        src/input/BoardCoords.cpp
        include/input/BoardCoords.hpp
        src/render/PieceRenderer.cpp
        include/render/PieceRenderer.hpp
        include/render/BoardConstants.hpp
        include/render/PieceTextureKey.hpp
        include/render/Theme.hpp
        src/render/Draw.cpp
        include/render/Draw.hpp
        src/render/PromotionRenderer.cpp
        include/render/PromotionRenderer.hpp
        src/render/GameOverRenderer.cpp
        include/render/GameOverRenderer.hpp
        src/render/TrayRenderer.cpp
        include/render/TrayRenderer.hpp
        src/render/ClockRenderer.cpp
        include/render/ClockRenderer.hpp
        src/render/MoveHistoryPanel.cpp
        include/render/MoveHistoryPanel.hpp
)

if(WIN32)

    target_compile_definitions(C_Chess PRIVATE SFML_STATIC)

elseif(APPLE)

    enable_language(OBJCXX)

endif()

target_link_libraries(C_Chess PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
        SFML::Audio
)

if(WIN32)
    target_link_libraries(C_Chess PRIVATE shell32)   # ShellExecute, for the website link
endif()

if(WIN32 AND MINGW)

    target_link_options(C_Chess PRIVATE
            -static-libgcc
            -static-libstdc++
    )

    get_filename_component(MINGW_BIN_DIR
            ${CMAKE_CXX_COMPILER}
            DIRECTORY
    )

    add_custom_command(
            TARGET C_Chess POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MINGW_BIN_DIR}/libwinpthread-1.dll"
            "$<TARGET_FILE_DIR:C_Chess>"
    )

endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    add_custom_command(
            TARGET C_Chess POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:C_Chess>/assets"
    )
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/config.toml")
    add_custom_command(
            TARGET C_Chess POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/config.toml"
            "$<TARGET_FILE_DIR:C_Chess>/config.toml"
    )
endif()
