cmake_minimum_required(VERSION 3.16)

project(PlantExpeditionSFML LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(plant_expedition
    src/AssetManager.cpp
    src/BattleRewardScene.cpp
    src/BattleScene.cpp
    src/Card.cpp
    src/CardIntroScene.cpp
    src/DeckManager.cpp
    src/DraftScene.cpp
    src/Entity.cpp
    src/Game.cpp
    src/GameOverScene.cpp
    src/MapScene.cpp
    src/SceneManager.cpp
    src/StartScene.cpp
    src/VictoryScene.cpp
    src/main.cpp
)

target_include_directories(plant_expedition PRIVATE src)

target_link_libraries(plant_expedition PRIVATE sfml-graphics sfml-window sfml-system)

add_custom_command(TARGET plant_expedition POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:plant_expedition>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:plant_expedition>/data
)

if (WIN32)
    add_custom_command(TARGET plant_expedition POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:plant_expedition>
                $<TARGET_FILE_DIR:plant_expedition>
        COMMAND_EXPAND_LISTS
    )
endif()

if (MSVC)
    target_compile_options(plant_expedition PRIVATE /utf-8)
endif()
