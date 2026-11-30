cmake_minimum_required(VERSION 3.21)
project(hemoview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set(HEMOVIEW_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# 默认链接本机的 MinGW 版 OpenCV；没有 OpenCV 时用 -DHEMOVIEW_WITH_OPENCV=OFF 退回 Qt 解码。
option(HEMOVIEW_WITH_OPENCV "Link a MinGW-compatible OpenCV (core/imgproc/imgcodecs)" ON)

# 本机 OpenCV 包布局：D:/libs/opencv-mingw 下是 OpenCVConfig.cmake，
# 静态库在 x64/mingw/staticlib。没有 -DOpenCV_DIR 时自动猜。
if(HEMOVIEW_WITH_OPENCV AND NOT DEFINED OpenCV_DIR)
  if(EXISTS "D:/libs/opencv-mingw/OpenCVConfig.cmake")
    set(OpenCV_DIR "D:/libs/opencv-mingw" CACHE PATH "OpenCV 配置目录")
  endif()
endif()

if(HEMOVIEW_WITH_OPENCV AND NOT OpenCV_STATIC)
  if(EXISTS "D:/libs/opencv-mingw/x64/mingw/staticlib/OpenCVConfig.cmake")
    set(OpenCV_STATIC ON CACHE BOOL "OpenCV 只有静态库时必须打开")
  endif()
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# 离屏测试（overlay / ui）要 qoffscreen 插件：windeployqt 只拷 qwindows，
# 而且部署后 Qt6Core.dll 落在 build/ 里、Qt 的插件根会变成 build/plugins。
# 在配置阶段补一份到 build/platforms；找不到就跳过（CI 里 Qt 没被搬走，Qt 自己找得到）。
if(WIN32)
  get_target_property(_hv_qt_core Qt6::Core IMPORTED_LOCATION)
  if(NOT _hv_qt_core)
    get_target_property(_hv_qt_core Qt6::Core IMPORTED_LOCATION_RELEASE)
  endif()
  if(_hv_qt_core)
    get_filename_component(_hv_qt_bin "${_hv_qt_core}" DIRECTORY)
    foreach(_dir
        "${_hv_qt_bin}/../plugins/platforms"
        "${_hv_qt_bin}/../qt6/plugins/platforms"
        "${_hv_qt_bin}/../share/qt6/plugins/platforms")
      if(EXISTS "${_dir}/qoffscreen.dll")
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/platforms")
        file(COPY "${_dir}/qoffscreen.dll" DESTINATION "${CMAKE_BINARY_DIR}/platforms")
        message(STATUS "HemoView: qoffscreen.dll <- ${_dir}")
        break()
      endif()
    endforeach()
  endif()
endif()

# 解码层独立成小库：以后写单测/命令行工具可以直接复用。
add_library(hemoview_core STATIC
  src/imaging/image_loader.cpp
)
target_include_directories(hemoview_core PUBLIC src)
target_link_libraries(hemoview_core PUBLIC Qt6::Gui)
target_compile_options(hemoview_core PRIVATE ${HEMOVIEW_WARNINGS})

if(HEMOVIEW_WITH_OPENCV)
  find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)
  # PUBLIC：hemoview / 测试目标都要看到 HEMOVIEW_WITH_OPENCV，才能编到检测分支
  target_compile_definitions(hemoview_core PUBLIC HEMOVIEW_WITH_OPENCV=1)
  target_include_directories(hemoview_core PRIVATE ${OpenCV_INCLUDE_DIRS})
  target_link_libraries(hemoview_core PUBLIC ${OpenCV_LIBS})
  message(STATUS "HemoView: OpenCV ${OpenCV_VERSION} (${OpenCV_DIR})")

  # 细胞检测：目前还没接到界面上，先作为一个库编出来，保证代码可编译、可复用。
  add_library(hemoview_detection STATIC
    src/detection/cell_detector.cpp
  )
  target_include_directories(hemoview_detection PUBLIC src ${OpenCV_INCLUDE_DIRS})
  target_link_libraries(hemoview_detection PUBLIC ${OpenCV_LIBS})
  target_compile_options(hemoview_detection PRIVATE ${HEMOVIEW_WARNINGS})
else()
  message(STATUS "HemoView: OpenCV OFF（用 Qt 解码；需要检测时再打开）")
endif()

add_executable(hemoview
  src/main.cpp
  src/mainwindow.cpp
  src/mainwindow.h
  src/image_view.cpp
  src/image_view.h
)
target_link_libraries(hemoview PRIVATE hemoview_core Qt6::Widgets)
target_compile_options(hemoview PRIVATE ${HEMOVIEW_WARNINGS})

if(HEMOVIEW_WITH_OPENCV)
  target_link_libraries(hemoview PRIVATE hemoview_detection)
endif()

# 让 exe 输出到 build 根目录，windeployqt / run.cmd 都按这个路径找。
set_target_properties(hemoview PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

enable_testing()

add_executable(test_image_loader tests/test_image_loader.cpp)
target_link_libraries(test_image_loader PRIVATE hemoview_core)
target_compile_options(test_image_loader PRIVATE ${HEMOVIEW_WARNINGS})
add_test(NAME image_loader COMMAND test_image_loader)

if(HEMOVIEW_WITH_OPENCV)
  add_executable(test_cell_detector tests/test_cell_detector.cpp)
  target_link_libraries(test_cell_detector PRIVATE hemoview_detection)
  target_compile_options(test_cell_detector PRIVATE ${HEMOVIEW_WARNINGS})
  add_test(NAME cell_detector COMMAND test_cell_detector)

  add_executable(test_gray tests/test_gray.cpp)
  target_link_libraries(test_gray PRIVATE hemoview_detection)
  target_compile_options(test_gray PRIVATE ${HEMOVIEW_WARNINGS})
  add_test(NAME gray COMMAND test_gray)

  # 用真样本冒烟：读不到 samples/ 就跳过
  add_executable(test_sample tests/test_sample.cpp)
  target_link_libraries(test_sample PRIVATE hemoview_detection)
  target_compile_options(test_sample PRIVATE ${HEMOVIEW_WARNINGS})
  add_test(NAME sample COMMAND test_sample WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  # 离屏渲染一张“图上画了检测框”的预览图（build/overlay_preview.png）
  add_executable(test_overlay
    tests/test_overlay.cpp
    src/image_view.cpp
    src/image_view.h
  )
  target_link_libraries(test_overlay PRIVATE hemoview_core hemoview_detection Qt6::Widgets)
  target_compile_options(test_overlay PRIVATE ${HEMOVIEW_WARNINGS})
  add_test(NAME overlay COMMAND test_overlay WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

  # 端到端：主窗口 -> 打开图 -> 点“检测细胞” -> 状态栏/覆盖物
  add_executable(test_ui
    tests/test_ui.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/image_view.cpp
    src/image_view.h
  )
  target_link_libraries(test_ui PRIVATE hemoview_core hemoview_detection Qt6::Widgets)
  target_compile_options(test_ui PRIVATE ${HEMOVIEW_WARNINGS})
  add_test(NAME ui COMMAND test_ui WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()
