/* user_settings.h - wolfBoot Bootloader Configuration (proj_cm0p)
 *
 * Copyright (C) 2006-2024 wolfSSL Inc.
 *
 * This file is part of wolfSSL.
 *
 * wolfSSL is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * wolfSSL is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1335, USA
 */

/* Bootloader configuration for wolfBoot secure boot (CM0+ core)
 * This configuration is optimized for signature verification only.
 * NO TLS support - only cryptographic primitives needed for secure boot.
 */

#ifndef WOLF_USER_SETTINGS_BOOTLOADER_H
#define WOLF_USER_SETTINGS_BOOTLOADER_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * Basic Configuration
 * ============================================================ */
// #define FREERTOS          /* FreeRTOS support - uncomment if using RTOS */
#define NO_FILESYSTEM        /* File system disable */
#define SINGLE_THREADED      /* No threading */
#define WOLFSSL_USER_IO      /* user recv/send callbacks for network IO (not used in bootloader) */
#define NO_WRITEV
#define NO_MAIN_DRIVER
#define WOLFSSL_IGNORE_FILE_WARN /* ignore file include warnings */
// #define WOLFSSL_SMALL_STACK /* limit stack usage - uncomment if stack space is limited */
#define BENCH_EMBEDDED
// #define WOLFSSL_NO_MALLOC /* Uncomment to disable dynamic memory allocation */
#define WOLFSSL_NO_SOCK
#define WOLFCRYPT_ONLY /* Only use wolfCrypt, disable SSL. */

/* ============================================================
 * Platform-specific
 * ============================================================ */
#include <stdint.h>
extern void Cy_SysLib_Delay(uint32_t milliseconds);
extern void Cy_SysLib_DelayUs(uint16_t microseconds);
#define XSLEEP_MS(ms) Cy_SysLib_Delay(ms)

/* Set flash buffer size to be row size */
#ifdef FLASHBUFFER_SIZE
#undef FLASHBUFFER_SIZE
#endif
#define FLASHBUFFER_SIZE 0x200

/* PSoC6 hardware crypto support. Enable with PSOC6_CRYPTO in config.mk. */
// #define WOLFSSL_PSOC6_CRYPTO

/* PSoC6 hardware crypto doesn't support FinalRaw hash functions */
#define WOLFSSL_NO_HASH_RAW

/* ============================================================
 * Hash Algorithms (minimal for bootloader)
 * ============================================================ */
#define WOLFSSL_SHA256  /* Always needed for HASH_DRBG and common operations */

/* Hash algorithms enabled based on WOLFBOOT_HASH_* parameters */

#ifdef WOLFBOOT_HASH_SHA256
    #ifdef NO_SHA256
        #undef NO_SHA256
    #endif
#endif

#ifdef WOLFBOOT_HASH_SHA384
    #ifndef WOLFSSL_SHA384
        #define WOLFSSL_SHA384
    #endif
#endif

#ifdef WOLFBOOT_HASH_SHA3_384
    #ifndef WOLFSSL_SHA3
        #define WOLFSSL_SHA3
    #endif
#endif

/* ============================================================
 * Symmetric Cipher (minimal)
 * ============================================================ */
#ifdef WOLFBOOT_TPM_PARMENC
    #define WOLFSSL_AES_CFB
    #define HAVE_AES_DECRYPT
    #define HAVE_AES_KEYWRAP
    #define WOLFSSL_AES_DIRECT
    /* Uncomment if AES-GCM is needed */
    // #define HAVE_AESGCM
    // #define GCM_TABLE_4BIT
#endif

/* PKCS7 support - uncomment if needed */
// #define HAVE_PKCS7

/* ============================================================
 * PRNG Configuration
 * ============================================================ */
#define HAVE_HASHDRBG

/* ============================================================
 * RSA Configuration (verify-only if needed)
 * ============================================================ */
#if defined(WOLFBOOT_SIGN_RSA2048) || \
    defined(WOLFBOOT_SIGN_RSA3072) || \
    defined(WOLFBOOT_SIGN_RSA4096) || \
    defined(WOLFBOOT_SIGN_SECONDARY_RSA2048) || \
    defined(WOLFBOOT_SIGN_SECONDARY_RSA3072) || \
    defined(WOLFBOOT_SIGN_SECONDARY_RSA4096)

    #undef NO_RSA
    #define WC_RSA_BLINDING
    #define WC_RSA_DIRECT
    #define RSA_LOW_MEM
    #define WC_ASN_HASH_SHA256
    
    /* Bootloader only needs verification */
    #define WOLFSSL_RSA_VERIFY_INLINE
    #define WOLFSSL_RSA_VERIFY_ONLY
    #define WOLFSSL_RSA_PUBLIC_ONLY
    #define WC_NO_RSA_OAEP
    
    /* SP Math for RSA */
    #define WOLFSSL_HAVE_SP_RSA
    #define WOLFSSL_SP
    #define WOLFSSL_SP_SMALL
    #define WOLFSSL_SP_MATH
    
    /* Key size configuration */
    #if defined(WOLFBOOT_SIGN_RSA2048) || defined(WOLFBOOT_SIGN_SECONDARY_RSA2048)
        #define FP_MAX_BITS (2048 * 2)
        #define WOLFSSL_SP_NO_3072
        #define WOLFSSL_SP_NO_4096
        #define WOLFSSL_SP_2048
    #endif
    
    #if defined(WOLFBOOT_SIGN_RSA3072) || defined(WOLFBOOT_SIGN_SECONDARY_RSA3072)
        #define FP_MAX_BITS (3072 * 2)
        #define WOLFSSL_SP_NO_2048
        #define WOLFSSL_SP_NO_4096
        #define WOLFSSL_SP_3072
    #endif
    
    #if defined(WOLFBOOT_SIGN_RSA4096) || defined(WOLFBOOT_SIGN_SECONDARY_RSA4096)
        #define FP_MAX_BITS (4096 * 2)
        #define WOLFSSL_SP_NO_2048
        #define WOLFSSL_SP_NO_3072
        #define WOLFSSL_SP_4096
    #endif
