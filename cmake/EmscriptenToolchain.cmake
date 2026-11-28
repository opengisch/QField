include_guard()

# Host ports built during configure need the system pkg-config path
if(DEFINED ENV{PKG_CONFIG_LIBDIR})
  set(_qfield_pkg_config_libdir "$ENV{PKG_CONFIG_LIBDIR}")
endif()

get_filename_component(_qfield_vcpkg_buildsystems "${CMAKE_PARENT_LIST_FILE}" DIRECTORY)
include("${_qfield_vcpkg_buildsystems}/../toolchains/emscripten.cmake")

set(QFIELD_EMSCRIPTEN_PKG_CONFIG_LIBDIR "$ENV{PKG_CONFIG_LIBDIR}")
if(DEFINED _qfield_pkg_config_libdir)
  set(ENV{PKG_CONFIG_LIBDIR} "${_qfield_pkg_config_libdir}")
else()
  unset(ENV{PKG_CONFIG_LIBDIR})
endif()
