cmake_minimum_required(VERSION 3.19)
project(OrderManager LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()

qt_add_executable(OrderManager
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    backend.cpp
    backend.h
    storeselectdialog.h storeselectdialog.cpp storeselectdialog.ui
    admindialog.h admindialog.cpp admindialog.ui
    managedialog.h managedialog.cpp managedialog.ui
    userquerydialog.h userquerydialog.cpp userquerydialog.ui
    app_resource.rc
)

# ================= vcpkg 库的配置 =================

target_include_directories(OrderManager PRIVATE "D:/vcpkg/installed/x64-windows/include")
target_link_directories(OrderManager PRIVATE "D:/vcpkg/installed/x64-windows/lib")

# 链接 Qt 和 xlsxio 依赖的库
target_link_libraries(OrderManager PRIVATE
    Qt6::Core
    Qt6::Widgets
    xlsxio_read
    xlsxio_write
    libexpat
    minizip
    z
)
# ==================================================

install(TARGETS OrderManager
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET OrderManager
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})