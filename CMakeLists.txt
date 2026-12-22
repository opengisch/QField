#############################################################
# CMake settings
cmake_minimum_required(VERSION 3.19)

set(VCPKG_TAG 54b1f76973ca73e8b31297734f19bb90ae58374a)

set(QML_IMPORT_PATH ${CMAKE_BINARY_DIR}/qml CACHE PATH "QML import path for Qt Creator to detect custom modules properly")

set(CMAKE_COLOR_MAKEFILE ON)
set(APP_NAME "QField" CACHE STRING "Application Name")
set(APP_ICON "qfield_logo" CACHE STRING "Application Icon (must exist as images/icons/{APP_ICON}.svg and platform/android/res/drawable/{APP_ICON}_vector.xml)")
set(APP_ICON_PATH "" CACHE PATH "Path to custom icon assets. Structure: {APP_ICON}.svg at root, android/drawable-*/{APP_ICON}.png, android/drawable/{APP_ICON}_vector.xml")
set(APP_THEME_PATH "" CACHE PATH "Path to a custom theme.json file. When set, the Theme engine will load colours from this file instead of the built-in default. Structure must match resources/theme/theme.json.")
set(APK_VERSION_CODE "1" CACHE STRING "Apk Version Code (Example: 1)")
set(APP_VERSION "0" CACHE STRING "Application Version (Example: v1.0.0)")
set(APP_VERSION_STR "local - dev" CACHE STRING "Application Version Name (Example: 1.0.0 - Homerun)")
set(APP_PACKAGE_NAME "qfield" CACHE STRING "Package name suffix. E.g. qfield --> ch.opengis.qfield")
set(APP_BUNDLED_PLUGINS "" CACHE STRING "Application bundled plugins path")

string(REGEX REPLACE "v" "" CLEAN_APP_VERSION "${APP_VERSION}")

set(CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake ${CMAKE_MODULE_PATH})

# Which layers to build. Turning WITH_APP off leaves only libraries, so QField
# can be embedded into another application: the app, the Android service, the
# tests, the launcher icons, the resource `deploy` target and the packaging
# rules are all skipped. WITH_GUI and WITH_3D follow WITH_APP by default, so an
# embedder opts into them explicitly and pays for Qt Quick 3D only on request.
set(WITH_APP ON CACHE BOOL "Build the QField application")
set(WITH_CORE ON CACHE BOOL "Build the qfield_core library")
set(WITH_GUI ${WITH_APP} CACHE BOOL "Build the qfield_gui library and the org.qfield.gui QML module")
set(WITH_3D ${WITH_APP} CACHE BOOL "Build the qfield_3d library and the org.qfield.3d QML module")
set(WITH_VALHALLA OFF CACHE BOOL "Build with the valhalla routing engine")
set(WITH_QTQUICKAUTOFILL ON CACHE BOOL "Enable Qt Quick password autofill")

# Select the matching manifest feature before the vcpkg toolchain runs.
if(WITH_QTQUICKAUTOFILL)
  list(APPEND VCPKG_MANIFEST_FEATURES qtquickautofill)
  list(REMOVE_DUPLICATES VCPKG_MANIFEST_FEATURES)
else()
  set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES ON)
  list(REMOVE_ITEM VCPKG_MANIFEST_FEATURES qtquickautofill)
endif()

if(NOT WITH_CORE AND (WITH_APP OR WITH_GUI OR WITH_3D))
  message(FATAL_ERROR "WITH_APP, WITH_GUI and WITH_3D all require WITH_CORE.")
endif()
if(WITH_APP AND NOT (WITH_GUI AND WITH_3D))
  message(FATAL_ERROR "WITH_APP requires both WITH_GUI and WITH_3D.")
endif()

# When ON, the caller supplies the vcpkg toolchain and installed tree (this is
# the case when QField is built as a vcpkg port), so the bundled vcpkg bootstrap
# must not run and must not override CMAKE_TOOLCHAIN_FILE.
set(WITH_EXTERNAL_VCPKG OFF CACHE BOOL "vcpkg is provided by the caller; skip the bundled vcpkg bootstrap")

