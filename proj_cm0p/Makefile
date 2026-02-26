################################################################################
# \file Makefile
# \version 1.0
#
# \brief
# Makefile for configurating the Cortex-M0p core project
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
###############################################################################

# Name of application (used to derive name of final linked file).
#
# If APPNAME is edited, ensure to update or regenerate launch
# configurations for your IDE.
APPNAME=proj_cm0p

# If set to "true" or "1", display full command-lines when building.
VERBOSE=


ifeq ($(OS),Windows_NT)
GCC_INSTALLATION_PATH?='C:\mingw64\'

# Convert GCC_INSTALLATION_PATH into cygwin path
GCC_BIN_PATH=$(shell cygpath $(GCC_INSTALLATION_PATH))/bin/
endif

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

ifeq ($(EXT_FLASH),1)
COMPONENTS+=SERIAL_FLASH
endif

# Like COMPONENTS, but disable optional code that was enabled by default.
DISABLE_COMPONENTS=CM0P_SLEEP CM0P_SECURE CM0P_CRYPTO CM0P_BLESS

# Disable MURATA-1DX as BT is not used in the project.
DISABLE_COMPONENTS+=MURATA-1DX

# Set this application to run at the CM0+
CORE=CM0P
CORE_NAME=CM0P_0

# By default the build system automatically looks in the Makefile's directory
# tree for source code and builds it. The SOURCES variable can be used to
# manually add source code to the build process from a location not searched
# by default, or otherwise not found by the build system.
SOURCES+=

# wolfboot sources
SOURCES+=$(SEARCH_wolfboot)/hal/psoc6.c \
         $(SEARCH_wolfboot)/src/libwolfboot.c \
		 $(SEARCH_wolfboot)/src/image.c

ifeq ($(DUALBANK_SWAP),0)
CY_IGNORE+=./sources/psoc6_flash_hw_update.c
SOURCES+=$(SEARCH_wolfboot)/src/update_flash.c
endif
ifeq ($(DELTA_UPDATES),1)
SOURCES+=$(SEARCH_wolfboot)/src/delta.c
endif

# Delta Updates in Dualbank mode are not supported yet.
ifeq ($(DUALBANK_SWAP),1)
ifeq ($(DELTA_UPDATES),1)
$(error "DELTA_UPDATES are not supported with DUALBANK_SWAP support yet.")
endif
endif


