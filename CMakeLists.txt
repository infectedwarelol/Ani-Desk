cmake_minimum_required(VERSION 3.21)

project(Ani-Desk VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

include(GNUInstallDirs)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_executable(Ani-Desk
    src/main.cpp
    src/AniCliBackend.h
    src/AniCliBackend.cpp
    src/AniListClient.h
    src/AniListClient.cpp
    src/DependencyChecker.h
    src/DependencyChecker.cpp
    src/GamepadInput.h
    src/GamepadInput.cpp
    src/ImageCacheProvider.h
    src/ImageCacheProvider.cpp
    src/LibraryController.h
    src/LibraryController.cpp
    src/MpvIpcWatcher.h
    src/MpvIpcWatcher.cpp
    src/ProcessRunner.h
    src/ProcessRunner.cpp
    src/Storage.h
    src/Storage.cpp
    src/menu-capture.sh
)

qt_add_qml_module(Ani-Desk
    URI AniDesk
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/HomePage.qml
        qml/HeroBanner.qml
        qml/PosterRow.qml
        qml/PosterCard.qml
        qml/SearchPage.qml
        qml/DetailPage.qml
        qml/EpisodeGrid.qml
        qml/DependencyPage.qml
        qml/ErrorPanel.qml
        qml/FocusFrame.qml
)

target_link_libraries(Ani-Desk PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

target_compile_options(Ani-Desk PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

add_custom_command(TARGET Ani-Desk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/src/menu-capture.sh
        $<TARGET_FILE_DIR:Ani-Desk>/menu-capture.sh
    VERBATIM
)

install(TARGETS Ani-Desk RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(CODE "file(CREATE_LINK Ani-Desk \"\$ENV{DESTDIR}${CMAKE_INSTALL_FULL_BINDIR}/ani-desk\" SYMBOLIC)")
install(PROGRAMS src/menu-capture.sh DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/ani-desk)
install(FILES data/Ani-Desk.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
