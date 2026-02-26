################################################################################
# \file common.mk
# \version 1.0
#
# \brief
# Settings shared across all projects.
#
################################################################################
# \copyright
# Copyright 2022-2024, Cypress Semiconductor Corporation (an Infineon company)
# SPDX-License-Identifier: Apache-2.0
# 
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
# 
#     http://www.apache.org/licenses/LICENSE-2.0
# 
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
################################################################################

MTB_TYPE=PROJECT

# Target board/hardware (BSP).
# To change the target, it is recommended to use the Library manager
# ('make modlibs' from command line), which will also update Eclipse IDE launch
# configurations. If TARGET is manually edited, ensure TARGET_<BSP>.mtb with a
# valid URL exists in the application, run 'make getlibs' to fetch BSP contents
# and update or regenerate launch configurations for your IDE.
TARGET=APP_CY8CPROTO-062-4343W

# Name of toolchain to use. Options include:
#
# GCC_ARM -- GCC provided with ModusToolbox IDE
# ARM     -- ARM Compiler (must be installed separately)
# IAR     -- IAR Compiler (must be installed separately)
#
# See also: CY_COMPILER_GCC_ARM_DIR in common_app.mk
TOOLCHAIN=GCC_ARM


# Only GCC_ARM toolchain is supported. No support for ARM and IAR toolchains yet.
ifneq ($(TOOLCHAIN),GCC_ARM)
	$(error "The only supported toolchain is GCC_ARM. Please set TOOLCHAIN to GCC_ARM in common.mk.")
endif

# Default build configuration. Options include:
#
# Debug -- build with minimal optimizations, focus on debugging.
# Release -- build with full optimizations
# Custom -- build with custom configuration, set the optimization flag in CFLAGS
# 
# If CONFIG is manually edited, ensure to update or regenerate launch configurations 
# for your IDE.
CONFIG=Debug

# Configuration file
CONFIG_FILE?=../configs/config.mk

# wolfboot library path
WOLFBOOT_LIB_PATH?=../../mtb_shared/wolfboot/wolfboot-master

include $(CONFIG_FILE)
include $(WOLFBOOT_LIB_PATH)/options.mk

WOLFBOOT_LIB_WOLFSSL?=lib/wolfssl
WOLFBOOT_LIB_WOLFTPM?=lib/wolfTPM

WOLFBOOT_BOOTLOADER_START:=$(START_OF_FLASH)
WOLFBOOT_BOOTLOADER_STACK_USAGE:=$(STACK_USAGE)

LDFLAGS+=-Wl,--defsym,WOLFBOOT_PARTITION_BOOT_ADDRESS=$(WOLFBOOT_PARTITION_BOOT_ADDRESS)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_PARTITION_UPDATE_ADDRESS=$(WOLFBOOT_PARTITION_UPDATE_ADDRESS)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_PARTITION_SIZE=$(WOLFBOOT_PARTITION_SIZE)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_PARTITION_SWAP_ADDRESS=$(WOLFBOOT_PARTITION_SWAP_ADDRESS)
LDFLAGS+=-Wl,--defsym,IMAGE_HEADER_SIZE=$(IMAGE_HEADER_SIZE)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_SECTOR_SIZE=$(WOLFBOOT_SECTOR_SIZE)

LDFLAGS+=-Wl,--defsym,ORIGIN_OF_SRAM=$(ORIGIN_OF_SRAM)
LDFLAGS+=-Wl,--defsym,CM0P_APP_SRAM_SIZE=$(CM0P_APP_SRAM_SIZE)
LDFLAGS+=-Wl,--defsym,CM4_APP_SRAM_START=$(CM4_APP_SRAM_START)
LDFLAGS+=-Wl,--defsym,CM4_APP_SRAM_SIZE=$(CM4_APP_SRAM_SIZE)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_BOOTLOADER_START=$(WOLFBOOT_BOOTLOADER_START)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_BOOTLOADER_SIZE=$(WOLFBOOT_BOOTLOADER_SIZE)
LDFLAGS+=-Wl,--defsym,CM4_APP_FLASH_SIZE=$(CM4_APP_FLASH_SIZE)
LDFLAGS+=-Wl,--defsym,WOLFBOOT_BOOTLOADER_STACK_USAGE=$(WOLFBOOT_BOOTLOADER_STACK_USAGE)

DEFINES+=WOLFBOOT_BOOTLOADER_START=$(WOLFBOOT_BOOTLOADER_START)\
		WOLFBOOT_BOOTLOADER_SIZE=$(WOLFBOOT_BOOTLOADER_SIZE)
# Keys
KEYS_DIR?=../proj_cm0p/keys/
PRIVATE_KEY_NAME?=wolfboot_private_key.der

# wolfBoot specific defines and sources
# Get all values in CFLAGS that are in form -D<define> or -D"<define>"
define_extract:=$(patsubst -D%,%,$(filter -D%,$(CFLAGS)))

ifeq ($(WOLFTPM),1)
# Remove WOLFTPM_AUTODETECT from extracted defines.
define_extract:=$(filter-out "WOLFTPM_AUTODETECT",$(define_extract))
endif

# Remove defines from CFLAGS
CFLAGS := $(filter-out -D%,$(CFLAGS))

# Remove the include path defines from CFLAGS, as those are added separately in INCLUDES
CFLAGS := $(filter-out -I%,$(CFLAGS))

# Add the defines
DEFINES+=$(define_extract)

ifeq ($(PSOC6_CRYPTO),1)
DEFINES+=WOLFSSL_PSOC6_CRYPTO
SOURCES+=$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/port/cypress/psoc6_crypto.c
endif

include ../common_app.mk
