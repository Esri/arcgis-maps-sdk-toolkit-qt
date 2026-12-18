cmake_minimum_required(VERSION 3.16)

project(WidgetUitoolsExamples LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE AND NOT "${CMAKE_OSX_DEPLOYMENT_TARGET}" STREQUAL "" AND
   CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS "15.0")
  message(FATAL_ERROR
    "This version of the ArcGIS Maps SDK for Qt requires macOS 15.0 or newer.")
endif()

find_package(Qt6 6.8.9 REQUIRED COMPONENTS
  Core
  Gui
  OpenGLWidgets
  Svg
  WebEngineWidgets
  Widgets
  Graphs
  NetworkAuth)
qt_standard_project_setup()

set(ARCGIS_RUNTIME_VERSION "300.3.0")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ArcGISRuntimeSdkDiscovery.cmake")
find_package(ArcGISRuntime ${ARCGIS_RUNTIME_VERSION} CONFIG REQUIRED COMPONENTS Cpp)

qt_add_executable(${PROJECT_NAME}
  main.cpp
  BasemapGalleryDemo.cpp
  BasemapGalleryDemo.h
  BookmarksViewDemo.cpp
  BookmarksViewDemo.h
  CoordinateConversionDemo.cpp
  CoordinateConversionDemo.h
  FloorFilterDemo.cpp
  FloorFilterDemo.h
  NorthArrowDemo.cpp
  NorthArrowDemo.h
  OverviewMapDemo.cpp
  OverviewMapDemo.h
  WidgetUitoolsExamples.cpp
  WidgetUitoolsExamples.h)

arcgis_runtime_deploy(${PROJECT_NAME})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../toolkitwidgets" toolkitwidgets)

target_link_libraries(${PROJECT_NAME} PRIVATE
  ArcGISRuntime::Cpp
  Qt6::Core
  Qt6::OpenGLWidgets
  Qt6::Widgets
  libtoolkitwidgets)

if(APPLE)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    "-framework QuartzCore"
    "-framework Metal")
endif()