#else
    #define NO_RSA
#endif

/* ============================================================
 * ECC Configuration (verify-only if needed)
 * ============================================================ */
#if defined(WOLFBOOT_SIGN_ECC256) || \
    defined(WOLFBOOT_SIGN_ECC384) || \
    defined(WOLFBOOT_SIGN_ECC521) || \
    defined(WOLFBOOT_SIGN_SECONDARY_ECC256) || \
    defined(WOLFBOOT_SIGN_SECONDARY_ECC384) || \
    defined(WOLFBOOT_SIGN_SECONDARY_ECC521)

    #define HAVE_ECC
    #define ECC_TIMING_RESISTANT
    #define ECC_USER_CURVES
    
    /* Bootloader only needs verification - disable signing */
    #define NO_ECC_SIGN
    #define NO_ECC_DHE
    #define NO_ECC_EXPORT
    #define NO_ECC_KEY_EXPORT
    
    /* SP Math for ECC */
    #if 1
        #define WOLFSSL_SP_MATH
        #define WOLFSSL_SP_SMALL
    #else
        /* Fast math key size 4096-bit max */
        #define USE_FAST_MATH
        #define TFM_TIMING_RESISTANT
    #endif

    #define WOLFSSL_HAVE_SP_ECC
    
    /* Curve-specific configuration */
    #if defined(WOLFBOOT_SIGN_ECC256) || defined(WOLFBOOT_SIGN_SECONDARY_ECC256)
        #define HAVE_ECC256
        #undef FP_MAX_BITS
        #define FP_MAX_BITS ((256 + 32))
        #define WOLFSSL_SP_NO_384
        #define WOLFSSL_SP_NO_521
    #endif
    
    #if defined(WOLFBOOT_SIGN_ECC384) || defined(WOLFBOOT_SIGN_SECONDARY_ECC384)
        #define HAVE_ECC384
        #define WOLFSSL_SP_384
        #undef FP_MAX_BITS
        #define FP_MAX_BITS ((384 * 2))
        #define WOLFSSL_SP_NO_256
        #define WOLFSSL_SP_NO_521
    #endif
    
    #if defined(WOLFBOOT_SIGN_ECC521) || defined(WOLFBOOT_SIGN_SECONDARY_ECC521)
        #define HAVE_ECC521
        #define WOLFSSL_SP_521
        #undef FP_MAX_BITS
        #define FP_MAX_BITS ((528 * 2))
        #define WOLFSSL_SP_NO_256
        #define WOLFSSL_SP_NO_384
    #endif
    
    /* Disable unused curves */
    #if !defined(HAVE_ECC256) && !defined(WOLFBOOT_TPM_PARMENC)
        #define NO_ECC256
    #endif
#endif

/* ============================================================
 * ED25519 Configuration (verify-only if needed)
 * ============================================================ */
#if defined(WOLFBOOT_SIGN_ED25519) || defined(WOLFBOOT_SIGN_SECONDARY_ED25519)
    #define HAVE_ED25519
    #define ED25519_SMALL
    #define NO_ED25519_SIGN      /* Bootloader only verifies */
    #define NO_ED25519_EXPORT
    #define USE_SLOW_SHA512
    #define WOLFSSL_SHA512
#endif

/* ============================================================
 * ED448 Configuration (verify-only if needed)
 * ============================================================ */
#if defined(WOLFBOOT_SIGN_ED448) || defined(WOLFBOOT_SIGN_SECONDARY_ED448)
    #define HAVE_ED448
    #define HAVE_ED448_VERIFY
    #define ED448_SMALL
    #define NO_ED448_SIGN        /* Bootloader only verifies */
    #define NO_ED448_EXPORT
    #define WOLFSSL_SHA3
    #define WOLFSSL_SHAKE256
#endif

/* ============================================================
 * ML-DSA (Dilithium) Configuration (verify-only if needed)
 * ============================================================ */
