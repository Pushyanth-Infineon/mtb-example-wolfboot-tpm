/******************************************************************************
 * File Name:   psoc6_update_flash_hwswap.c
 *
 * Description: Implementation for hardware assisted updater.
 *
 * Related Document: See README.md
 *
 *
 *******************************************************************************
 * Copyright 2022-2024, Cypress Semiconductor Corporation (an Infineon company) or
 * an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
 *
 * This software, including source code, documentation and related
 * materials ("Software") is owned by Cypress Semiconductor Corporation
 * or one of its affiliates ("Cypress") and is protected by and subject to
 * worldwide patent protection (United States and foreign),
 * United States copyright laws and international treaty provisions.
 * Therefore, you may use this Software only as provided in the license
 * agreement accompanying the software package from which you
 * obtained this Software ("EULA").
 * If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
 * non-transferable license to copy, modify, and compile the Software
 * source code solely for use in connection with Cypress's
 * integrated circuit products.  Any reproduction, modification, translation,
 * compilation, or representation of this Software except as specified
 * above is prohibited without the express written permission of Cypress.
 *
 * Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
 * reserves the right to make changes to the Software without notice. Cypress
 * does not assume any liability arising out of the application or use of the
 * Software or any product or circuit described in the Software. Cypress does
 * not authorize its products for use in any products where a malfunction or
 * failure of the Cypress product may reasonably be expected to result in
 * significant property damage, injury or death ("High Risk Product"). By
 * including Cypress's product in a High Risk Product, the manufacturer
 * of such system or application assumes all risk of such use and in doing
 * so agrees to indemnify Cypress against all liability.
 *******************************************************************************/

#include "loader.h"
#include "image.h"
#include "hal.h"
#include "printf.h"
#include "wolfboot/wolfboot.h"
#include "tpm.h"

#ifdef SECURE_PKCS11
int WP11_Library_Init(void);
#endif

extern void hal_flash_dualbank_swap(void);

/*******************************************************************************
 * Function Name: wolfBoot_start
 * ********************************************************************************
 * Summary:
 * This function is the entry point for the bootloader application. It checks the
 * partition states, opens the appropriate image, verifies its integrity and
 * authenticity, and then boots the application. If the boot fails, it tries to
 * boot from the other partition.
 *
 * Parameters:
 * none
 *
 * Return:
 * void
 */
void wolfBoot_start(void)
{
    int bootRet, updateRet;
    uint8_t bootState, updateState, tmpState;
    struct wolfBoot_image boot;
    int active_state = PART_BOOT;

#ifdef RAM_CODE
    wolfBoot_check_self_update();
#endif

    bootRet = wolfBoot_get_partition_state(PART_BOOT, &bootState);
    updateRet = wolfBoot_get_partition_state(PART_UPDATE, &updateState);

#ifdef NVM_FLASH_WRITEONCE
    /* nvm_select_fresh_sector needs unlocked flash in cases where the unused
     * sector needs to be erased */
    hal_flash_unlock();
#ifdef EXT_FLASH
    ext_flash_unlock();
#endif
#endif

    /* Check if the BOOT partition is still in TESTING,
     * to trigger fallback.
     */
    if ((bootRet == 0) && (bootState == IMG_STATE_TESTING))
    {
        wolfBoot_printf("New image is still in IMG_STATE_TESTING. Falling back..\r\n");
        wolfBoot_erase_partition(PART_BOOT);
        active_state = PART_UPDATE;
    }
    /* Check for new updates in the UPDATE partition. */
    else if ((updateRet == 0) && (updateState == IMG_STATE_UPDATING))
    {
        /* IMG_STATE_UPDATING is set by the application before reset. */
        active_state = PART_UPDATE;
    }

    bootRet = wolfBoot_open_image(&boot, active_state);
    wolfBoot_printf("Booting version: 0x%x\n",
                    wolfBoot_get_blob_version(boot.hdr));

    if (bootRet < 0 
        || (wolfBoot_verify_integrity(&boot) < 0) 
        || (wolfBoot_verify_authenticity(&boot) < 0))
    {
        wolfBoot_printf("Boot failed: Hdr %d, Hash %d, Sig %d\n",
                        boot.hdr_ok, boot.sha_ok, boot.signature_ok);
        wolfBoot_printf("Trying another slot.\n");

        active_state ^= 1;
        bootRet = wolfBoot_open_image(&boot, active_state);
        wolfBoot_printf("Booting version: 0x%x\r\n",
                        wolfBoot_get_blob_version(boot.hdr));

        if (bootRet < 0 || 
        (wolfBoot_verify_integrity(&boot) < 0) || 
        (wolfBoot_verify_authenticity(&boot) < 0))
        {
            wolfBoot_printf("Boot (try 2) failed: Hdr %d, Hash %d, Sig %d\n",
                            boot.hdr_ok, boot.sha_ok, boot.signature_ok);
#ifdef WOLFBOOT_TPM
            wolfBoot_tpm2_deinit();
#endif
            wolfBoot_panic();
        }
    }

    /* Booting from update is possible via HW-assisted swap */
    if (active_state == PART_UPDATE) {
        hal_flash_dualbank_swap();
        /* On some platform, e.g. STM32L5, hal_flash_dualbank_swap
         * never returns. A reboot is triggered instead, so the code
         * below is only executed if we are staging the firmware.
         */
        active_state = PART_BOOT;
        if ((wolfBoot_get_partition_state(active_state, &tmpState) == 0) &&
                (tmpState == IMG_STATE_UPDATING))
        {
            hal_flash_unlock();
            wolfBoot_set_partition_state(active_state, IMG_STATE_TESTING);
            hal_flash_lock();
        }
    }

#ifdef WOLFBOOT_TPM
    wolfBoot_tpm2_deinit();
#endif

#ifdef SECURE_PKCS11
    WP11_Library_Init();
#endif

#ifdef WOLFBOOT_ENABLE_WOLFHSM_CLIENT
    (void)hal_hsm_disconnect();
#endif
    hal_prepare_boot();
    do_boot((void *)WOLFBOOT_PARTITION_BOOT_ADDRESS + IMAGE_HEADER_SIZE);
}