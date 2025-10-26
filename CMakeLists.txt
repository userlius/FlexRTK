cmake_minimum_required(VERSION 3.5)

project(FlexRTK VERSION 0.1 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 添加UI文件搜索路径
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/ui)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加RTK DLL路径
set(RTK_DLL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/dll)
# 修改库文件名称以匹配实际文件名
set(RTK_DLL_FILE ${RTK_DLL_DIR}/rtk_dll.dll)

# 设置源代码目录路径
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src_qt)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Charts PrintSupport Pdf REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Charts PrintSupport Pdf REQUIRED)

# Windows资源文件，用于设置应用程序图标
if(WIN32)
    set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc.in"
        "${APP_ICON_RESOURCE_WINDOWS}"
    )
endif()

# 添加资源文件
set(RESOURCE_FILES
    resources/resources.qrc
)
# UI文件
set(UI_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/mainwindow.ui
)
# 报告生成器源文件
set(REPORT_SOURCES
    ${SRC_DIR}/reportgenerator.cpp
    ${SRC_DIR}/reportgenerator.h
    ${SRC_DIR}/reportgenerator_charts.cpp
    ${SRC_DIR}/reportgenerator_maps.cpp
    ${SRC_DIR}/reportgenerator_utils.cpp
    ${SRC_DIR}/reportconfigdialog.cpp
    ${SRC_DIR}/reportconfigdialog.h
)

# 基准站配置源文件
set(BASESTATION_CONFIG_SOURCES
    ${SRC_DIR}/basestationconfigdialog.cpp
    ${SRC_DIR}/basestationconfigdialog.h
)

# 主要QT源文件
set(QT_SOURCES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/mainwindow.cpp
    ${SRC_DIR}/mainwindow.h
    ${SRC_DIR}/mapwidget.cpp
    ${SRC_DIR}/mapwidget.h
    ${SRC_DIR}/resultstatistics.cpp
    ${SRC_DIR}/resultstatistics.h
)

set(PROJECT_SOURCES
    ${QT_SOURCES}
    ${UI_FILES}
    src/rtk_dll_interface.h
    ${RESOURCE_FILES}
    ${REPORT_SOURCES}
    ${BASESTATION_CONFIG_SOURCES}
)

if(WIN32)
    list(APPEND PROJECT_SOURCES ${APP_ICON_RESOURCE_WINDOWS})
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(FlexRTK
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        resources/icons/flexrtk.ico resources/icons/flexrtk.png
        resources/icons/celiang.png resources/icons/dinbwei.png resources/icons/flexrtk.ico resources/icons/flexrtk.png resources/icons/guanyu.png resources/icons/guiji.png resources/icons/jieguo.png resources/icons/kaishichuli.png resources/icons/openwenjian.png resources/icons/Pdf.png resources/icons/peizhijihe.png resources/icons/post.png resources/icons/save.png resources/icons/shujudaochu.png resources/icons/tingzhi.png resources/icons/全屏.png resources/icons/放大.png resources/icons/缩小.png resources/resources.qrc
        resources/icons/flexrtk.ico
        resources/icons/flexrtk.ico resources/icons/flexrtk.png resources/icons/flexrtk_heng.png resources/icons/flexrtkk.png resources/icons/flexrtkk11.png
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET RTK APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(FlexRTK SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(FlexRTK
            ${PROJECT_SOURCES}
        )
    endif()
endif()

# 添加包含目录
target_include_directories(FlexRTK PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
    ${SRC_DIR}
    ${RTK_DLL_DIR}
)

# 链接Qt库和其他依赖
target_link_libraries(FlexRTK PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Charts
    Qt${QT_VERSION_MAJOR}::PrintSupport
    Qt${QT_VERSION_MAJOR}::Pdf
)

# 添加自定义命令，在构建后复制DLL文件到输出目录
add_custom_command(TARGET FlexRTK POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${RTK_DLL_FILE}
    $<TARGET_FILE_DIR:FlexRTK>
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.Flex.rtk)
endif()
set_target_properties(FlexRTK PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS FlexRTK
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(FlexRTK)
endif()
