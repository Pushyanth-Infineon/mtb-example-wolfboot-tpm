################################################################################
# \file Makefile
# \version 1.0
#
# \brief
# Makefile for configurating the Cortex-M4 core project
#
################################################################################
# \copyright
# Copyright 2020-2024, Cypress Semiconductor Corporation (an Infineon company)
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

include ../common.mk

################################################################################
# Basic Configuration
################################################################################

# Name of application (used to derive name of final linked file).
#
# If APPNAME is edited, ensure to update or regenerate launch
# configurations for your IDE.
APPNAME=proj_cm4_app

# If set to "true" or "1", display full command-lines when building.
VERBOSE=


################################################################################
# Advanced Configuration
################################################################################

# Enable optional code that is ordinarily disabled by default.
#
# Available components depend on the specific targeted hardware and firmware
# in use. In general, if you have
#
#    COMPONENTS=foo bar
#
# ... then code in directories named COMPONENT_foo and COMPONENT_bar will be
# added to the build
#
COMPONENTS=WOLFSSL

# Like COMPONENTS, but disable optional code that was enabled by default.
DISABLE_COMPONENTS=CM0P_SLEEP CM0P_SECURE CM0P_CRYPTO CM0P_BLESS

CORE=CM4
CORE_NAME=CM4_0

# Image mode: BOOT/UPDATE
IMAGE_TYPE?=BOOT

# Extra sign options to be passed to sign tool.
EXTRA_SIGN_OPTIONS=

# Extra environment variables to be passed to sign tool.
EXTRA_ENV=ML_DSA_LEVEL=$(ML_DSA_LEVEL)

# Validate the IMAGE_TYPE variable.
VALID_IMAGE_TYPES=BOOT UPDATE
ifeq ($(findstring $(IMAGE_TYPE),$(VALID_IMAGE_TYPES)),)
$(error Invalid IMAGE_TYPE "$(IMAGE_TYPE)". Valid values are: $(VALID_IMAGE_TYPES))
endif

CY_BUILD_LOCATION=./build/$(IMAGE_TYPE)/

EXTRA_ENV+=IMAGE_HEADER_SIZE=$(IMAGE_HEADER_SIZE)

ifeq ($(IMAGE_TYPE),BOOT)
IMAGE_CHANGE_ADDRESS=$(WOLFBOOT_PARTITION_BOOT_ADDRESS)
APP_VERSION?=1.0
CY_IGNORE+=./build/UPDATE
else
IMAGE_CHANGE_ADDRESS=$(WOLFBOOT_PARTITION_UPDATE_ADDRESS)
APP_VERSION?=2.0
CY_IGNORE+=./build/BOOT
endif

ifeq ($(DELTA_UPDATES),1)
ifeq ($(IMAGE_TYPE),UPDATE)
PREVIOUS_VERSION?=1.0
EXTRA_SIGN_OPTIONS=--delta \
	$(CY_BUILD_LOCATION)/../BOOT/$(TARGET)/$(CONFIG)/$(APPNAME)_bin_v$(PREVIOUS_VERSION)_signed.bin
