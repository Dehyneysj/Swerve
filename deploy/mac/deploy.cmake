# SPDX-FileCopyrightText: (C) 2024 Chris Rizzitello <sithlord48@gmail.com>
# SPDX-License-Identifier: MIT

# HACK This is set when the files is included so its the real path
# calling CMAKE_CURRENT_LIST_DIR after include would return the wrong scope var
set(MY_DIR ${CMAKE_CURRENT_LIST_DIR})
set(OSX_BUNDLE ${BUILD_OSX_BUNDLE})

set(OS_STRING "macos-${BUILD_ARCHITECTURE}")

if (OSX_BUNDLE)
  # MAC_SIGN_IDENTITY is a certificate of our own, not one from Apple. It has no
  # team either, but macOS keeps the Accessibility permission between updates.
  # Without a certificate the hardened runtime must stay off: macOS would refuse
  # to load the bundled Qt, because an ad-hoc signature has no team to match.
  set(_codesign_options "-codesign=-")
  if (APPLE_CODESIGN_DEV)
    set(_codesign_options "-hardened-runtime -timestamp \"-codesign=${APPLE_CODESIGN_DEV}\"")
  endif()
  install(CODE "execute_process(COMMAND
    ${DEPLOYQT}
    \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_PROJECT_PROPER_NAME}.app\"
    ${_codesign_options}
  )")
  if (MAC_SIGN_IDENTITY)
    install(CODE "execute_process(COMMAND
      bash \"${MY_DIR}/sign.sh\" \"${MAC_SIGN_IDENTITY}\"
      \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_PROJECT_PROPER_NAME}.app\"
      COMMAND_ERROR_IS_FATAL ANY
    )")
  endif()
  set(CPACK_PACKAGE_ICON "${MY_DIR}/dmg-volume.icns")
  set(CPACK_DMG_BACKGROUND_IMAGE "${MY_DIR}/dmg-background.tiff")
  set(CPACK_DMG_DS_STORE_SETUP_SCRIPT "${MY_DIR}/generate_ds_store.applescript")
  set(CPACK_DMG_VOLUME_NAME "${CMAKE_PROJECT_PROPER_NAME}")
  set(CPACK_DMG_SLA_USE_RESOURCE_FILE_LICENSE ON)
  set(CPACK_GENERATOR "DragNDrop")
endif()
