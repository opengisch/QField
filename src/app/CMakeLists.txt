find_package(Qt6QuickCompiler QUIET)

include(FetchContent)
FetchContent_Declare(
  qtquickautofill
  GIT_REPOSITORY https://github.com/DeiVadder/QtQuickAutofill.git
  GIT_TAG 03e27a0e9936bfa1b16220e9bc4370247a8977b1)

function(add_qtquickautofill)
  set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
  FetchContent_MakeAvailable(qtquickautofill)
endfunction()
add_qtquickautofill()
FetchContent_GetProperties(qtquickautofill)
set(QFIELD_QTQUICKAUTOFILL_SOURCE_DIR "${qtquickautofill_SOURCE_DIR}" PARENT_SCOPE)

if(MSVC)
  configure_file("${CMAKE_SOURCE_DIR}/platform/windows/appicon.rc.in"
                 "${CMAKE_CURRENT_BINARY_DIR}/appicon.rc")
  set(ICON_SRC "${CMAKE_CURRENT_BINARY_DIR}/appicon.rc")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(qfield_ICON ${CMAKE_SOURCE_DIR}/platform/macos/qfield_logo.icns)
  set_source_files_properties(${qfield_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION
                                                        "Resources")
  list(APPEND RESOURCES ${qfield_ICON})
endif()

# lrelease .ts files
find_package(Qt6 COMPONENTS LinguistTools)

set_source_files_properties(
  ${CMAKE_BINARY_DIR}/resources/resources.qrc
  PROPERTIES AUTORCC_BASE_DIR "${CMAKE_SOURCE_DIR}/resources")

if(APP_THEME_PATH AND EXISTS "${APP_THEME_PATH}")
  if(IS_ABSOLUTE "${APP_THEME_PATH}")
    set(APP_THEME_JSON_PATH "${APP_THEME_PATH}")
  else()
    set(APP_THEME_JSON_PATH "${CMAKE_SOURCE_DIR}/${APP_THEME_PATH}")
  endif()
  file(TO_CMAKE_PATH "${APP_THEME_JSON_PATH}" APP_THEME_JSON_PATH)
  message(STATUS "Using custom theme: ${APP_THEME_JSON_PATH}")
else()
  if(APP_THEME_PATH)
    message(
      WARNING
        "APP_THEME_PATH '${APP_THEME_PATH}' does not exist — using default theme"
    )
  endif()
  set(APP_THEME_JSON_PATH "${CMAKE_SOURCE_DIR}/resources/theme/theme.json")
  file(TO_CMAKE_PATH "${APP_THEME_JSON_PATH}" APP_THEME_JSON_PATH)
  message(STATUS "Using default theme: ${APP_THEME_JSON_PATH}")
endif()

set(RESOURCES_DIR "${CMAKE_SOURCE_DIR}/resources")
file(TO_CMAKE_PATH "${RESOURCES_DIR}" RESOURCES_DIR)

configure_file(${CMAKE_SOURCE_DIR}/resources/resources.qrc.in
               ${CMAKE_BINARY_DIR}/resources/resources.qrc @ONLY)

if(APP_ICON_PATH AND EXISTS "${APP_ICON_PATH}/${APP_ICON}.svg")
  set(APP_LOGO_SVG_PATH "${APP_ICON_PATH}/${APP_ICON}.svg")
  message(STATUS "Using custom SVG logo: ${APP_LOGO_SVG_PATH}")
else()
  set(APP_LOGO_SVG_PATH "${CMAKE_SOURCE_DIR}/images/icons/qfield_logo.svg")
  message(STATUS "Using default SVG logo: ${APP_LOGO_SVG_PATH}")
endif()

configure_file(${CMAKE_SOURCE_DIR}/images/logo.qrc.in
               ${CMAKE_BINARY_DIR}/images/logo.qrc @ONLY)

set(QFIELD_APP_SRCS
    qfapp.cpp
    qfbadlayerhandler.cpp
    qfchangelogcontents.cpp
    qfclipboardmanager.cpp
    qfpluginmanager.cpp
    qfpluginmodel.cpp
    qfappauthrequesthandler.cpp
    qfappcoordinateoperationhandlers.cpp
    qfurlhandler.cpp
    qfscreendimmer.cpp
    qgismobileapp.cpp)

set(QFIELD_APP_HDRS
    qfapp.h
    qfbadlayerhandler.h
    qfchangelogcontents.h
    qfclipboardmanager.h
    qfpluginmanager.h
    qfpluginmodel.h
    qfappauthrequesthandler.h
    qfappcoordinateoperationhandlers.h
    qfurlhandler.h
    qfscreendimmer.h
    qgismobileapp.h)

add_library(qfield_app STATIC ${QFIELD_APP_SRCS} ${QFIELD_APP_HDRS})

if(WITH_BLUETOOTH)
  target_compile_definitions(qfield_app PRIVATE WITH_BLUETOOTH)
endif()
if(WITH_SERIALPORT)
  target_compile_definitions(qfield_app PRIVATE WITH_SERIALPORT)
endif()
if(WITH_NFC)
  target_compile_definitions(qfield_app PRIVATE WITH_NFC)
endif()

include(GenerateExportHeader)
generate_export_header(qfield_app)

target_include_directories(qfield_app SYSTEM PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

target_include_directories(qfield_app PUBLIC ${CMAKE_SOURCE_DIR}/src/app)

target_compile_features(qfield_app PUBLIC cxx_std_20)

set_target_properties(qfield_app PROPERTIES AUTOMOC TRUE)

target_link_libraries(qfield_app PUBLIC qfield_3d qfield_gui qfield_core
                                        QtQuickAutofillplugin)

add_subdirectory(qml)

add_subdirectory(qml_compat)

function(create_executable)
  cmake_parse_arguments(exe "" "TARGET" "EXTRA_ARGS" "" ${ARGN})

  set(QFIELD_SOURCES
      main.cpp ${RESOURCES} ${CMAKE_SOURCE_DIR}/images/images.qrc
      ${CMAKE_BINARY_DIR}/images/logo.qrc
      ${CMAKE_BINARY_DIR}/resources/resources.qrc ${ICON_SRC})

  if(ANDROID)
    qt_add_executable(${exe_TARGET} ${QFIELD_SOURCES})
    set_property(TARGET ${exe_TARGET} PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
                                               ${ANDROID_PACKAGE_SOURCE_DIR})
    set_property(TARGET ${exe_TARGET} PROPERTY QT_QML_IMPORT_PATH
                                               $ENV{Qt6_DIR}/qml)
    set_property(
      TARGET ${exe_TARGET}
      PROPERTY QT_QML_ROOT_PATH ${CMAKE_SOURCE_DIR}/src/core/qml
               ${CMAKE_SOURCE_DIR}/src/gui/qml ${CMAKE_SOURCE_DIR}/src/app/qml)

    set(PROJECT_NAME ${exe_TARGET})
  elseif(EMSCRIPTEN)
    qt_add_executable(${exe_TARGET} ${QFIELD_SOURCES})
  else()
    add_executable(${exe_TARGET} ${exe_EXTRA_ARGS} ${QFIELD_SOURCES})
  endif()

  if(WITH_SENTRY AND CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set_target_properties(
      ${exe_TARGET}
      PROPERTIES
        XCODE_ATTRIBUTE_OTHER_LDFLAGS
        "$(inherited) -L$(DT_TOOLCHAIN_DIR)/usr/lib/swift/$(PLATFORM_NAME)")
  endif()

  file(GLOB TS_FILES ${CMAKE_SOURCE_DIR}/i18n/*.ts)
  set_source_files_properties(
    ${TS_FILES} PROPERTIES OUTPUT_LOCATION
                           "${CMAKE_BINARY_DIR}/i18n${exe_TARGET}")
  qt_add_translation(QM_FILES ${TS_FILES})

  qt_add_resources(
    ${exe_TARGET}
    "translations${exe_TARGET}"
    PREFIX
    "/i18n"
    BASE
    "${CMAKE_BINARY_DIR}/i18n${exe_TARGET}"
    FILES
    ${QM_FILES})

  target_link_libraries(${exe_TARGET} PRIVATE qfield_app qfield_gui qfield_3d
                                              qfield_core)

  if(ANDROID)
    target_link_libraries(${exe_TARGET} PRIVATE qfield_service)
  endif()

  if(WITH_SENTRY)
    target_link_libraries(${exe_TARGET} PRIVATE qfield_sentry)
  endif()

  get_target_property(QT_TARGET_TYPE Qt::Core TYPE)
  # This should sit next to the QML files but that's not possible with Qt5.
  # Retry with Qt6 Same is in tests/CMakeLists.txt
  # https://bugreports.qt.io/browse/QTBUG-80847
  if(${QT_TARGET_TYPE} STREQUAL "STATIC_LIBRARY")
    find_package(Qt6 COMPONENTS QmlImportScanner)

    foreach(qml_target qfield_core qfield_3d qfield_gui qfield_app)
      get_target_property(qfield_qmlfiles ${qml_target} QML_FILES)
      file(COPY ${qfield_qmlfiles}
           DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/qmldrop/app")
    endforeach()

    if(NOT WITH_BLUETOOTH)
      file(
        REMOVE
        "${CMAKE_CURRENT_BINARY_DIR}/qmldrop/app/QfBluetoothDeviceChooser.qml")
    endif()
    if(NOT WITH_SERIALPORT)
      file(
        REMOVE
        "${CMAKE_CURRENT_BINARY_DIR}/qmldrop/app/QfSerialPortDeviceChooser.qml")
    endif()

    # Will be no longer needed for Qt6
    qt_import_qml_plugins(${exe_TARGET} PATH_TO_SCAN
                          "${CMAKE_CURRENT_BINARY_DIR}/qmldrop/app")
  endif()
  qt_import_plugins(${exe_TARGET} INCLUDE Qt::QSvgPlugin)

  if(IOS OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    target_link_libraries(
      ${exe_TARGET}
      PUBLIC Qt6::QDarwinCameraPermissionPlugin
             Qt6::QDarwinMicrophonePermissionPlugin
             Qt6::QDarwinLocationPermissionPlugin
             Qt6::QDarwinBluetoothPermissionPlugin)
    qt_import_plugins(
      ${exe_TARGET}
      INCLUDE
      Qt6::QDarwinCameraPermissionPlugin
      Qt6::QDarwinMicrophonePermissionPlugin
      Qt6::QDarwinLocationPermissionPlugin
      Qt6::QDarwinBluetoothPermissionPlugin)
  endif()

  if(WITH_VCPKG) # this triggers the initialisation of static qca ossl plugin.
    target_compile_definitions(${exe_TARGET} PUBLIC HAVE_STATIC_QCA_PLUGINS)
  endif()

  if(EMSCRIPTEN)
    target_link_options(${exe_TARGET} PRIVATE
                        "SHELL:--preload-file ${SHARE_DIR}@/share")

    add_dependencies(${exe_TARGET} deploy)

    set(QFIELD_WASM_TARGET ${exe_TARGET})
    configure_file("${CMAKE_SOURCE_DIR}/platform/wasm/qfield.html"
                   "${CMAKE_CURRENT_BINARY_DIR}/${exe_TARGET}.html" @ONLY)
    add_custom_target(
      ${exe_TARGET}_wasm_shell ALL
      COMMAND
        ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_BINARY_DIR}/${exe_TARGET}.html"
        "$<TARGET_FILE_DIR:${exe_TARGET}>/${exe_TARGET}.html"
      COMMAND
        ${CMAKE_COMMAND} -E copy
        "${CMAKE_SOURCE_DIR}/platform/wasm/service-worker.js"
        "$<TARGET_FILE_DIR:${exe_TARGET}>/service-worker.js"
      COMMENT "Installing the QField wasm shell over Qt's generated one"
      VERBATIM)
    add_dependencies(${exe_TARGET}_wasm_shell ${exe_TARGET})
  endif()

  set_target_properties(${exe_TARGET} PROPERTIES AUTORCC TRUE)
  if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # Handles platform-specific tasks, including insuring permission plugins
    qt_finalize_executable(${exe_TARGET})

    set_target_properties(
      ${exe_TARGET}
      PROPERTIES MACOSX_BUNDLE_BUNDLE_NAME "${PROJECT_NAME}"
                 MACOSX_BUNDLE_INFO_STRING "${PROJECT_NAME} OPENGIS.ch"
                 MACOSX_BUNDLE_ICON_FILE "qfield_logo.icns"
                 MACOSX_BUNDLE_GUI_IDENTIFIER "${PROJECT_NAME}"
                 MACOSX_BUNDLE_LONG_VERSION_STRING "${PROJECT_VERSION}"
                 MACOSX_BUNDLE_SHORT_VERSION_STRING
                 "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
                 MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
                 MACOSX_BUNDLE_COPYRIGHT "Copyright (c) OPENGIS.ch"
                 MACOSX_BUNDLE_INFO_PLIST
                 "${CMAKE_SOURCE_DIR}/platform/macos/Info.plist.in")
  endif()
endfunction()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(EXTRA_ARGS MACOSX_BUNDLE)
endif()
create_executable(TARGET qfield EXTRA_ARGS ${EXTRA_ARGS})

if(WITH_SPIX)
  create_executable(TARGET qfield_spix)
  target_link_libraries(qfield_spix PRIVATE Spix::Spix)
  target_compile_definitions(qfield_spix PUBLIC WITH_SPIX)
endif()

install(
  TARGETS qfield
  BUNDLE DESTINATION ${QFIELD_BIN_DIR}
  RUNTIME DESTINATION ${QFIELD_BIN_DIR}
  LIBRARY DESTINATION ${QFIELD_LIB_DIR}
  ARCHIVE DESTINATION ${QFIELD_LIB_DIR}
  FRAMEWORK DESTINATION ${QFIELD_FW_SUBDIR}
  PUBLIC_HEADER DESTINATION ${QFIELD_INCLUDE_DIR})

if(IOS)
  # QFIELD_APP_ICON_SUFFIX should be set from command line to either _pr or
  # _beta

  include("${CMAKE_SOURCE_DIR}/cmake/AddQtIosApp.cmake")

  add_qt_ios_app(
    qfield
    NAME "QField"
    VERSION "${APK_VERSION_CODE}"
    SHORT_VERSION "${APK_VERSION_CODE}"
    LONG_VERSION "${APK_VERSION_CODE}"
    ASSET_DIR "${PROJECT_SOURCE_DIR}/platform/ios/Assets.xcassets"
    CATALOG_APPICON "AppIcon${QFIELD_APP_ICON_SUFFIX}"
    LAUNCHSCREEN_STORYBOARD
      "${PROJECT_SOURCE_DIR}/platform/ios/LaunchScreen.storyboard"
    RESOURCE_FILES "${SHARE_DIR}"
    CUSTOM_PLIST "${PROJECT_SOURCE_DIR}/platform/ios/Info.plist.in"
    BUNDLE_IDENTIFIER "${IOS_APP_IDENTIFIER}"
    ORIENTATION_PORTRAIT
    ORIENTATION_PORTRAIT_UPDOWN
    ORIENTATION_LANDSCAPE_LEFT
    ORIENTATION_LANDSCAPE_RIGHT
    REQUIRES_FULL_SCREEN
    HIDDEN_STATUS_BAR
    IPA
    UPLOAD_SYMBOL
    VERBOSE)

  set_target_properties(qfield PROPERTIES XCODE_GENERATE_SCHEME TRUE)

  if(WITH_NFC)
    set_target_properties(
      qfield
      PROPERTIES XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS
                 "${PROJECT_SOURCE_DIR}/platform/ios/qfield.entitlements")
  endif()
endif()
