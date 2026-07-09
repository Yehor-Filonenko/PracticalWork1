# CMakeList.txt: проєкт CMake для PracticalWork1; додайте сюди вихідний код і визначення,
# вкажіть тут логіку, специфічну для проєкту.

# Додайте джерела до виконуваного файлу цього проєкту.
add_executable(PracticalWork1
        code/Main.h
        code/Main.cpp
        code/FishGame.h
        code/FishGame.cpp

        code/window/Window.h
        code/window/Window.cpp
        code/window/Layout.h
        code/window/Layout.cpp

        code/serializable/Fish.h
        code/serializable/Fish.cpp
        code/serializable/GameMap.h
        code/serializable/GameMap.cpp

        code/fishing/CaughtFish.h
        code/fishing/CaughtFish.cpp
        code/fishing/FishingManager.h
        code/fishing/FishingManager.cpp
        code/fishing/QteMinigame.h
        code/fishing/QteMinigame.cpp
        code/fishing/QteRenderer.h
        code/fishing/QteRenderer.cpp

        code/utils/Timer.h
        code/utils/Timer.cpp
        code/utils/Format.h
        code/utils/Format.cpp
        code/utils/input/Input.h
        code/utils/input/Input.cpp

        code/io/JsonValue.h
        code/io/JsonValue.cpp
        code/io/FileIO.h
        code/io/FileIO.cpp

        code/menu/Menu.h
        code/menu/Menu.cpp
        code/menu/BubbleSystem.h
        code/menu/BubbleSystem.cpp

        code/animator/Animator.h
        code/animator/Animator.cpp
        code/animator/AnimationClip.h
        code/animator/AnimatorRegistry.h
        code/animator/AnimatorRegistry.cpp
        code/animator/AnimationLoader.h
        code/animator/AnimationLoader.cpp

        code/settings/Settings.h
        code/settings/Settings.cpp
        code/settings/GameMode.h

        code/economy/Economy.h
        code/economy/Economy.cpp

        code/playing/PlayingScreen.h
        code/playing/PlayingScreen.cpp
        code/playing/CatchWindowRenderer.h
        code/playing/CatchWindowRenderer.cpp

        code/bestiary/BestiaryScreen.h
        code/bestiary/BestiaryScreen.cpp

        code/settings/SettingsScreen.h
        code/settings/SettingsScreen.cpp

        code/player/Player.h
        code/player/Player.cpp
    )

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET PracticalWork1 PROPERTY CXX_STANDARD 20)
endif()

# Кодування CP1251
if (MSVC)
  target_compile_options(PracticalWork1 PRIVATE /source-charset:utf-8 /execution-charset:windows-1251)
elseif (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")

  target_compile_options(PracticalWork1 PRIVATE -finput-charset=UTF-8 -fexec-charset=CP1251)
endif()

# Ассети (assets/)
add_custom_target(copy_assets ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_CURRENT_SOURCE_DIR}/assets"
          "${CMAKE_CURRENT_BINARY_DIR}/assets"
  COMMENT "Копіювання assets у каталог зі збіркою")


add_dependencies(PracticalWork1 copy_assets)

