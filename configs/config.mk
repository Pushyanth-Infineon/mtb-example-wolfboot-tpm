ARCH?=ARM
TARGET?=psoc6
SIGN?=ML_DSA
HASH?=SHA256
DEBUG?=1
VTOR?=1
NO_ASM?=0

# External Flash Support
EXT_FLASH?=0
SPI_FLASH?=0
QSPI_FLASH?=0
OCTOSPI_FLASH?=0

# Additional Features
NO_XIP?=0
UART_FLASH?=0
ALLOW_DOWNGRADE?=0

# PSoC6 supports subsequent writes to non-programmed bits in the same row
NVM_FLASH_WRITEONCE?=0
WOLFBOOT_VERSION?=0
V?=0
SPMATH?=1
RAM_CODE?=0
DUALBANK_SWAP?=0
PKA?=0
FLAGS_INVERT?=1
PSOC6_CRYPTO?=1

# Delta Updates (uncomment to enable)
# DELTA_UPDATES?=1
# DELTA_BLOCK_SIZE?=1024

# TPM Support (only ECC, RSA are supported for now)
# WOLFTPM?=1
# WOLFBOOT_TPM_VERIFY?=1
# WOLFBOOT_TPM_KEYSTORE?=1
# WOLFBOOT_TPM_KEYSTORE_NV_BASE?=0x1400200
# WOLFBOOT_TPM_KEYSTORE_AUTH?=TestAuth

# # Measured Boot Support (requires WOLFTPM)
# MEASURED_BOOT?=1
# MEASURED_PCR_A?=16

# Memory Configurations
# Default Flash and SRAM starting addresses
START_OF_FLASH=0x10000000
START_OF_SRAM=0x08000000

# Bootloader size
WOLFBOOT_BOOTLOADER_SIZE:=0x20000

# Image header size (VTOR register must be 1024-byte aligned)
IMAGE_HEADER_SIZE:=1024

# Sector size for swap operations (ROW_SIZE * 8 = 4KB)
WOLFBOOT_SECTOR_SIZE:=0x1000

# ML-DSA Signature Configuration
ifeq ($(SIGN),ML_DSA)
# ML-DSA configuration examples:
#
# Category 2:
# ML_DSA_LEVEL=2
# IMAGE_SIGNATURE_SIZE=2420
# IMAGE_HEADER_SIZE=8192
# WOLFBOOT_SECTOR_SIZE=0x2000
#
# Category 3:
ML_DSA_LEVEL=3
IMAGE_SIGNATURE_SIZE=3309
IMAGE_HEADER_SIZE=8192
WOLFBOOT_SECTOR_SIZE=0x2000
#
# Category 5:
# ML_DSA_LEVEL=5
# IMAGE_SIGNATURE_SIZE=4627
# IMAGE_HEADER_SIZE=12288
# WOLFBOOT_SECTOR_SIZE=0x3000
endif

SUPPORTED_TARGETS:=APP_CY8CPROTO-062-4343W APP_CY8CEVAL-062S2 APP_CY8CPROTO-062S2-43439 APP_CY8CKIT-062S2-43012 APP_CY8CPROTO-062S2-AI

# Target-Specific Memory Configuration
ifeq ($(findstring $(TARGET),$(SUPPORTED_TARGETS)),$(TARGET))
    FLASH_SIZE:=0x200000  # 2MB flash
    SRAM_SIZE=0x100000    # 1MB SRAM
else
    $(error "TARGET: $(TARGET) is not supported!")
endif


# Size of RAM to be reserved for system use (at the end of RAM)
SYS_USE_RAM_SIZE=0x800

ORIGIN_OF_SRAM:=$(START_OF_SRAM)
CM0P_APP_SRAM_SIZE:=0xC800

CM4_APP_SRAM_START:=$(shell expr $$(( $(START_OF_SRAM) + $(CM0P_APP_SRAM_SIZE) )))
CM4_APP_SRAM_SIZE:=$(shell expr $$(( $(SRAM_SIZE) - $(SYS_USE_RAM_SIZE) - $(CM0P_APP_SRAM_SIZE) )))