# Platform specific fixes (android, macos, ...)
include(Platform)
# Obtain git revision
include(GetGitRevisionDescription)
# The vcpkg toolchain to compile dependencies
if(WITH_EXTERNAL_VCPKG)
  # Dependencies still come from vcpkg, so WITH_VCPKG must stay on: FindQGIS
  # keys the qgis-cmake-wrapper include off it, and without that wrapper
  # QGIS::Core carries none of its static dependencies.
  set(WITH_VCPKG ON CACHE BOOL "Use the vcpkg submodule for dependency management." FORCE)
  # VcpkgToolchain is also where find_package(Git) happens, and
  # GetGitRevisionDescription needs GIT_EXECUTABLE below.
  find_package(Git REQUIRED)
else()
  include(VcpkgToolchain)
endif()
# The default installation paths
include(GNUInstallDirs)

project(${APP_NAME}
  VERSION ${CLEAN_APP_VERSION}
)

if(CMAKE_GENERATOR STREQUAL "Xcode" AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "")
  set(CMAKE_XCODE_ATTRIBUTE_TVOS_DEPLOYMENT_TARGET "")
  set(CMAKE_XCODE_ATTRIBUTE_WATCHOS_DEPLOYMENT_TARGET "")
  set(CMAKE_XCODE_ATTRIBUTE_XROS_DEPLOYMENT_TARGET "")
  set(CMAKE_XCODE_ATTRIBUTE_DRIVERKIT_DEPLOYMENT_TARGET "")
endif()

if(DEFINED QFIELD_EMSCRIPTEN_PKG_CONFIG_LIBDIR)
  set(ENV{PKG_CONFIG_LIBDIR} "${QFIELD_EMSCRIPTEN_PKG_CONFIG_LIBDIR}")
endif()

GET_GIT_HEAD_REVISION(GIT_REFSPEC GIT_REV)

message(STATUS "Building for git rev ${GIT_REV}")

set(DEFAULT_BIN_SUBDIR     bin)
set(DEFAULT_CGIBIN_SUBDIR  bin)
set(DEFAULT_LIB_SUBDIR     lib${LIB_SUFFIX})
set(DEFAULT_INCLUDE_SUBDIR include/qfield)

set(QFIELD_BIN_SUBDIR     ${DEFAULT_BIN_SUBDIR}     CACHE STRING "Subdirectory where executables will be installed")
set(QFIELD_LIB_SUBDIR     ${DEFAULT_LIB_SUBDIR}     CACHE STRING "Subdirectory where libraries will be installed")
set(QFIELD_INCLUDE_SUBDIR ${DEFAULT_INCLUDE_SUBDIR} CACHE STRING "Subdirectory where header files will be installed")

set(RELATIVE_PREFIX_PATH ${WITH_VCPKG} CACHE BOOL "Use a prefix path relative to the application itself rather than hard coding the path while compiling")
if(RELATIVE_PREFIX_PATH)
  add_definitions(-DRELATIVE_PREFIX_PATH)
endif()

mark_as_advanced (QFIELD_INCLUDE_SUBDIR QFIELD_BIN_SUBDIR QFIELD_LIB_SUBDIR)
set(QFIELD_BIN_DIR ${QFIELD_BIN_SUBDIR})
set(QFIELD_LIB_DIR ${QFIELD_LIB_SUBDIR})
set(QFIELD_INCLUDE_DIR ${QFIELD_INCLUDE_SUBDIR})
set(QT_ANDROID_APPLICATION_BINARY "qfield")

# set the default locations where the targets (executables, libraries) will land when compiled
# this is to allow running QField directly from the build directory.
if (ANDROID)
  set(QFIELD_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/android-build)
