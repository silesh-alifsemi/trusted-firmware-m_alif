#-------------------------------------------------------------------------------
# Copyright (c) 2026 Analog Devices, Inc.
#
# SPDX-License-Identifier: BSD-3-Clause
#
#-------------------------------------------------------------------------------

cmake_policy(SET CMP0076 NEW)

#========================= Platform region defs ===============================#

target_include_directories(platform_region_defs
    INTERFACE
        ${ALIF_ENSEMBLE_COMMON_DIR}/partition
        ${ALIF_ENSEMBLE_COMMON_DIR}/device/include
        ${CMAKE_CURRENT_SOURCE_DIR}/partition
)

# For the check of the MCUboot trailer size in region_defs.h
target_compile_definitions(platform_region_defs
    INTERFACE
        MCUBOOT_${MCUBOOT_UPGRADE_STRATEGY}
)

#========================= Platform common defs ===============================#

target_sources(tfm_s
    PRIVATE
        ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/startup_ensemble.c
)

target_add_scatter_file(tfm_s
    $<$<C_COMPILER_ID:ARMClang>:${PLATFORM_DIR}/ext/common/armclang/tfm_common_s.sct>
    $<$<C_COMPILER_ID:GNU>:${PLATFORM_DIR}/ext/common/gcc/tfm_common_s.ld>
    $<$<C_COMPILER_ID:IAR>:${PLATFORM_DIR}/ext/common/iar/tfm_common_s.icf>
)

if(BL2)
    target_sources(bl2
        PRIVATE
            ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/startup_ensemble.c
    )

    target_add_scatter_file(bl2
        $<$<C_COMPILER_ID:ARMClang>:${PLATFORM_DIR}/ext/common/armclang/tfm_common_bl2.sct>
        $<$<C_COMPILER_ID:GNU>:${PLATFORM_DIR}/ext/common/gcc/tfm_common_bl2.ld>
        $<$<C_COMPILER_ID:IAR>:${PLATFORM_DIR}/ext/common/iar/tfm_common_bl2.icf>
    )

    target_compile_options(bl2_scatter
        PUBLIC
            ${COMPILER_CMSE_FLAG}
    )
endif()

#========================= Platform Secure ====================================#

target_include_directories(platform_s
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        # SoC directory of the target, for soc_memory_map.h
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${ALIF_ENSEMBLE_COMMON_DIR}
        ${PLATFORM_DIR}/ext/target/arm/drivers/tgu
)

target_sources(platform_s
    INTERFACE
        $<$<STREQUAL:"${TFM_FIH_PROFILE}","HIGH">:${PLATFORM_DIR}/ext/common/template/tfm_fih_rng.c>
    PRIVATE
        ${ALIF_ENSEMBLE_COMMON_DIR}/cmsis_drivers/Driver_Flash_MRAM.c
        ${ALIF_ENSEMBLE_COMMON_DIR}/cmsis_drivers/Driver_USART.c
        ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/system_ensemble.c
        ${PLATFORM_DIR}/ext/target/arm/drivers/tgu/tgu_armv8_m_drv.c
        $<$<BOOL:${TFM_PARTITION_PLATFORM}>:${ALIF_ENSEMBLE_COMMON_DIR}/services/src/tfm_platform_system.c>
)

target_compile_options(platform_s
    PUBLIC
        ${COMPILER_CP_FLAG}
        ${COMPILER_CMSE_FLAG}
)

target_link_options(platform_s
    PUBLIC
        ${LINKER_CP_OPTION}
)

#========================= Platform BL2 =======================================#

if(BL2)
    # Built in the bl2 target so that it overrides the weak boot HAL of
    # platform_bl2.
    target_sources(bl2
        PRIVATE
            ${ALIF_ENSEMBLE_COMMON_DIR}/bl2/boot_hal_bl2.c
    )

    target_compile_options(bl2
        PUBLIC
            ${BL2_COMPILER_CP_FLAG}
            ${COMPILER_CMSE_FLAG}
    )

    target_link_options(bl2
        PUBLIC
            ${BL2_LINKER_CP_OPTION}
    )

    target_include_directories(platform_bl2
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${ALIF_ENSEMBLE_COMMON_DIR}
    )

    target_sources(platform_bl2
        PRIVATE
            ${ALIF_ENSEMBLE_COMMON_DIR}/cmsis_drivers/Driver_Flash_MRAM.c
            ${ALIF_ENSEMBLE_COMMON_DIR}/cmsis_drivers/Driver_USART.c
            ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/system_ensemble.c
    )
endif()

#========================= tfm_spm ============================================#

target_sources(tfm_spm
    PRIVATE
        ${ALIF_ENSEMBLE_COMMON_DIR}/target_cfg.c
        ${ALIF_ENSEMBLE_COMMON_DIR}/tfm_hal_isolation.c
        ${ALIF_ENSEMBLE_COMMON_DIR}/tfm_hal_platform.c
        ${PLATFORM_DIR}/ext/common/tfm_hal_platform_v8m.c
)

#========================= Files for the NS build =============================#

install(FILES       ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/startup_ensemble.c
                    ${ALIF_ENSEMBLE_COMMON_DIR}/device/source/system_ensemble.c
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/device/source)

install(DIRECTORY   ${ALIF_ENSEMBLE_COMMON_DIR}/device/include
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/device)

install(FILES       ${ALIF_ENSEMBLE_COMMON_DIR}/cmsis_drivers/Driver_USART.c
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/cmsis_drivers)

install(FILES       ${ALIF_ENSEMBLE_COMMON_DIR}/partition/region_defs.h
                    ${ALIF_ENSEMBLE_COMMON_DIR}/partition/flash_layout_common.h
                    ${CMAKE_CURRENT_SOURCE_DIR}/partition/flash_layout.h
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/partition)

install(FILES       ${ALIF_ENSEMBLE_COMMON_DIR}/target_cfg.h
                    ${CMAKE_CURRENT_SOURCE_DIR}/device_cfg.h
                    ${PLATFORM_DIR}/ext/driver/Driver_Common.h
                    ${PLATFORM_DIR}/ext/driver/Driver_USART.h
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/include)

install(FILES       ${PLATFORM_DIR}/ext/common/gcc/tfm_common_ns.ld
                    ${PLATFORM_DIR}/ext/common/armclang/tfm_common_ns.sct
                    ${PLATFORM_DIR}/ext/common/iar/tfm_common_ns.icf
        DESTINATION ${INSTALL_PLATFORM_NS_DIR}/linker_scripts)

install(DIRECTORY   ${ALIF_ENSEMBLE_COMMON_DIR}/ns/
        DESTINATION ${INSTALL_PLATFORM_NS_DIR})

# The target files only include the common ones, which are self-contained
install(FILES       ${ALIF_ENSEMBLE_COMMON_DIR}/cpuarch.cmake
                    ${ALIF_ENSEMBLE_COMMON_DIR}/config.cmake
        DESTINATION ${INSTALL_PLATFORM_NS_DIR})
