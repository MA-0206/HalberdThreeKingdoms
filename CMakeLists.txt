cmake_minimum_required(VERSION 3.19)
project(HalberdThreeKingdoms LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Multimedia)

qt_standard_project_setup()

set(CMAKE_AUTORCC ON)

qt_add_executable(HalberdThreeKingdoms
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/ui/screens/mainwindow.cpp
    src/ui/screens/mainwindow.h
    src/ui/screens/mainwindow.ui
    src/engine/gameview.h
    src/engine/gameview.cpp
    src/engine/animator.h
    src/engine/animator.cpp
    assets/images/characters/liubei/liubei.qrc
    assets/images/ui/loading/start_background.qrc
    assets/images/maps/level_map/level_yellowscarf.qrc
    src/entities/EntityData.h
    src/entities/entity.h src/entities/entity.cpp
    src/entities/player/player.h src/entities/player/player.cpp
    src/ui/hud/gamehud.h src/ui/hud/gamehud.cpp
    src/entities/enemy/enemy.h src/entities/enemy/enemy.cpp
    assets/images/enemies/soldier/yellowscarf/yellowscarf.qrc
    src/world/world.h src/world/world.cpp
    src/core/jsonparser.h src/core/jsonparser.cpp
    assets/images/characters/guanyu/guanyu.qrc
    assets/images/ui/buttons/buttons.qrc
    src/ui/screens/pagemainmenu.h src/ui/screens/pagemainmenu.cpp src/ui/screens/pagemainmenu.ui
    src/ui/screens/pageselectrole.h src/ui/screens/pageselectrole.cpp src/ui/screens/pageselectrole.ui
    src/ui/screens/pageworldmap.h src/ui/screens/pageworldmap.cpp src/ui/screens/pageworldmap.ui
    src/ui/components/pagemanager.h src/ui/components/pagemanager.cpp
    src/engine/roleselectwidget.h src/engine/roleselectwidget.cpp
    assets/images/ui/characters/liubei/liubei.qrc
    assets/images/ui/characters/guanyu/guanyu.qrc
    src/ui/components/loadingwidget.h src/ui/components/loadingwidget.cpp
    src/entities/components/healthbaritem.h src/entities/components/healthbaritem.cpp
    assets/audio/bgm/bgm.qrc
    assets/audio/sfx/liubei/liubei.qrc
    assets/audio/sfx/guanyu/guanyu.qrc
    src/core/eventbus.h src/core/eventbus.cpp
    src/core/soundmanager.h src/core/soundmanager.cpp
    src/core/miniaudio_impl.cpp
    src/entities/components/floatingtextitem.h src/entities/components/floatingtextitem.cpp
    assets/images/maps/level_map/town.qrc
    src/ui/components/soundsettingspanel.h src/ui/components/soundsettingspanel.cpp
    src/ui/components/settingspanel.h src/ui/components/settingspanel.cpp
    assets/audio/sfx/general/generalSfx.qrc
    src/skills/SkillConfig.h
    src/skills/skill.h src/skills/skill.cpp
    src/world/HitBox.h
    src/entities/effectitem.h src/entities/effectitem.cpp
    src/core/animationframecache.h src/core/animationframecache.cpp
    src/skills/SkillInput.h
    assets/images/effects/effects.qrc
    src/skills/ProjectileConfig.h
    src/entities/components/projectileitem.h src/entities/components/projectileitem.cpp
    src/core/gameprogress.h src/core/gameprogress.cpp
    assets/images/ui/icons/skills/icons.qrc
    src/ui/hud/skillbarwidget.h src/ui/hud/skillbarwidget.cpp
    src/ui/components/skillpagewidget.h src/ui/components/skillpagewidget.cpp
)

target_link_libraries(HalberdThreeKingdoms
    PRIVATE
        Qt::Core
        Qt::Widgets
)

target_include_directories(HalberdThreeKingdoms PRIVATE
    src
    src/third_party/json
    src/third_party/miniaudio
    src/engine
    src/entities
    src/entities/components
    src/entities/player
    src/entities/enemy
    src/skills
    src/ui
    src/ui/components
    src/ui/screens
    src/ui/hud
    src/world
    src/core
)

install(TARGETS HalberdThreeKingdoms
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET HalberdThreeKingdoms
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

add_custom_command(TARGET HalberdThreeKingdoms POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/configs
    $<TARGET_FILE_DIR:HalberdThreeKingdoms>/configs
)
