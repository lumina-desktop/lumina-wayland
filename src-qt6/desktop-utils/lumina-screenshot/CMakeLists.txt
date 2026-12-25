cmake_minimum_required(VERSION 3.16)

# Only when this directory is built on its own (its own repository), not from inside the desktop tree.
# The LibLumina package gives the target libLumina, the variables QT and QT_MIN_VERSION,
# the compiler settings, the install directories and lumina_add_manpage().
# LuminaWaylandProtocol (also from the package) gives lumina_wayland_protocol() and needs
# the development files of libwayland-client, wayland-scanner and wayland-protocols.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(lumina-screenshot VERSION 6.0.0 LANGUAGES C CXX)
    find_package(LibLumina 6.0 REQUIRED)
    include(LuminaWaylandProtocol)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Core Gui Widgets LinguistTools)
endif()

# Translation
set (TS_FILES
	i18n/l-screenshot_af.ts
	i18n/l-screenshot_ar.ts
	i18n/l-screenshot_az.ts
	i18n/l-screenshot_bg.ts
	i18n/l-screenshot_bn.ts
	i18n/l-screenshot_bs.ts
	i18n/l-screenshot_ca.ts
	i18n/l-screenshot_cs.ts
	i18n/l-screenshot_cy.ts
	i18n/l-screenshot_da.ts
	i18n/l-screenshot_de.ts
	i18n/l-screenshot_el.ts
	i18n/l-screenshot_en_GB.ts
	i18n/l-screenshot_en_ZA.ts
	i18n/l-screenshot_en_AU.ts
	i18n/l-screenshot_es.ts
	i18n/l-screenshot_et.ts
	i18n/l-screenshot_eu.ts
	i18n/l-screenshot_fa.ts
	i18n/l-screenshot_fi.ts
	i18n/l-screenshot_fr.ts
	i18n/l-screenshot_fr_CA.ts
	i18n/l-screenshot_gl.ts
	i18n/l-screenshot_he.ts
	i18n/l-screenshot_hi.ts
	i18n/l-screenshot_hr.ts
	i18n/l-screenshot_hu.ts
	i18n/l-screenshot_id.ts
	i18n/l-screenshot_is.ts
	i18n/l-screenshot_it.ts
	i18n/l-screenshot_ja.ts
	i18n/l-screenshot_ka.ts
	i18n/l-screenshot_ko.ts
	i18n/l-screenshot_lt.ts
	i18n/l-screenshot_lv.ts
	i18n/l-screenshot_mk.ts
	i18n/l-screenshot_mn.ts
	i18n/l-screenshot_ms.ts
	i18n/l-screenshot_mt.ts
	i18n/l-screenshot_nb.ts
	i18n/l-screenshot_nl.ts
	i18n/l-screenshot_pa.ts
	i18n/l-screenshot_pl.ts
	i18n/l-screenshot_pt.ts
	i18n/l-screenshot_pt_BR.ts
	i18n/l-screenshot_ro.ts
	i18n/l-screenshot_ru.ts
	i18n/l-screenshot_sk.ts
	i18n/l-screenshot_sl.ts
	i18n/l-screenshot_sr.ts
	i18n/l-screenshot_sv.ts
	i18n/l-screenshot_sw.ts
	i18n/l-screenshot_ta.ts
	i18n/l-screenshot_tg.ts
	i18n/l-screenshot_th.ts
	i18n/l-screenshot_tr.ts
	i18n/l-screenshot_uk.ts
	i18n/l-screenshot_uz.ts
	i18n/l-screenshot_vi.ts
	i18n/l-screenshot_zh_CN.ts
	i18n/l-screenshot_zh_HK.ts
	i18n/l-screenshot_zh_TW.ts
	i18n/l-screenshot_zu.ts
)

qt_add_translation(QM_FILES ${TS_FILES})

# Wayland protocol bindings (generated at build time, see LuminaWaylandProtocol.cmake).
# All three are standard protocols from the installed wayland-protocols package.
# The capture source protocol refers to the toplevel list protocol, so that one is needed as well.
set(protocol_sources)
foreach(protocol_file
    staging/ext-image-capture-source/ext-image-capture-source-v1.xml
    staging/ext-image-copy-capture/ext-image-copy-capture-v1.xml
    staging/ext-foreign-toplevel-list/ext-foreign-toplevel-list-v1.xml
)
    if(NOT EXISTS ${WAYLAND_PROTOCOLS_DIR}/${protocol_file})
        message(FATAL_ERROR "The installed wayland-protocols has no ${protocol_file}. A newer wayland-protocols is needed.")
    endif()
    lumina_wayland_protocol(protocol_sources ${WAYLAND_PROTOCOLS_DIR}/${protocol_file})
endforeach()

add_executable(lumina-screenshot
	main.cpp
	MainUI.cpp
	ImageEditor.cpp
	ScreenCapture.cpp
	AreaSelector.cpp
	${protocol_sources}
	${TS_FILES}
	${QM_FILES}
)

lumina_add_manpage(lumina-screenshot lumina-screenshot.1 1)

target_include_directories(lumina-screenshot PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(
    lumina-screenshot
    PRIVATE libLumina ${QT}::Core ${QT}::Gui ${QT}::Widgets PkgConfig::WAYLAND_CLIENT
)

install(TARGETS lumina-screenshot)
install(
	FILES ${QM_FILES}
	DESTINATION ${CMAKE_INSTALL_DATADIR}/lumina-desktop/i18n/
)
install(FILES lumina-screenshot.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