# Check if the CM4 ram start is 1024 byte aligned for VTOR register.
ifneq ($(shell expr $$(( $(CM4_APP_SRAM_START) % 1024))), 0)
    $(error "The CM4 SRAM start address is not 1024 byte aligned.")
endif

# Enable erasing multiple sectors at once.
FLASH_MULTI_SECTOR_ERASE?=1

ifeq ($(DUALBANK_SWAP) $(EXT_FLASH),0 0)
    # Normal mode: split remaining flash between BOOT and UPDATE partitions
    CM4_APP_FLASH_SIZE:=$(shell echo $$(( ($(FLASH_SIZE) - $(WOLFBOOT_BOOTLOADER_SIZE) - $(WOLFBOOT_SECTOR_SIZE)) / 2 )))
    WOLFBOOT_PARTITION_SIZE:=$(CM4_APP_FLASH_SIZE)
    WOLFBOOT_PARTITION_BOOT_ADDRESS:=$(shell expr $$(( $(START_OF_FLASH) + $(WOLFBOOT_BOOTLOADER_SIZE) )))
    WOLFBOOT_PARTITION_UPDATE_ADDRESS:=$(shell expr $$(( $(WOLFBOOT_PARTITION_BOOT_ADDRESS) + $(WOLFBOOT_PARTITION_SIZE) )))
    # Use the last sector/subsector for swap operations. 
    WOLFBOOT_PARTITION_SWAP_ADDRESS?=$(shell expr $$(( $(WOLFBOOT_PARTITION_UPDATE_ADDRESS) + $(WOLFBOOT_PARTITION_SIZE) )))
else ifeq ($(DUALBANK_SWAP) $(EXT_FLASH),1 0)
    # Dual bank mode: no swap sector needed, use half flash for app
    CM4_APP_FLASH_SIZE:=$(shell echo $$(( $(FLASH_SIZE) / 2 - $(WOLFBOOT_BOOTLOADER_SIZE) )))
    FLASH_BANK2_BASE:=0x12000000
    WOLFBOOT_PARTITION_SIZE:=$(CM4_APP_FLASH_SIZE)
    WOLFBOOT_PARTITION_BOOT_ADDRESS:=$(shell expr $$(( $(START_OF_FLASH) + $(WOLFBOOT_BOOTLOADER_SIZE) )))
    WOLFBOOT_PARTITION_UPDATE_ADDRESS?=$(shell expr $$(( $(FLASH_BANK2_BASE) + $(WOLFBOOT_BOOTLOADER_SIZE) )))
    # SWAP not needed in Dual bank mode
    WOLFBOOT_PARTITION_SWAP_ADDRESS=0
else ifeq ($(DUALBANK_SWAP) $(EXT_FLASH),0 1)
    NO_SWAP_EXT=1
    FLAGS_HOME=1
    # Memory configurations for external flash
    EXT_FLASH_BASE_ADDRESS:=0x18000000
    # Use all remaining internal flash after leaving for bootloader and swap.
    CM4_APP_FLASH_SIZE:=$(shell echo $$(( $(FLASH_SIZE) - $(WOLFBOOT_BOOTLOADER_SIZE) - $(WOLFBOOT_SECTOR_SIZE) )))
    WOLFBOOT_PARTITION_SIZE:=$(CM4_APP_FLASH_SIZE)
    WOLFBOOT_PARTITION_BOOT_ADDRESS:=$(shell expr $$(( $(START_OF_FLASH) + $(WOLFBOOT_BOOTLOADER_SIZE) )))
    WOLFBOOT_PARTITION_UPDATE_ADDRESS=$(EXT_FLASH_BASE_ADDRESS)
    # Use the last sector/subsector for swap operations. 
    WOLFBOOT_PARTITION_SWAP_ADDRESS?=$(shell expr $$(( $(WOLFBOOT_PARTITION_BOOT_ADDRESS) + $(WOLFBOOT_PARTITION_SIZE) )))
else
    $(error "EXT_FLASH and DUALBANK_SWAP cannot be enabled simultaneously. Set DUALBANK_SWAP=0")
endif

# For wolfBoot_printf
PRINTF_ENABLED?=1
WOLFBOOT_LOG_PRINTF?=1
