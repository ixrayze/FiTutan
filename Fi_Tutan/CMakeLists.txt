cmake_minimum_required(VERSION 3.16)

project(Fi_Tutan VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    Sql
    Network
    Charts
    Multimedia
    MultimediaWidgets
)
set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    loginform.cpp
    loginform.h
    loginform.ui
    registerdialog.cpp
    registerdialog.h
    registerdialog.ui
    clientwindow.cpp
    clientwindow.h
    clientwindow.ui
    addclientdialog.cpp
    addclientdialog.h
    addclientdialog.ui
    clientwindow.cpp
    clientwindow.h
    clientwindow.ui

)

if(6 GREATER_EQUAL 6)
    qt_add_executable(Fi_Tutan
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        loginform.h loginform.cpp loginform.ui
        registerdialog.h registerdialog.cpp registerdialog.ui
        clientwindow.h clientwindow.cpp clientwindow.ui
        addclientdialog.h addclientdialog.cpp addclientdialog.ui

    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET Fi_Tutan APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(Fi_Tutan SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(Fi_Tutan
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(Fi_Tutan PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Charts
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(6 VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Fi_Tutan)
endif()
set_target_properties(Fi_Tutan PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Fi_Tutan
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Fi_Tutan)
endif()
