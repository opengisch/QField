vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO DeiVadder/QtQuickAutofill
    REF 03e27a0e9936bfa1b16220e9bc4370247a8977b1
    SHA512 b828d04a32ada3e371fb3290bf79d7f521b74499db0e92e09bca63165ccb6cf38b69603843f706fe570fbec355cf6ebc35142b0d31e48500ec5af8ccdee09563
    HEAD_REF main
    PATCHES install.patch ios-securetextentry-fix.patch
)

if(VCPKG_CROSSCOMPILING)
    list(APPEND QTQUICKAUTOFILL_OPTIONS
        "-DQT_HOST_PATH=${CURRENT_HOST_INSTALLED_DIR}"
        "-DQT_HOST_PATH_CMAKE_DIR:PATH=${CURRENT_HOST_INSTALLED_DIR}/share"
    )
endif()

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DQTQUICKAUTOFILL_BUILD_EXAMPLE=OFF
        -DQTQUICKAUTOFILL_BUILD_TESTS=OFF
        ${QTQUICKAUTOFILL_OPTIONS}
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/QtQuickAutofill)

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include"
                    "${CURRENT_PACKAGES_DIR}/debug/Qt6/qml")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/QtQuickAutofillConfig.cmake"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
file(INSTALL "${SOURCE_PATH}/src/android/"
     DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}/android")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