else()
  set(QFIELD_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/output)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${QFIELD_OUTPUT_DIRECTORY}/${QFIELD_BIN_SUBDIR}/$<0:>)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${QFIELD_OUTPUT_DIRECTORY}/${QFIELD_LIB_SUBDIR}/$<0:>)
if(EMSCRIPTEN)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${QFIELD_OUTPUT_DIRECTORY}/${QFIELD_BIN_SUBDIR})
endif()

set(WITH_CCACHE OFF CACHE BOOL "Build with ccache")
if(WITH_CCACHE)
  include(ccache)
endif()

set(WITH_BLUETOOTH ON CACHE BOOL "Enable bluetooth support")
set(WITH_SERIALPORT ON CACHE BOOL "Enable serial port support")
set(WITH_NFC ON CACHE BOOL "Enable NFC support")
set(WITH_TEXTTOSPEECH ON CACHE BOOL "Enabled text to speech support")

if(EMSCRIPTEN)
  foreach(_qfield_option WITH_BLUETOOTH WITH_SERIALPORT WITH_NFC WITH_TEXTTOSPEECH)
    if(${_qfield_option})
      message(FATAL_ERROR "${_qfield_option} is not available on WebAssembly.")
    endif()
  endforeach()
endif()

set(SENTRY_DSN "" CACHE STRING "The sentry dsn for logging purpose. If not set, sentry will be disabled")
set(SENTRY_ENV "" CACHE STRING "The sentry environment for logging purpose.")
mark_as_advanced(SENTRY_DSN SENTRY_ENV)
if(SENTRY_DSN)
  set(WITH_SENTRY 1)
else()
  set(WITH_SENTRY 0)
endif()

set(WITH_SAMPLE_PROJECTS
    ON
    CACHE BOOL "Enable sample projects")

if (WITH_SAMPLE_PROJECTS AND WITH_APP)
  install(DIRECTORY ${CMAKE_SOURCE_DIR}/resources/sample_projects DESTINATION ${CMAKE_INSTALL_DATADIR}/qfield)
endif()

if (APP_BUNDLED_PLUGINS)
  file(MAKE_DIRECTORY ${CMAKE_INSTALL_DATADIR}/qfield/plugins)
  install(DIRECTORY APP_BUNDLED_PLUGINS DESTINATION ${CMAKE_INSTALL_DATADIR}/qfield/plugins)
endif()

if (CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES RelWithDebInfo)
  message (STATUS "QField debug output enabled")
  set(QFIELDDEBUG TRUE)
else()
  set(QFIELDDEBUG FALSE)
endif()

set(QT_MIN_VERSION 6.6.0)

