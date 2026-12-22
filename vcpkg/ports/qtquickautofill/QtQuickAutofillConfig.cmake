include(CMakeFindDependencyMacro)
find_dependency(Qt6 6.5 COMPONENTS Core Gui Qml Quick)
include("${CMAKE_CURRENT_LIST_DIR}/QtQuickAutofillTargets.cmake")

set(QtQuickAutofill_ANDROID_JAVA_DIR "${CMAKE_CURRENT_LIST_DIR}/android")
get_filename_component(QtQuickAutofill_QML_IMPORT_PATH
                       "${CMAKE_CURRENT_LIST_DIR}/../../Qt6/qml" ABSOLUTE)
if(NOT EXISTS "${QtQuickAutofill_QML_IMPORT_PATH}/QtQuickAutofill/qmldir")
  get_filename_component(QtQuickAutofill_QML_IMPORT_PATH
                         "${CMAKE_CURRENT_LIST_DIR}/../../../Qt6/qml" ABSOLUTE)
endif()
