/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for Hello World Example using HAL APIs.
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

#include "cyhal.h"
#include "cybsp.h"
#include "cy_retarget_io.h"

#include "user_settings.h"

// Wolfboot includes
#include "image.h"
#include "printf.h"
#include "hal.h"
#include "wolfcrypt/wc_port.h"

#ifdef WOLFBOOT_TPM
#include "tpm.h"
#endif /* WOLFBOOT_TPM */

#include "loader.h"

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

/* WDT time out for reset mode, in milliseconds. */
#define WDT_TIME_OUT_MS 4000UL

/*******************************************************************************
* Global Variables
********************************************************************************/

#ifdef WOLFBOOT_TPM
#ifdef WOLFTPM_SLB9673
#define TPM2_I2C_HZ   400000 /* 400kHz */
cyhal_i2c_t mI2C;
#elif defined(WOLFTPM_SLB9670) || defined(WOLFTPM_SLB9672)
/* SPI Clock frequency for TPM. */
#define TPM_SPI_FREQ_HZ 25000000UL
cyhal_spi_t mSPI;
#else
#error "Supported types: SLB9670/SLB9672/SLB9673." 
#endif
#endif /* WOLFBOOT_TPM */

#if defined(DUALBANK_SWAP)
int bankmode_init();
#endif

/******************************************************************************
 * Function Name: deep_sleep_Prepare
 ******************************************************************************
 * Summary:
 *  This function will prepare the device to enter into deep sleep mode
 *
 * Parameters:
 *  void
 *
 ******************************************************************************/
static void deep_sleep_Prepare(void)
{
    static cy_stc_syspm_callback_params_t syspmSleepAppParams;
    static cy_stc_syspm_callback_t syspmAppSleepCallbackHandler =
        {
            Cy_SCB_UART_DeepSleepCallback, CY_SYSPM_DEEPSLEEP, 0u, &syspmSleepAppParams,
            NULL, NULL, 0};

    syspmSleepAppParams.base = cy_retarget_io_uart_obj.base;
    syspmSleepAppParams.context = (void *)&(cy_retarget_io_uart_obj.context);

    if (!Cy_SysPm_RegisterCallback(&syspmAppSleepCallbackHandler))
    {
        wolfBoot_printf("Failed to register syspmAppSleepCallbackHandler");
        CY_ASSERT(0);
    }
}

/******************************************************************************
 * Function Name: deinit_hw
 ******************************************************************************
 * Summary:
 *  This function performs the necessary hardware de-initialization.
 *
 * Parameters:
 *  void
 *
 * Return:
 *  None
 *
 ******************************************************************************/
static void deinit_hw(void)
{
#if defined(WOLFBOOT_TPM) && defined(DUALBANK_SWAP)
    /* Deinitialize the TPM */
    wolfBoot_tpm2_deinit();
#endif /* defined(WOLFBOOT_TPM) && defined(DUALBANK_SWAP) */

    /* Flush the TX buffer, need to be fixed in retarget_io */
    while(cy_retarget_io_is_tx_active())
        ;

    /* Deinitialize the UART hardware */
    cy_retarget_io_deinit();

    wolfCrypt_Cleanup();
}

