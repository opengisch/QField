qt_add_library(QtQuickAutofill STATIC)
qt_add_qml_module(
  QtQuickAutofill
  URI
  QtQuickAutofill
  VERSION
  1.0
  SOURCES
  autofill.h)

target_link_libraries(QtQuickAutofill PUBLIC Qt::Core Qt::Qml)
add_library(QtQuickAutofill::QtQuickAutofillplugin ALIAS QtQuickAutofillplugin)