if (ANDROID)
  if(VCPKG_TARGET_TRIPLET STREQUAL "arm-android" OR VCPKG_TARGET_TRIPLET STREQUAL "arm-neon-android")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC -fstack-protector-strong -lunwind -Wl,--exclude-libs=libunwind.a")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -fstack-protector-strong -lunwind -Wl,--exclude-libs=libunwind.a")
  else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fPIC -fstack-protector-strong")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -fstack-protector-strong")
  endif()

  link_libraries("-ljnigraphics")

  # Make sure the generator for android_deployment_settings.json can figure out the architecture
  list(APPEND CMAKE_FIND_ROOT_PATH /)

  set(ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_BINARY_DIR}/android-template)

  if (WITH_APP)
    set(DST_DIR "${ANDROID_PACKAGE_SOURCE_DIR}/res/drawable")
    file(MAKE_DIRECTORY "${DST_DIR}")

    if(APP_ICON_PATH AND EXISTS "${APP_ICON_PATH}/android/drawable/launcher_${APP_ICON}.xml")
      message(STATUS "Using custom icon: ${APP_ICON_PATH}/android/drawable/launcher_${APP_ICON}.xml")
      file(COPY "${APP_ICON_PATH}/android/drawable/launcher_${APP_ICON}_background.xml" DESTINATION "${DST_DIR}")
      file(COPY "${APP_ICON_PATH}/android/drawable/launcher_${APP_ICON}_foreground.xml" DESTINATION "${DST_DIR}")
      file(COPY "${APP_ICON_PATH}/android/drawable/launcher_${APP_ICON}_monochrome.xml" DESTINATION "${DST_DIR}")
    else()
      message(STATUS "Using default icon: ${APP_ICON}.xml")
      file(COPY "${CMAKE_SOURCE_DIR}/platform/android/res/drawable/launcher_${APP_ICON}.xml" DESTINATION "${DST_DIR}")
      file(COPY "${CMAKE_SOURCE_DIR}/platform/android/res/drawable/launcher_${APP_ICON}_background.xml" DESTINATION "${DST_DIR}")
      file(COPY "${CMAKE_SOURCE_DIR}/platform/android/res/drawable/launcher_${APP_ICON}_foreground.xml" DESTINATION "${DST_DIR}")
      file(COPY "${CMAKE_SOURCE_DIR}/platform/android/res/drawable/launcher_${APP_ICON}_monochrome.xml" DESTINATION "${DST_DIR}")
    endif()

    if(APP_ICON_PATH AND EXISTS "${APP_ICON_PATH}/android/drawable/${APP_ICON}_vector.xml")
      message(STATUS "Using custom vector drawable: ${APP_ICON_PATH}/android/drawable/${APP_ICON}_vector.xml")
      file(COPY "${APP_ICON_PATH}/android/drawable/${APP_ICON}_vector.xml" DESTINATION "${DST_DIR}")
    else()
      message(STATUS "Using default vector drawable: ${APP_ICON}_vector.xml")
      file(COPY "${CMAKE_SOURCE_DIR}/platform/android/res/drawable/${APP_ICON}_vector.xml" DESTINATION "${DST_DIR}")
    endif()
  endif()

endif()

if(WITH_CORE)
  find_package(Qt6 COMPONENTS Concurrent Core Qml Gui Xml Positioning Widgets Network Quick Svg Sql Sensors Multimedia RemoteObjects WebSockets REQUIRED)

  if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    find_package(Qt6 COMPONENTS PrintSupport REQUIRED)
  endif()

  find_package(QGIS COMPONENTS Core Analysis REQUIRED)
  find_package(PROJ REQUIRED)
  find_package(GDAL REQUIRED)
  find_package(Qca REQUIRED)
  find_package(LibZip REQUIRED)
endif()

if(WITH_GUI)
  find_package(Qt6 COMPONENTS WebView REQUIRED)
endif()

if(WITH_3D)
  find_package(Qt6 COMPONENTS Quick3D REQUIRED)
endif()

if(WITH_VALHALLA)
  find_package(Valhalla REQUIRED)
endif()

if(ANDROID)
  # Qt by default assumes that cmake files live in `lib/cmake`. Point to `share` instead.
  # See https://github.com/qt/qtbase/blob/39290c508e2c7fa816c6f79b3eb284adc0cad3c0/src/corelib/Qt6AndroidMacros.cmake#L1016C16-L1026
  get_filename_component(QT_ANDROID_PATH_CMAKE_DIR_${ANDROID_ABI} "${Qt6_DIR}/.." ABSOLUTE)
  message(STATUS "QT_ANDROID_PATH_CMAKE_DIR_${ANDROID_ABI}: ${QT_ANDROID_PATH_CMAKE_DIR_${ANDROID_ABI}}")
elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS" OR EMSCRIPTEN)
  # A caller may already know where the host tools are and pass QT_HOST_PATH in.
  # Deriving it unconditionally would overwrite that with
  # "${VCPKG_INSTALLED_DIR}/" whenever VCPKG_HOST_TRIPLET is not set, and
  # Qt6Config would then fail to find the host Qt.
  if(NOT QT_HOST_PATH)
    set(QT_HOST_PATH "${VCPKG_INSTALLED_DIR}/${VCPKG_HOST_TRIPLET}")
  endif()
  set(QT_HOST_PATH_CMAKE_DIR "${QT_HOST_PATH}/share")
  message(STATUS "QT_HOST_PATH: ${QT_HOST_PATH}")
