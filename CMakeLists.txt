cmake_minimum_required(VERSION 3.21)
project(QuanalvBrowse VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql WebEngineCore WebEngineWidgets)

qt_add_executable(quanalv-browse
    src/main.cpp
    src/BrowserWindow.h
    src/BrowserWindow.cpp
    src/BookmarkStore.h
    src/BookmarkStore.cpp
    src/ToolbarPolish.h
    src/ToolbarPolish.cpp
    src/TabWebPage.h
    src/TabWebPage.cpp
    src/PermissionStore.h
    src/PermissionStore.cpp
    src/BookmarksPage.h
    src/BookmarksPage.cpp
    src/CookieManager.h
    src/CookieManager.cpp
    src/SettingsPage.h
    src/SettingsPage.cpp
    src/UpdatesPage.h
    src/UpdatesPage.cpp
    src/SessionStore.h
    src/SessionStore.cpp
    src/HistoryStore.h
    src/HistoryStore.cpp
    src/DownloadManager.h
    src/DownloadManager.cpp
    src/DownloadStore.h
    src/DownloadStore.cpp
    src/TabPinManager.h
    src/TabPinManager.cpp
    src/FindBar.h
    src/FindBar.cpp
    src/TabShortcuts.h
    src/TabShortcuts.cpp
    src/FullscreenController.h
    src/FullscreenController.cpp
    src/WebContextMenu.h
    src/WebContextMenu.cpp
    src/OmniboxPopup.h
    src/OmniboxPopup.cpp
    src/CrashPage.h
    src/CrashPage.cpp
    src/SecurityPrompts.h
    src/SecurityPrompts.cpp
    src/PrintHelper.h
    src/PrintHelper.cpp
    src/AdBlocker.h
    src/AdBlocker.cpp
    src/TabAudioController.h
    src/TabAudioController.cpp
    src/PasswordStore.h
    src/PasswordStore.cpp
    src/ViewSourceHelper.h
    src/ViewSourceHelper.cpp
    src/ProfileManager.h
    src/ProfileManager.cpp
    src/SpellCheckManager.h
    src/SpellCheckManager.cpp
    src/PackageVerifier.h
    src/PackageVerifier.cpp
    src/NewTabPage.h
    src/NewTabPage.cpp
    src/Theme.h
    src/Theme.cpp
    resources/resources.qrc
)

target_link_libraries(quanalv-browse PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::WebEngineCore
    Qt6::WebEngineWidgets
)

set_target_properties(quanalv-browse PROPERTIES
    WIN32_EXECUTABLE TRUE
)

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS quanalv-browse
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(FILES packaging/unix/quanalv-browse.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    install(FILES packaging/unix/quanalv-browse.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )

    set(CPACK_PACKAGE_NAME "quanalv-browse")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_VENDOR "Quanalv")
    set(CPACK_PACKAGE_CONTACT "quanalv <quanalv@users.noreply.github.com>")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/quanalv/quanalv-browse")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Lightweight cross-platform Qt 6 web browser")
    set(CPACK_DEBIAN_PACKAGE_SECTION "web")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6t64 | libqt6widgets6, libqt6sql6t64 | libqt6sql6, libqt6sql6-sqlite, libqt6webenginecore6, libqt6webenginewidgets6")
    set(CPACK_GENERATOR "DEB")
    include(CPack)
endif()
