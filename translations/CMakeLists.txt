# Translations: one Qt Linguist file per language
# (translations/freesbee-monitor_<lang>.ts), compiled to .qm files that
# freesbee-monitor loads at startup. Needs Qt LinguistTools (qt6-tools on
# FreeBSD); without it, the app builds in English only.
#
# To refresh strings after editing sources:
#   cmake --build build --target monitor_update_translations

find_package(Qt6 6.7 QUIET COMPONENTS LinguistTools)
if(NOT Qt6LinguistTools_FOUND)
    message(STATUS "freesbee-monitor: Qt LinguistTools (6.7+) NOT found, building without translations")
    return()
endif()

set(monitor_ts_files
    ${CMAKE_CURRENT_SOURCE_DIR}/freesbee-monitor_pt_BR.ts
)

# Each platform builds only its own sampler, so both are listed here too:
# refreshing on one platform must not drop the other's strings.
qt_add_lupdate(
    SOURCE_TARGETS monitor_core freesbee-monitor
    SOURCES
        ${PROJECT_SOURCE_DIR}/src/sampler/freebsd_sampler.cpp
        ${PROJECT_SOURCE_DIR}/src/sampler/linux_sampler.cpp
    TS_FILES ${monitor_ts_files}
    NO_GLOBAL_TARGET
    LUPDATE_TARGET monitor_update_translations
    OPTIONS -no-obsolete -locations relative
)

qt_add_lrelease(
    TS_FILES ${monitor_ts_files}
    QM_FILES_OUTPUT_VARIABLE monitor_qm_files
    OPTIONS -silent
)

set_source_files_properties(${monitor_qm_files} PROPERTIES GENERATED TRUE)
add_custom_target(monitor_translations ALL DEPENDS ${monitor_qm_files})
foreach(qm IN LISTS monitor_qm_files)
    get_filename_component(name ${qm} NAME)
    add_custom_command(TARGET monitor_translations POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${qm} ${CMAKE_BINARY_DIR}/translations/${name})
endforeach()

install(FILES ${monitor_qm_files}
    DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee-monitor/translations)
