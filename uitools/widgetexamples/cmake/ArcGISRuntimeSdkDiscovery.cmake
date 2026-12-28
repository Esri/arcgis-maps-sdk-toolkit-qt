#-------------------------------------------------
#  Copyright 2026 ESRI
#
#  All rights reserved under the copyright laws of the United States
#  and applicable international laws, treaties, and conventions.
#
#  You may freely redistribute and use this sample code, with or
#  without modification, provided you include the original copyright
#  notice and use restrictions.
#
#  See the Sample code usage restrictions document for further information.
#-------------------------------------------------

if(NOT DEFINED ARCGIS_RUNTIME_VERSION OR "${ARCGIS_RUNTIME_VERSION}" STREQUAL "")
  message(FATAL_ERROR
    "ARCGIS_RUNTIME_VERSION must be set to the SDK version before including this file.")
endif()

# Discover the installed SDK root before config-mode find_package().
if(NOT ArcGISRuntime_DIR AND NOT ArcGISRuntime_ROOT)
  if(DEFINED ENV{ArcGISRuntime_ROOT} AND NOT "$ENV{ArcGISRuntime_ROOT}" STREQUAL "")
    set(_arcgis_explicit_environment_root TRUE)
  endif()

  set(_arcgis_config_already_in_prefix FALSE)
  set(_arcgis_prefixes ${CMAKE_PREFIX_PATH})
  if(DEFINED ENV{CMAKE_PREFIX_PATH} AND NOT "$ENV{CMAKE_PREFIX_PATH}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{CMAKE_PREFIX_PATH}" _arcgis_environment_prefixes)
    list(APPEND _arcgis_prefixes ${_arcgis_environment_prefixes})
  endif()
  foreach(_prefix IN LISTS _arcgis_prefixes)
    if(EXISTS "${_prefix}/lib/cmake/ArcGISRuntime/ArcGISRuntimeConfig.cmake")
      set(_arcgis_config_already_in_prefix TRUE)
      break()
    endif()
  endforeach()

  if(NOT _arcgis_explicit_environment_root AND NOT _arcgis_config_already_in_prefix)
    if(ArcGISRuntime_INSTALL_DIR)
      set(ArcGISRuntime_ROOT "${ArcGISRuntime_INSTALL_DIR}")
    elseif(DEFINED ENV{ArcGISRuntimeInstall} AND NOT "$ENV{ArcGISRuntimeInstall}" STREQUAL "")
      set(ArcGISRuntime_ROOT "$ENV{ArcGISRuntimeInstall}")
    else()
      if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
        set(_arcgis_ini_dir "$ENV{ALLUSERSPROFILE}/EsriRuntimeQt")
      else()
        set(_arcgis_ini_dir "$ENV{HOME}/.config/EsriRuntimeQt")
      endif()
      set(_arcgis_ini_path
        "${_arcgis_ini_dir}/ArcGIS Runtime SDK for Qt ${ARCGIS_RUNTIME_VERSION}.ini")
      if(EXISTS "${_arcgis_ini_path}")
        file(STRINGS "${_arcgis_ini_path}" _arcgis_install_lines REGEX "^InstallDir=")
        list(LENGTH _arcgis_install_lines _arcgis_install_count)
        if(NOT _arcgis_install_count EQUAL 1 OR
            NOT _arcgis_install_lines MATCHES [[^InstallDir="([^"]+)"$]])
          message(FATAL_ERROR
            "Invalid ArcGIS Maps SDK install location in '${_arcgis_ini_path}'. Run the SDK configure script and clear the CMake cache.")
        endif()
        set(ArcGISRuntime_ROOT "${CMAKE_MATCH_1}")
      endif()
    endif()
  endif()
endif()