# wolfSSL sources
WOLFSSL_SOURCES=$(SEARCH_wolfboot)/lib/wolfssl/src/ \
		 $(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/ \
		 $(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/port/ \

REQ_OBJS=$(OBJS) $(WOLFCRYPT_OBJS)

# Remove spi_drv_ from the sources, as it is present in the main project directory
# TODO: Remove this in future, as spi_drv will be moved from project to wolfBoot.
FINAL_OBJS=$(filter-out %spi_drv_.o,$(REQ_OBJS))

C_SOURCES:=$(patsubst %.o,%.c,$(FINAL_OBJS))
FINAL_SOURCES=$(foreach src,$(C_SOURCES),$(SEARCH_wolfboot)/$(src))

SOURCES+=$(FINAL_SOURCES)

# Additional wolfssl sources
WOLFCRYPT_SOURCES+=$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sp_c32.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sp_int.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sha256.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sha512.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sha3.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/sha.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/hash.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/memory.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/wc_port.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/cryptocb.c \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/src/wolfmath.c

SOURCES+=$(WOLFCRYPT_SOURCES)
ifeq ($(WOLFTPM),1)
SOURCES+=$(SEARCH_wolfboot)/src/tpm.c \
		$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2_cryptocb.c
# wolfTPM sources
WOLFTPM_SOURCES_DIR=$(SEARCH_wolfboot)/lib/wolfTPM/src/

WOLFTPM_SOURCES=$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2.c \
		$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2_packet.c \
		$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2_tis.c \
		$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2_wrap.c \
		$(SEARCH_wolfboot)/lib/wolfTPM/src/tpm2_param_enc.c

SOURCES+=$(WOLFTPM_SOURCES)

# HAL sources for TPM
SOURCES+=$(SEARCH_wolfboot)/lib/wolfTPM/hal/tpm_io_infineon.c
SOURCES+=$(SEARCH_wolfboot)/lib/wolfTPM/hal/tpm_io.c

# wolfTPM include directories
INCLUDES+=\
		$(SEARCH_wolfboot)/lib/wolfTPM/ \
		$(SEARCH_wolfboot)/lib/wolfTPM/wolftpm/ \
		$(SEARCH_wolfboot)/lib/wolfTPM/wolftpm/hal/

endif

# Like SOURCES, but for include directories. Value should be paths to
# directories (without a leading -I).
INCLUDES+=

# Add local configs folder (project-specific bootloader configuration)
INCLUDES+=./configs/

# wolfBoot target header file
INCLUDES+=../configs/

# wolfBoot include directories
INCLUDES+=\
		$(SEARCH_wolfboot)/include/

# wolfssl include directories
INCLUDES+=\
		$(SEARCH_wolfboot)/lib/wolfssl/ \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfssl \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt \
		$(SEARCH_wolfboot)/lib/wolfssl/wolfcrypt/port/cypress

WOLFSSL_DEFINES=WOLFSSL_USER_SETTINGS WOLFTPM_USER_SETTINGS
WOLFBOOT_DEFINES=__WOLFBOOT \
		 WOLFBOOT_PARTITION_BOOT_ADDRESS=$(WOLFBOOT_PARTITION_BOOT_ADDRESS) \
		 WOLFBOOT_PARTITION_UPDATE_ADDRESS=$(WOLFBOOT_PARTITION_UPDATE_ADDRESS)

ifeq ($(PRINTF_ENABLED), 1)
WOLFBOOT_LOG_DEFINES+=PRINTF_ENABLED
endif

ifeq ($(WOLFBOOT_LOG_PRINTF), 1)
WOLFBOOT_LOG_DEFINES+=WOLFBOOT_LOG_PRINTF
endif

# Add additional defines to the build process (without a leading -D).
DEFINES+=$(WOLFSSL_DEFINES) $(WOLFBOOT_DEFINES) $(WOLFBOOT_LOG_DEFINES)

ifeq ($(DUALBANK_SWAP),1)
DEFINES+=WOLFBOOT_DUALBOOT
endif

# Changing platform auth is resulting in error from TPM. Probably error in wolfTPM side.
# Disable changing platform auth
DEFINES+=WOLFBOOT_TPM_NO_CHG_PLAT_AUTH 

# Enable programming external flash with programmers
DEFINES+=CY_ENABLE_XIP_PROGRAM

# Select softfp or hardfp floating point. Default is softfp.
VFP_SELECT=

# Additional / custom C compiler flags.
#
# NOTE: Includes and defines should use the INCLUDES and DEFINES variable
# above.
CFLAGS+=-Wno-error=incompatible-pointer-types

# If TPM or external flash is enabled, enable space optimizations to 
# fit the code into flash.
ifeq ($(WOLFTPM),1)
CFLAGS+=-Os
else ifeq ($(EXT_FLASH),1)
CFLAGS+=-Os
endif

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
LINKER_SCRIPT=$(MTB_TOOLS__TARGET_DIR)/COMPONENT_$(MTB_RECIPE__CORE)/TOOLCHAIN_$(TOOLCHAIN)/linker_wolfboot.$(MTB_RECIPE__SUFFIX_LS)

GEN_TARGET_PREBUILD=\
${MAKE} --always-make ../configs/target.h;\

# Will not regenerate keys if ML_DSA level is changed. 
# Manually do it with `make generate_keys` 
INITIAL_KEYSTORE_CREATE=\
	if [[ ! -f $(SEARCH_wolfboot)/tools/keytools/keygen || \
		! -f $(SEARCH_wolfboot)/tools/keytools/sign ]]; then \
		${MAKE} compile_keytools; \
	fi; \
	if [[ ! -f ./sources/keystore.c ]]; then \
		echo "Generating keystore.c..."; \
		${MAKE} generate_keys; \
	else \
		if [[ $$(grep ".key_type = AUTH_KEY_$(SIGN)" ./sources/keystore.c) == "" ]]; then \
			echo "WARNING: SIGN algorithm changed, Regenerating keystore."; \
			${MAKE} generate_keys; \
		fi; \
		echo "keystore.c exists."; \
	fi; \


# Custom pre-build commands to run.
PREBUILD=$(GEN_TARGET_PREBUILD) \
		$(INITIAL_KEYSTORE_CREATE) \

# Custom post-build commands to run.
POSTBUILD=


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

TARGET_H_TEMPLATE=$(SEARCH_wolfboot)/include/target.h.in
WOLFBOOT_TPM_PATCH=$(realpath ./sources/wolfboot_tpm_hal.patch)

# Generate target.h header file
../configs/target.h: $(CONFIG_FILE) ../common.mk
	@echo "Generating target.h from $(TARGET_H_TEMPLATE)"
	@cat $(TARGET_H_TEMPLATE) | \
	sed -e "s/@WOLFBOOT_PARTITION_SIZE@/$(WOLFBOOT_PARTITION_SIZE)/g" | \
	sed -e "s/@WOLFBOOT_SECTOR_SIZE@/$(WOLFBOOT_SECTOR_SIZE)/g" | \
	sed -e "s/@WOLFBOOT_PARTITION_BOOT_ADDRESS@/$(WOLFBOOT_PARTITION_BOOT_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_PARTITION_UPDATE_ADDRESS@/$(WOLFBOOT_PARTITION_UPDATE_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_PARTITION_SWAP_ADDRESS@/$(WOLFBOOT_PARTITION_SWAP_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_DTS_BOOT_ADDRESS@/$(WOLFBOOT_DTS_BOOT_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_DTS_UPDATE_ADDRESS@/$(WOLFBOOT_DTS_UPDATE_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_LOAD_ADDRESS@/$(WOLFBOOT_LOAD_ADDRESS)/g" | \
	sed -e "s/@WOLFBOOT_LOAD_DTS_ADDRESS@/$(WOLFBOOT_LOAD_DTS_ADDRESS)/g" \
		> $@

# Target to compile the keytools
compile_keytools:
	export PATH=$$PATH:$(GCC_BIN_PATH) && \
	cd $(SEARCH_wolfboot)/tools/keytools && \
	make clean && \
	make debug

# Generate keys
generate_keys:
	# If the keygen tool does not exist.
	if [[ ! -f $(SEARCH_wolfboot)/tools/keytools/keygen || \
		! -f $(SEARCH_wolfboot)/tools/keytools/sign ]]; then \
		${MAKE} compile_keytools; \
	fi

	if [[ ! -d $(KEYS_DIR) ]]; then \
		echo "Creating keys directory $(KEYS_DIR)"; \
		mkdir -p $(KEYS_DIR); \
	fi

	# Remove "--force" to have a prompt to decide whether existing keys should be overwritten or not.
	ML_DSA_LEVEL=$(ML_DSA_LEVEL) $(SEARCH_wolfboot)/tools/keytools/keygen --force \
		$(KEYGEN_OPTIONS) -g $(KEYS_DIR)/$(PRIVATE_KEY_NAME) -keystoreDir ./sources/

ifeq ($(WOLFTPM),1)
PROGRAM_KEYS?=0

ifeq ($(PROGRAM_KEYS),1)
CY_IGNORE+=./main.c \
		$(shell find . -name '*.c' -type f 2> /dev/null)

SOURCES+=./tools/tpm_nv_index_populate.c \
		 ./sources/keystore.c
else
CY_IGNORE+=./tools/tpm_nv_index_populate.c

endif

# Write the public key hashes into TPM NV indexes by programming application into PSoC6
tpm2_write_nvindexes_psoc6:
	echo "Building the program to write public key hashes into TPM NV indexes using PSoC6..."
	${MAKE} program_proj -j$$(nproc) PROGRAM_KEYS=1

	# Wait for standard timeout so that the program writes the data into TPM.
	sleep 5;

	echo "Completed writing into NV indexes. Make sure to check serial output for any errors."


# Write the public key hashes into TPM NV indexes, using /dev/tpm0 (linux & rpi)
tpm2_write_nvindexes:
	# Temporarily copy keystore.c into wolfboot directory
	cp ./sources/keystore.c $(SEARCH_wolfboot)/src/keystore.c
	cp $(CONFIG_FILE) $(SEARCH_wolfboot)/.config
	cp ../configs/target.h $(SEARCH_wolfboot)/include/target.h

	# Check if the tools is compiled
	if [[ ! -f $(SEARCH_wolfboot)/tools/tpm/rot ]]; then \
		cd $(SEARCH_wolfboot)/tools/tpm && \
		make rot VERBOSE=1; \
	fi

	# Write the public key hashes into TPM NV indexes
	$(SEARCH_wolfboot)/tools/tpm/rot \
		-nvbase=$(WOLFBOOT_TPM_KEYSTORE_NV_BASE) \
		-write \
		-auth=$(WOLFBOOT_TPM_KEYSTORE_AUTH);
	
	# Remove the temporary keystore.c file
	rm -f $(SEARCH_wolfboot)/src/keystore.c
	rm -f $(SEARCH_wolfboot)/.config
	rm -f $(SEARCH_wolfboot)/include/target.h
else
CY_IGNORE+=./tools/tpm_nv_index_populate.c
endif

# Replace the wolfboot TPM SPI driver with wolfTPM HAL driver.
wolfboot_hal_patch:
	cd $(SEARCH_wolfboot); \
	git apply --whitespace=nowarn $(WOLFBOOT_TPM_PATCH) > /dev/null 2>&1 ; \
	if [[ $$? -ne 0 ]]; then \
		git apply --whitespace=nowarn --check --reverse $(WOLFBOOT_TPM_PATCH) > /dev/null 2>&1; \
		if [[ $$? -ne 0 ]]; then \
			echo "Failed to apply the patch $(WOLFBOOT_TPM_PATCH)"; \
			exit 1; \
		else \
			echo "Patch $(WOLFBOOT_TPM_PATCH) is already applied."; \
		fi; \
	fi

include $(CY_TOOLS_DIR)/make/start.mk