EXTRA_ENV=WOLFBOOT_SECTOR_SIZE=$(WOLFBOOT_SECTOR_SIZE)
SIGNED_BINARY_FILE=$(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_bin_v$(APP_VERSION)_signed_diff.bin
endif
endif

ifeq ($(SIGNED_BINARY_FILE),)
SIGNED_BINARY_FILE=$(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_bin_v$(APP_VERSION)_signed.bin
endif

ifeq ($(DUALBANK_SWAP),1)
ifeq ($(IMAGE_TYPE),UPDATE)
IMAGE_CHANGE_ADDRESS=$(shell echo $$(( 0x10100000 + $(WOLFBOOT_BOOTLOADER_SIZE) )))
endif
endif

# By default the build system automatically looks in the Makefile's directory
# tree for source code and builds it. The SOURCES variable can be used to
# manually add source code to the build process from a location not searched
# by default, or otherwise not found by the build system.
SOURCES+=$(SEARCH_wolfboot)/src/libwolfboot.c \
        $(SEARCH_wolfboot)/hal/psoc6.c

# wolfSSL sources
WOLFSSL_SOURCES=$(SEARCH_wolfboot)/lib/wolfssl/src/ \
		 $(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/ \
		 $(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/port/cypress/

SOURCES+=$(shell find $(WOLFSSL_SOURCES) -maxdepth 1 -name '*.c' -type f 2> /dev/null)

# wolfssl include directories
INCLUDES+=\
		$(SEARCH_wolfboot)/lib/wolfssl/ \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfssl \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/port/cypress

# Like SOURCES, but for include directories. Value should be paths to
# directories (without a leading -I).
INCLUDES+=./configs/

# wolfBoot target header file
INCLUDES+=../configs/

# wolfBoot include directories
INCLUDES+=\
		$(SEARCH_wolfboot)/include/ \
		$(SEARCH_wolfboot)/include/wolfboot

TRIGGER_ROLLBACK?=0

# Add additional defines to the build process (without a leading -D).
WOLFSSL_DEFINES=WOLFSSL_USER_SETTINGS WOLFTPM_USER_SETTINGS

DEFINES+=$(IMAGE_TYPE) $(WOLFSSL_DEFINES)
DEFINES+=CY_RETARGET_IO_CONVERT_LF_TO_CRLF

ifeq ($(TRIGGER_ROLLBACK),1)
	DEFINES+=TRIGGER_ROLLBACK
endif

# Select softfp or hardfp floating point. Default is softfp.
VFP_SELECT=

# Additional / custom C compiler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
CFLAGS+=

# The application requires size optimizations to be able to fit into flash.
# Use external flash (EXT_FLASH) if you do not want to enable optimization.
CFLAGS+=

# Additional / custom C++ compiler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
CXXFLAGS=

# Additional / custom assembler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
ASFLAGS=


# Additional / custom libraries to link in to the application.
LDLIBS=

# Path to the linker script to use (if empty, use the default linker script).
LINKER_SCRIPT=$(MTB_TOOLS__TARGET_DIR)/COMPONENT_$(MTB_RECIPE__CORE)/TOOLCHAIN_$(TOOLCHAIN)/linker_wolfboot_cm4_app.$(MTB_RECIPE__SUFFIX_LS)

# Custom pre-build commands to run.
PREBUILD=

# Custom post-build commands to run.
POSTBUILD=${MAKE} sign

################################################################################
# Paths
################################################################################

# Relative path to the project directory (default is the Makefile's directory).
#
# This controls where automatic source code discovery looks for code.
CY_APP_PATH=

# Relative path to the shared repo location.
#
# All .mtb files have the format, <URI>#<COMMIT>#<LOCATION>. If the <LOCATION> field 
# begins with $$ASSET_REPO$$, then the repo is deposited in the path specified by 
# the CY_GETLIBS_SHARED_PATH variable. The default location is one directory level 
# above the current app directory.
# This is used with CY_GETLIBS_SHARED_NAME variable, which specifies the directory name.
CY_GETLIBS_SHARED_PATH=../..

# Directory name of the shared repo location.
#
CY_GETLIBS_SHARED_NAME=mtb_shared

OBJCOPY_FLAGS+=--gap-fill $(FILL_BYTE)
# $$(($(WOLFBOOT_PARTITION_BOOT_ADDRESS)+$(WOLFBOOT_PARTITION_SIZE)))

sign:
	$(CY_TOOL_arm-none-eabi-objcopy_EXE_ABS) $(OBJCOPY_FLAGS) -O binary \
		 $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME).elf  $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_bin.bin

	$(EXTRA_ENV) $(SEARCH_wolfboot)/tools/keytools/sign \
		$(EXTRA_SIGN_OPTIONS) $(SIGN_OPTIONS) $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_bin.bin $(KEYS_DIR)/$(PRIVATE_KEY_NAME) $(APP_VERSION)

	$(CY_TOOL_arm-none-eabi-objcopy_EXE_ABS) --change-address $(IMAGE_CHANGE_ADDRESS) -I binary -O ihex \
		$(SIGNED_BINARY_FILE) $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_signed.hex

	mv $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME).hex $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_unsigned.hex
ifeq ($(IMAGE_TYPE),BOOT)
	mv $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_signed.hex $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME).hex
else
	mv $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_signed.hex $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_update.hex
	cp $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME)_update.hex $(MTB_TOOLS__OUTPUT_CONFIG_DIR)/$(APPNAME).hex
endif

################################################################################
# Custom Targets
################################################################################
include $(CY_TOOLS_DIR)/make/start.mk
