# SPDX-License-Identifier: GPL-3.0-or-later
# Haut contraste : Ratchet & Clank 1, 2 et 3, un fichier C++ et une page (ui/).
#
#   python3 tools/fetch_sdk.py                     # le SDK de sdk.lock, dans .sdk/
#   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#   python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/haut_contraste   # dist/*.zip
cmake_minimum_required(VERSION 3.20)
project(haut_contraste LANGUAGES C CXX)

# Le SDK de sdk.lock ; OPENRAC_SDK=<dossier> (le sdk/ d'un depot OpenRAC) pour un autre.
if(NOT OpenRACMod_DIR)
  if(DEFINED OPENRAC_SDK)
    set(OpenRACMod_DIR "${OPENRAC_SDK}/cmake")
  else()
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/sdk.lock" lock)
    string(JSON sdk_version GET "${lock}" version)
    set(OpenRACMod_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.sdk/openrac-mod-sdk-${sdk_version}/cmake")
    if(NOT EXISTS "${OpenRACMod_DIR}/OpenRACModConfig.cmake")
      message(FATAL_ERROR "Pas de SDK ${sdk_version} : lancer python3 tools/fetch_sdk.py")
    endif()
  endif()
endif()
find_package(OpenRACMod 1.20 REQUIRED)
openrac_add_mod(haut_contraste MANIFEST openrac-mod.json SOURCES src/haut_contraste.cpp)

# La page et les fiches de langue, a cote du manifeste ("assets": "ui" les met dans le .zip). Pas
# ui/<jeu>/bords : ces donnees viennent des niveaux du jeu, qu'un paquet ne contient jamais.
file(GLOB_RECURSE ui CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" ui/*)
list(FILTER ui EXCLUDE REGEX "/bords/")
foreach(file IN LISTS ui)
  configure_file("${file}" "${CMAKE_BINARY_DIR}/package/haut_contraste/${file}" COPYONLY)
endforeach()
