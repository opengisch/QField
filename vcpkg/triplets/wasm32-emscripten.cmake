set(VCPKG_TARGET_ARCHITECTURE wasm32)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Emscripten)
set(VCPKG_BUILD_TYPE release)
set(VCPKG_MAKE_BUILD_TRIPLET "--host=wasm32-unknown-emscripten")
set(VCPKG_ENV_PASSTHROUGH_UNTRACKED EMSDK EMSCRIPTEN PATH)

if(DEFINED ENV{EMSDK})
  set(EMSCRIPTEN_ROOT "$ENV{EMSDK}/upstream/emscripten")
  set(ENV{CC} "${EMSCRIPTEN_ROOT}/emcc")
  set(ENV{CXX} "${EMSCRIPTEN_ROOT}/em++")
  set(ENV{PKG_CONFIG_LIBDIR} "${EMSCRIPTEN_ROOT}/cache/sysroot/local/lib/pkgconfig:${EMSCRIPTEN_ROOT}/cache/sysroot/lib/pkgconfig")
endif()

set(VCPKG_C_FLAGS "-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm -D_LIBCPP_KEEP_TRANSITIVE_INCLUDES_LLVM23")
set(VCPKG_CXX_FLAGS "${VCPKG_C_FLAGS}")
set(VCPKG_CHAINLOAD_TOOLCHAIN_FILE "${VCPKG_ROOT_DIR}/scripts/toolchains/emscripten.cmake")

# TODO: fix system library leaking into the build process
set(VCPKG_CMAKE_CONFIGURE_OPTIONS -DCMAKE_DISABLE_FIND_PACKAGE_HDF5=ON -DCMAKE_DISABLE_FIND_PACKAGE_NetCDF=ON)
