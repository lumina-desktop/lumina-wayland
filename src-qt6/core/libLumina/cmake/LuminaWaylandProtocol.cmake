# Wayland protocol bindings for Lumina.
#
# lumina_wayland_protocol(<output_list> <xml_file>)
#   Generates the C client bindings for one protocol file with wayland-scanner
#   and appends the generated header and code file to the list named by
#   <output_list>. Add that list to the target's sources and add
#   ${CMAKE_CURRENT_BINARY_DIR} to its include directories.
#
# The bindings are generated at build time and are never stored in the repo.
# wayland-scanner and libwayland-client are MIT licensed.
#
# Sets:
#   WAYLAND_SCANNER        path of the wayland-scanner program
#   WAYLAND_PROTOCOLS_DIR  data directory of the wayland-protocols package
#   PkgConfig::WAYLAND_CLIENT  imported target for libwayland-client
#
# SPDX-License-Identifier: BSD-3-Clause

find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET GLOBAL wayland-client)
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
pkg_get_variable(WAYLAND_SCANNER wayland-scanner wayland_scanner)
if(NOT WAYLAND_PROTOCOLS_DIR OR NOT WAYLAND_SCANNER)
    message(FATAL_ERROR "wayland-protocols and wayland-scanner are required")
endif()

function(lumina_wayland_protocol output_list xml_file)
    get_filename_component(protocol_name ${xml_file} NAME_WE)
    set(header_file ${CMAKE_CURRENT_BINARY_DIR}/${protocol_name}-client-protocol.h)
    set(code_file ${CMAKE_CURRENT_BINARY_DIR}/${protocol_name}-protocol.c)
    add_custom_command(
        OUTPUT ${header_file} ${code_file}
        COMMAND ${WAYLAND_SCANNER} client-header ${xml_file} ${header_file}
        COMMAND ${WAYLAND_SCANNER} private-code ${xml_file} ${code_file}
        DEPENDS ${xml_file}
        VERBATIM
    )
    set(${output_list} ${${output_list}} ${header_file} ${code_file} PARENT_SCOPE)
endfunction()
