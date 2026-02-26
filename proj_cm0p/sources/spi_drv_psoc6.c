/* spi_drv_psoc6.c
*
* Driver for the SPI back-end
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

#include <stdint.h>
#include <stddef.h>
#include "spi_drv.h"

#include "spi_drv_psoc6.h"
#include "cyhal.h"

#if defined(TARGET_PSOC6)
#ifdef WOLFBOOT_TPM

/* functions from psoc6 hal library */
#include <wolftpm/tpm2_types.h>
#include "tpm2.h"

static int initialized = 0;
static cyhal_spi_t mSPI;


void spi_init(int polarity, int phase)
{
    cy_rslt_t status = CY_RSLT_SUCCESS;
    if (!initialized) {
        initialized++;

        int polarity_phase_config = 0;
        if ((polarity == 0) && (phase == 0)) {
            polarity_phase_config = CYHAL_SPI_MODE_00_MSB;
        }
        else if ((polarity == 0) && (phase == 1)) {
            polarity_phase_config = CYHAL_SPI_MODE_01_MSB;
        }
        else if ((polarity == 1) && (phase == 0)) {
            polarity_phase_config = CYHAL_SPI_MODE_10_MSB;
        }
        else if ((polarity == 1) && (phase == 1)) {
            polarity_phase_config = CYHAL_SPI_MODE_11_MSB;
        }
        else
        {
            CY_HALT();
        }

        status = cyhal_spi_init(&mSPI, CYBSP_SPI_MOSI, CYBSP_SPI_MISO, CYBSP_SPI_CLK,
                                CYBSP_SPI_CS, NULL, BITS_PER_FRAME,
                                polarity_phase_config, false);

        if (status == CY_RSLT_SUCCESS)
        {
            status = cyhal_spi_set_frequency(&mSPI, SPI_FREQ_HZ);
        }

        if (status != CY_RSLT_SUCCESS)
        {
            CY_HALT();
        }
    }

}

void spi_release(void)
{
    if (initialized) {
        initialized--;
        cyhal_spi_free(&mSPI);
    }
}

int spi_xfer(int cs, const uint8_t* tx, uint8_t* rx, uint32_t sz, int flags)
{
    (void)cs;
    (void)flags;
    cy_rslt_t result;
    result = cyhal_spi_transfer(&mSPI, tx, sz, rx, sz, 0x00);
    if (result != CY_RSLT_SUCCESS) {
        return TPM_RC_FAILURE;
    }
    return TPM_RC_SUCCESS;
}

#endif /* WOLFBOOT_TPM */
#endif /* TARGET_PSOC6 */