endif()

set(ENABLE_TESTS CACHE BOOL "Enable tests")
set(WITH_UNITTESTS TRUE CACHE BOOL "Enable unit tests")
set(WITH_SPIX FALSE CACHE BOOL "Compile with Spix for testing")

if(MSVC)
  add_definitions(-D_USE_MATH_DEFINES)
  add_definitions(-DNOMINMAX)
  add_definitions(-D_CRT_NONSTDC_NO_DEPRECATE)

  # Generate pdb files
  add_compile_options("$<$<NOT:$<CONFIG:Debug>>:/Zi>")
  add_link_options("$<$<NOT:$<CONFIG:Debug>>:/DEBUG>")
  add_link_options("$<$<NOT:$<CONFIG:Debug>>:/OPT:REF>")
  add_link_options("$<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>")
elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
  set(CMAKE_XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(SHARE_DIR "${CMAKE_BINARY_DIR}/output/bin/qfield.app/Contents/share")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
  set(SHARE_DIR "${ANDROID_PACKAGE_SOURCE_DIR}/assets")
else()
  set(SHARE_DIR "${CMAKE_BINARY_DIR}/output/share")
endif()
file(MAKE_DIRECTORY "${SHARE_DIR}")

if(WITH_SENTRY)
  add_subdirectory(src/sentry)
else()
  add_library(qfield_sentry INTERFACE)
  install(TARGETS qfield_sentry EXPORT qfield-targets)
endif()

if (WITH_SPIX)
  find_package(Spix REQUIRED)
endif ()

# Keep the generated QML modules together so tests and Qt Creator find them.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)

if (WITH_CORE)
  add_subdirectory(src/core)
endif()
if (WITH_3D)
  add_subdirectory(src/3d)
endif()
if (WITH_GUI)
  if(WITH_QTQUICKAUTOFILL)
    find_package(QtQuickAutofill CONFIG REQUIRED)
    add_library(QtQuickAutofillplugin ALIAS QtQuickAutofill::QtQuickAutofillplugin)
  else()
    add_subdirectory(src/autofill)
    set(QtQuickAutofill_QML_IMPORT_PATH "${QT_QML_OUTPUT_DIRECTORY}")
  endif()
  add_subdirectory(src/gui)
endif()
if (WITH_APP)
  if (ANDROID)
    add_subdirectory(src/service)
  endif()
  add_subdirectory(src/app)
endif()

#############################################################
# Export the libraries so QField can be consumed from another
# CMake project (find_package(QField CONFIG)).
#
# Not under Xcode: the export needs the QML resource OBJECT libraries
# installed, and Xcode cannot install the objects of OBJECT libraries, so the
# library CMakeLists drop them from the install there and the export would
# fail at generate time with "Objects of target ... referenced but is not one
# of the allowed target types".

if(WITH_CORE AND NOT CMAKE_GENERATOR STREQUAL "Xcode")
  set(QFIELD_EXPORTED_QT_COMPONENTS
      Core CorePrivate Gui GuiPrivate Xml Positioning Widgets Network Qml Quick
      Svg Sensors Sql Concurrent Multimedia WebSockets RemoteObjects)
  if(WITH_BLUETOOTH)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS Bluetooth)
  endif()
  if(WITH_SERIALPORT)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS SerialPort)
  endif()
  if(WITH_NFC)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS Nfc)
  endif()
  if(WITH_TEXTTOSPEECH)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS TextToSpeech)
  endif()
  if(WITH_GUI)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS WebView)
  endif()
  if(WITH_3D)
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS Quick3D)
  endif()
  if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    list(APPEND QFIELD_EXPORTED_QT_COMPONENTS PrintSupport)
  endif()
  string(REPLACE ";" " " QFIELD_EXPORTED_QT_COMPONENTS "${QFIELD_EXPORTED_QT_COMPONENTS}")

  install(
    EXPORT qfield-targets
    FILE qfield-targets.cmake
    NAMESPACE QField::
    DESTINATION share/qfield)

  include(CMakePackageConfigHelpers)
  configure_package_config_file(
    ${CMAKE_SOURCE_DIR}/cmake/qfield-config.cmake.in
    ${CMAKE_BINARY_DIR}/cmake/qfield-config.cmake
    INSTALL_DESTINATION share/qfield)
  install(FILES ${CMAKE_BINARY_DIR}/cmake/qfield-config.cmake
          DESTINATION share/qfield)

  # The find modules the config file depends on.
  install(
    FILES ${CMAKE_SOURCE_DIR}/cmake/FindQGIS.cmake
          ${CMAKE_SOURCE_DIR}/cmake/qgis-cmake-wrapper.cmake
          ${CMAKE_SOURCE_DIR}/cmake/FindPROJ.cmake
          ${CMAKE_SOURCE_DIR}/cmake/FindQca.cmake
          ${CMAKE_SOURCE_DIR}/cmake/FindSQLite3.cmake
          ${CMAKE_SOURCE_DIR}/cmake/Findsentry.cmake
    DESTINATION share/qfield/cmake)