void do_boot(const uint32_t *app_offset)
{
    cyhal_wdt_t *wdt = NULL;

    /* initialize watchdog timer. it should be updated from user app
    * to mark successful start up of this app. if the watchdog is not updated,
    * reset will be initiated by watchdog timer and swap revert operation started
    * to roll back to operable image.
    */
    cyhal_wdt_init(wdt, WDT_TIME_OUT_MS);

#ifdef CORE_NAME_CM0P_0
    wolfBoot_printf("CM4 app stack: 0x%08X\n", (int) *(uint32_t *)(app_offset));
    wolfBoot_printf("CM4 app PC:    0x%08X\n", (int) *(uint32_t *)(app_offset + 1));

    wolfBoot_printf("Starting User Application on CM4. Please wait...\n");

    /* De-initialize all hardware resources before jumping */
    deinit_hw();

    Cy_SysEnableCM4((uint32_t) app_offset);
#else
    static uint32_t appStartAddr = 0u;
    static uint32_t appStackPtr  = 0u;

    /* CM0P_APP_FLASH_START and MCUBOOT_HEADER_SIZE is defined in Makefiles */
    uint32_t *CM0_App_Stack_Ptr = (uint32_t *)(app_offset);
    uint32_t *CM0_App_PC_Ptr    = (uint32_t *)(app_offset + 1);

    wolfBoot_printf("CM0P app stack: 0x%08X\n", (int) *CM0_App_Stack_Ptr);
    wolfBoot_printf("CM0P app PC:    0x%08X\n", (int) *CM0_App_PC_Ptr);

    /* Get the user application start address and stack pointer address */
    appStartAddr = *CM0_App_PC_Ptr;
    appStackPtr  = *CM0_App_Stack_Ptr;

    wolfBoot_printf("Starting User Application on CM0+. Please wait...\n");

    /* De-initialize all hardware resources before jumping */
    deinit_hw();

    /* Set the main stack pointer to the user app stack pointer */
    __set_MSP(appStackPtr);

    /* Jump to user application start address */
    ((void (*)(void))appStartAddr)();
#endif
}

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
*  This is the main function for the bootloader application. It initializes the
*  board, sets up the retarget-io for UART communication, initializes the TPM
*  and starts the wolfBoot process. It also handles the dual bank mode if
*  defined. The bootloader application is responsible for loading the user
*  application and transferring control to it.
*
* Parameters:
*  none
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;

    /* Initialize the device and board peripherals */
    result = cybsp_init();

    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Certain PSoC 6 devices enable CM4 by default at startup. It must be
     * either disabled or enabled & running a valid application for flash write
     * to work from CM0+. Since flash write may happen in boot_go() for updating
     * the image before this bootloader app can enable CM4 in do_boot(), we need
     * to keep CM4 disabled. Note that debugging of CM4 is not supported when it
     * is disabled.
     */
#if defined(CY_DEVICE_PSOC6ABLE2)
    if (CY_SYS_CM4_STATUS_ENABLED == Cy_SysGetCM4Status())
    {
        Cy_SysDisableCM4();
    }
#endif /* defined(CY_DEVICE_PSOC6ABLE2) */

    /* Initialize retarget-io to use the debug UART port */
    result = cy_retarget_io_init(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX, CY_RETARGET_IO_BAUDRATE);

    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    wolfBoot_printf("\x1b[2J\x1b[;H");

    wolfBoot_printf("****************** "
           "PSOC6 MCU: wolfBoot Bootloader application"
           "****************** \r\n\n");

#ifdef DUALBANK_SWAP
    /* Initialize the bank mode. */
    result = bankmode_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
#endif /* DUALBANK_SWAP */

#ifdef WOLFBOOT_TPM
#ifdef WOLFTPM_I2C
    cyhal_i2c_cfg_t i2c_cfg;
    memset(&i2c_cfg, 0, sizeof(i2c_cfg));
    i2c_cfg.frequencyhal_hz = TPM2_I2C_HZ;
    result = cyhal_i2c_init(&mI2C, CYBSP_I2C_SDA, CYBSP_I2C_SCL, NULL);
    if (result == CY_RSLT_SUCCESS) {
        result = cyhal_i2c_configure(&mI2C, &i2c_cfg);
    }
#else
    result = cyhal_spi_init(&mSPI,
        CYBSP_SPI_MOSI, CYBSP_SPI_MISO,
        CYBSP_SPI_CLK, CYBSP_SPI_CS,
        NULL, 8, CYHAL_SPI_MODE_00_MSB, false);
    if (result == CY_RSLT_SUCCESS) {
        result = cyhal_spi_set_frequency(&mSPI, TPM_SPI_FREQ_HZ);
    }
#endif
#endif /* WOLFBOOT_TPM */

#ifdef EXT_FLASH
    result = hal_ext_flash_init();
    if (result != CY_SMIF_SUCCESS)
    {
        wolfBoot_printf("External flash initialization failed!\n");
        CY_ASSERT(0);
    }    

#endif /* EXT_FLASH */

    result = wolfCrypt_Init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

#ifdef WOLFBOOT_TPM
    result = wolfBoot_tpm2_init();

    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
#endif /* WOLFBOOT_TPM */

    wolfBoot_start();

    deep_sleep_Prepare();

    for (;;)
    {
        (void)Cy_SysPm_CpuEnterDeepSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);
    }
}

/* [] END OF FILE */