#if defined(WOLFBOOT_SIGN_ML_DSA) || defined(WOLFBOOT_SIGN_SECONDARY_ML_DSA)
    #define HAVE_DILITHIUM
    #define WOLFSSL_WC_DILITHIUM
    #define WOLFSSL_EXPERIMENTAL_SETTINGS
    
    /* Bootloader only needs verification */
    #define WOLFSSL_DILITHIUM_VERIFY_ONLY
    #define WOLFSSL_DILITHIUM_NO_LARGE_CODE
    #define WOLFSSL_DILITHIUM_SMALL
    #define WOLFSSL_DILITHIUM_VERIFY_SMALL_MEM
    #define WOLFSSL_DILITHIUM_VERIFY_NO_MALLOC
    #define WOLFSSL_DILITHIUM_NO_ASN1
    
    /* ML-DSA requires SHA3/SHAKE */
    #define WOLFSSL_SHA3
    #define WOLFSSL_SHAKE256
    #define WOLFSSL_SHAKE128
#endif

/* ============================================================
 * TPM Configuration (if enabled)
 * ============================================================ */
#ifdef WOLFBOOT_TPM
    /* Enable crypto callbacks - for TPM offloading */
    // #define WOLF_CRYPTO_CB

    /* Infineon TPM 2.0 support */
    #ifdef SPI_TPM
        #define WOLFTPM_SLB9672
    #else
        #define WOLFTPM_SLB9673
        #define WOLFTPM_I2C
        #define WOLFTPM_ADV_IO
    #endif

    #if defined(WOLFBOOT_TPM_KEYSTORE) || defined(WOLFBOOT_TPM_SEAL)
        /* TPM Parameter Encryption */
        #define WOLFBOOT_TPM_PARMENC
    #endif

    /* Do not use heap */
    #define WOLFTPM2_NO_HEAP
    
    /* Small stack options */
    #ifdef WOLFTPM_SMALL_STACK
        #define MAX_COMMAND_SIZE 1024
        #define MAX_RESPONSE_SIZE 1350
        #define WOLFTPM2_MAX_BUFFER 1500
        #define MAX_SESSION_NUM 2
        #define MAX_DIGEST_BUFFER 973
        #define TPM_TIMEOUT_TRIES 1000
    #endif

    #ifdef WOLFBOOT_TPM_PARMENC
        /* Enable AES CFB (parameter encryption) */
        #define WOLFSSL_AES_CFB
        /* Get access to mp_* math API's for ECC encrypt */
        #define WOLFSSL_PUBLIC_MP
    #endif

    /* TPM delay */
    #ifndef XTPM_WAIT
        #define XTPM_WAIT() XSLEEP_MS(1)
    #endif

    /* TPM remap printf */
    #if defined(DEBUG_WOLFTPM) && !defined(ARCH_SIM)
        #include "printf.h"
        #define printf wolfBoot_printf
    #endif

    #if defined(HAVE_ECC)
        #define HAVE_ECC_KEY_EXPORT
    #elif !defined(NO_RSA)
        #undef WOLFSSL_RSA_VERIFY_ONLY
        #undef WC_NO_RSA_OAEP
    #endif
#endif

/* ============================================================
 * ASN.1 Configuration (minimal for bootloader)
 * ============================================================ */
#define WOLFSSL_ASN_TEMPLATE

/* ============================================================
 * Disabled Features (not needed for bootloader)
 * ============================================================ */
/* TLS - completely disabled for bootloader */
#define NO_OLD_TLS
#define WOLFSSL_NO_TLS12
#define WOLFSSL_NO_TLS13
#define NO_TLS

/* Certificates and PKI features */
#define NO_CERTS             /* Bootloader uses raw public keys */

/* Session management */
#define NO_SESSION_CACHE

/* Key exchange and encryption not needed */
#define NO_DH
#define NO_PKCS8
#define NO_PKCS12
#define NO_PWDBASED

/* Weak/deprecated algorithms */
#define NO_DSA
#define NO_DES3
#define NO_RC4
#define NO_PSK
#define NO_MD4
#define NO_MD5
#define NO_SHA

/* Features not needed */
#define NO_CODING            /* Base64 encoding/decoding not needed */

/* ============================================================
 * Logging and Debugging
 * ============================================================ */
#ifdef ENABLE_BOOTLOADER_LOGS
    #define DEBUG_WOLFSSL
    // #define WOLFTPM_DEBUG_VERBOSE  /* Verbose TPM debugging */
    // #define WOLFTPM_DEBUG_IO       /* TPM I/O debugging */
#else
    #define NO_ERROR_STRINGS
#endif

/* ============================================================
 * Hardware Crypto Configuration
 * ============================================================ */
/* Use PDL CRYPTO RNG block - uncomment if needed */
#if 0
    #define CUSTOM_RAND_GENERATE_BLOCK Cy_Crypto_Gen_RNG_Block
#endif

#ifdef __cplusplus
}
#endif

#endif /* WOLF_USER_SETTINGS_BOOTLOADER_H */