endif()

if (ENABLE_TESTS AND WITH_APP)
  set (TEST_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/test/testdata")

  find_package(Qt6 COMPONENTS Test QuickTest)
  enable_testing()
  add_subdirectory(test)
endif()

# Runtime resources (proj/gdal/qgis data, CA bundle) are only staged for the
# application; an embedding host stages them from its own vcpkg tree.
if(WITH_VCPKG AND WITH_APP)
  # Copy files from the install dir to where it
  # will be bundled
  add_custom_target(deploy)

  function(copy_resource source target)
    add_custom_command(TARGET deploy
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory "${SHARE_DIR}/${target}"
      COMMAND ${CMAKE_COMMAND} -E copy_directory "${source}" "${SHARE_DIR}/${target}"
    )
  endfunction()

  set(VCPKG_BASE_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
  if(MSVC)
    set(QGIS_PLUGIN_DIR "${VCPKG_BASE_DIR}/tools/qgis/plugins")
    file(GLOB PROVIDER_LIBS
      "${QGIS_PLUGIN_DIR}/*provider*.dll"
    )
    file(GLOB AUTHMETHODS_LIBS
      "${QGIS_PLUGIN_DIR}/*authmethod*.dll"
    )
    # From QGIS CMakeLists.txt
    set(QGIS_PLUGIN_INSTALL_PREFIX "plugins")
  else()
    set(QGIS_PLUGIN_DIR "${VCPKG_BASE_DIR}/lib/qgis/plugins")
    file(GLOB PROVIDER_LIBS
      "${QGIS_PLUGIN_DIR}/*provider*.so"
    )
    file(GLOB AUTHMETHODS_LIBS
      "${QGIS_PLUGIN_DIR}/*authmethod*.so"
    )
    # From QGIS CMakeLists.txt
    set(QGIS_PLUGIN_INSTALL_PREFIX "lib${LIB_SUFFIX}/qgis/plugins")
  endif()
  add_custom_command(TARGET deploy
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/output/bin/qgis/plugins"
  )
  foreach(LIB ${PROVIDER_LIBS})
    add_custom_command(TARGET deploy
                       POST_BUILD
                       COMMAND ${CMAKE_COMMAND} -E copy_if_different "${LIB}" "${CMAKE_BINARY_DIR}/output/bin/qgis/plugins"
    )
    install(FILES "${LIB}" DESTINATION "${QGIS_PLUGIN_INSTALL_PREFIX}")
  endforeach()
  foreach(LIB ${AUTHMETHODS_LIBS})
    add_custom_command(TARGET deploy
                       POST_BUILD
                       COMMAND ${CMAKE_COMMAND} -E copy_if_different "${LIB}" "${CMAKE_BINARY_DIR}/output/bin/qgis/plugins"
    )
  endforeach()

  # This is needed for gdal to successfully access remote datasets through encrypted connections
  file(DOWNLOAD https://curl.se/ca/cacert.pem "${CMAKE_BINARY_DIR}/cacert.pem" TLS_VERIFY ON STATUS DOWNLOAD_STATUS)
  list(GET DOWNLOAD_STATUS 0 STATUS_CODE)
  list(GET DOWNLOAD_STATUS 1 ERROR_MESSAGE)
  if(NOT ${STATUS_CODE} EQUAL 0)
      message(FATAL_ERROR "Error occurred during download: ${ERROR_MESSAGE}")
  endif()

  add_custom_command(TARGET deploy
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_BINARY_DIR}/cacert.pem" "${SHARE_DIR}/cacert.pem"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SHARE_DIR}/qgis/resources"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SHARE_DIR}/qgis/svg"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${VCPKG_BASE_DIR}/share/qgis/resources" "${SHARE_DIR}/qgis/resources"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${VCPKG_BASE_DIR}/share/qgis/svg" "${SHARE_DIR}/qgis/svg"
    COMMAND ${CMAKE_COMMAND} -E rm -R -- "${SHARE_DIR}/qgis/resources/cpt-city-qgis-min"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/contributors.json"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/contributors.qml"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/contributors_map.qml"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/qgis-hackfests.json"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/qgis-hackfests.qml"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/README_world_map.md"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/user_groups.qml"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/user_groups_data.json"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/world_map.gpkg"
    COMMAND ${CMAKE_COMMAND} -E rm -- "${SHARE_DIR}/qgis/resources/data/world_map_generalize.model3"
  )

  set(PROJ_DATA_PATH "${VCPKG_BASE_DIR}/share/proj")

  if(NOT EXISTS "${PROJ_DATA_PATH}/proj.db")
    message(FATAL_ERROR "proj.db not found at ${PROJ_DATA_PATH}/proj.db")
  endif()

  copy_resource("${PROJ_DATA_PATH}" "proj")
  copy_resource("${VCPKG_BASE_DIR}/share/gdal" "gdal")

  if (WITH_SAMPLE_PROJECTS)
    copy_resource("${CMAKE_SOURCE_DIR}/resources/sample_projects" "qfield/sample_projects")
  endif()

  if (APP_BUNDLED_PLUGINS)
    copy_resource("${APP_BUNDLED_PLUGINS}" "qfield/plugins")
  endif()

  install(DIRECTORY "${VCPKG_BASE_DIR}/share/qgis/resources/" DESTINATION "${CMAKE_INSTALL_DATADIR}/qgis/resources")
  install(DIRECTORY "${VCPKG_BASE_DIR}/share/qgis/svg/" DESTINATION "${CMAKE_INSTALL_DATADIR}/qgis/svg")
  install(DIRECTORY "${PROJ_DATA_PATH}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/proj/")
  install(DIRECTORY "${VCPKG_BASE_DIR}/share/gdal/" DESTINATION "${CMAKE_INSTALL_DATADIR}/gdal")
  install(FILES "${CMAKE_BINARY_DIR}/cacert.pem" DESTINATION ${CMAKE_INSTALL_DATADIR}/)

  add_dependencies(qfield deploy)
endif()

if(${CMAKE_SYSTEM_NAME} STREQUAL "Linux" AND WITH_APP)
  install(FILES ${CMAKE_SOURCE_DIR}/images/icons/qfield_logo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps RENAME qfield.svg)
  install(FILES ${CMAKE_SOURCE_DIR}/platform/linux/qfield.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/qfield)
  install(FILES ${CMAKE_SOURCE_DIR}/platform/linux/qfield.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
endif()

if(WITH_APP)
  include(Package)
  if(ANDROID AND WITH_QTQUICKAUTOFILL)
    file(COPY "${QtQuickAutofill_ANDROID_JAVA_DIR}/"
         DESTINATION "${ANDROID_PACKAGE_SOURCE_DIR}/src")
  endif()
endif()
