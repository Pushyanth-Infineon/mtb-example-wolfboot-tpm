/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM4 project (main appliation)
* in wolfBoot PSoC6 example. This application is loaded by the bootloader
* and runs on the CM4 core. It demonstrates a simple application that can
* be extended with additional functionality as needed.
*
* Related Document: See README.md
*
*
*******************************************************************************
* Copyright 2020-2024, Cypress Semiconductor Corporation (an Infineon company) or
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

#include "cy_pdl.h"
#include "cyhal.h"
#include "cybsp.h"

#include "cy_retarget_io.h"
#include "wolfboot/wolfboot.h"


#ifdef EXT_FLASH
#include "cy_serial_flash_qspi.h"
#include "cycfg_qspi_memslot.h"

#define MEM_SLOT_NUM    0U
#define QSPI_BUS_FREQ_HZ 50000000UL

/* Defined in hal/psoc6.c of wolfBoot library. */
cy_en_smif_status_t hal_ext_flash_init(void);
#endif

/*******************************************************************************
* Macros
*******************************************************************************/
/* LED blink timer clock value in Hz  */
#ifdef BOOT
#define LED_TOGGLE_INTERVAL_MS          (1000)
#else
#define LED_TOGGLE_INTERVAL_MS          (100)
#endif

/*******************************************************************************
 * Function prototypes
 *******************************************************************************/
uint32_t wolfBoot_get_image_version(uint8_t part); 


/*******************************************************************************
 * Function Name: main
 * ********************************************************************************
 * Summary:
 * This is the main function for the bootloader application. It initializes the
 * board, sets up the retarget-io for UART communication, initializes the TPM
 * (If enabled) and checks for updates. If an update is available, it triggers the update process.
 * Initializes the watchdog timer to mark successful start up of application and 
 * then enters an infinite loop toggling the user LED.
 * Parameters:
 * none
 * Return:
 * int - returns 0 on successful execution.
 * *******************************************************************************/
int main(void)
{
    cy_rslt_t result = CY_RSLT_TYPE_ERROR;
    int status;

    /* Initialize the device and board peripherals */
    result = cybsp_init();

    /* Board init failed. Stop program execution */
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();
    
    /* Initialize retarget-io to use the debug UART port */
    result = cy_retarget_io_init(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX, CY_RETARGET_IO_BAUDRATE);

    /* Retarget-io init failed. Stop program execution */
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    /* Initialize the User LED */
    result = cyhal_gpio_init(CYBSP_USER_LED, CYHAL_GPIO_DIR_OUTPUT,
              CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF);

    /* GPIO init failed. Stop program execution */
    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    printf("\x1b[2J\x1b[;H");
    printf("\n=========================================================\n");
    printf("     PSoC 6 MCU: Main application - wolfBoot bootloader\n");
    printf("=========================================================\n\n");

    printf("[User application] Successful start of User application.\r\n");

    /* Init QSPI and enable XIP to get the Wi-Fi firmware from the QSPI NOR flash */
#if defined(EXT_FLASH)
    result = hal_ext_flash_init();
    if (result != CY_SMIF_SUCCESS)
    {
        printf("External flash initialization failed!\n");
        CY_ASSERT(0);
    }

#if defined(CY_ENABLE_XIP_PROGRAM)
    cy_serial_flash_qspi_enable_xip(true);
#endif
#endif

    // Get the image version
    int boot_v = wolfBoot_get_image_version(PART_BOOT);
    int update_v = wolfBoot_get_image_version(PART_UPDATE);
    uint8_t p_state;

#if !defined(TRIGGER_ROLLBACK)
    status = wolfBoot_get_partition_state(PART_BOOT, &p_state);
    if ((status == 0) && (p_state == IMG_STATE_TESTING))
    {
        printf("Setting the current image as valid one\r\n........");
        wolfBoot_success();

#if defined(WOLFBOOT_MEASURED_BOOT) && defined(DUALBANK_SWAP)
        /* Perform Reset, otherwise if MEASURED_BOOT is enabled, 
        * PCRs will have PART_BOOT hash which in invalid as hal_flash_dualbank_swap happened.
        */
        __NVIC_SystemReset();
#endif /* defined(WOLFBOOT_MEASURED_BOOT) && defined(DUALBANK_SWAP) */
    }

#endif /* !defined(TRIGGER_ROLLBACK) */

    // Check for updates in update partition
    if (update_v > boot_v)
    {
        printf("\r\nTriggering Update.\r\n");
        wolfBoot_update_trigger();
        status = wolfBoot_get_partition_state(PART_UPDATE, &p_state);
        if (status != 0)
        {
            printf("Failed to get partition state after update trigger\r\n");
            CY_ASSERT(0);
        }
    }

    /* Update watchdog timer to mark successful start up of application */
    /* Disabling the Watchdog timer started by the bootloader */
    cyhal_wdt_free(NULL);

    for (;;)
    {
        /* Toggle the user LED */
        cyhal_gpio_toggle(CYBSP_USER_LED);
        
        /* Wait for the specified interval */
        Cy_SysLib_Delay(LED_TOGGLE_INTERVAL_MS);
    }

}

/* [] END OF FILE */
