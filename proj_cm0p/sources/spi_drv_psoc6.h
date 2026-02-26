/* spi_drv_psoc6.h
*
* Driver for the SPI back-end - Header file.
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


#ifndef SPI_DRV_PSOC6_H_INCLUDED
#define SPI_DRV_PSOC6_H_INCLUDED

#include <stdint.h>
#include "cybsp.h"


/* Chip select for TPM - defaults */
#ifndef SPI_CS_TPM
#ifndef CYBSP_SPI_CS
#error "CYBSP_SPI_CS is not defined, define it manually or use Device Configurator"
#else
    #define SPI_CS_TPM CYBSP_SPI_CS
#endif
#endif

#ifdef WOLFTPM_CHECK_WAIT_STATE
    #error SPI check wait state logic not supported
#endif

/* SPI transfer bits per frame */
#define BITS_PER_FRAME             (8)

/* SPI baud rate in Hz */
#define SPI_FREQ_HZ                (25000000UL)

#endif /* !SPI_DRV_PSOC6_H_INCLUDED */
