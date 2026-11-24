
LOG_LEVEL := 40
#include common/fdt_wrappers.mk


GICV3_SUPPORT_GIC600		:=	1
GICV3_OVERRIDE_DISTIF_PWR_OPS	:=	1
include drivers/arm/gic/v3/gicv3.mk
include lib/xlat_tables_v2/xlat_tables.mk

PLAT_INCLUDES := -Iplat/sima/modalix/include

# The DDR bring-up sources are shared verbatim with u-boot, where this is a
# Kconfig symbol. Nothing defined it here, so every
# `#if defined(CONFIG_TARGET_MODALIX)` block in simaai_ddrphy_init.c compiled
# out - including the sima_ddr_parallel_scrub() call that is now the only
# writer of PCTRL=1 (the scrubber rework stripped it from seq4). DDR trained
# and reported PASSED with every DDRC AXI port still disabled.
CONFIG_TARGET_MODALIX := 1
$(eval $(call add_define,CONFIG_TARGET_MODALIX))

BL1_SOURCES += drivers/arm/smmu/smmu_v3.c  \
				drivers/arm/sp805/sp805.c			\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c \
				drivers/io/io_semihosting.c			\
				drivers/ti/uart/aarch64/16550_console.S         \
				lib/semihosting/semihosting.c			\
				lib/semihosting/${ARCH}/semihosting_call.S	\
				lib/cpus/aarch64/cortex_a65.S		\
				lib/cpus/aarch64/cortex_a65ae.S		\
				plat/sima/modalix/sima_console.c  \
				plat/sima/modalix/modalix_bl1_setup.c  \
				plat/sima/modalix/sima_modalix_helper.S  \
				plat/sima/modalix/dvt.c  \
				plat/sima/modalix/hhhl.c  \
				plat/sima/modalix/som.c  \
				plat/sima/modalix/vdk.c  \
				plat/sima/modalix/kontron.c  \
				plat/sima/modalix/emulation.c  \
				plat/sima/modalix/board_info.c  \
				plat/sima/modalix/sima_io.c  \
				plat/sima/modalix/ddr_phy_debug_modalix.c  \
				plat/sima/modalix/init_ddr_modalix.c  \
				plat/sima/modalix/init_ddr_modalix_zebu.c  \
				plat/sima/modalix/phy_init.c  \
				plat/sima/modalix/firmware_ddr_modalix.c  \
				plat/sima/modalix/simaai_ddrphy_init.c  \
				plat/sima/modalix/simaai_ddr_utils.c  \
				plat/sima/modalix/ddr_tuning.c  \
				plat/sima/modalix/qb_firmware_ddr_modalix.c  \
				plat/sima/modalix/qb_init_ddr_modalix.c  \
				plat/sima/modalix/qb_reg_list.c  \
				drivers/io/io_fip.c				\
   				drivers/io/io_memmap.c				\
   				drivers/io/io_storage.c				\
				drivers/sima/modalix/sima_mbox_io.c \
				${XLAT_TABLES_LIB_SRCS}

BL2_SOURCES += drivers/arm/sp805/sp805.c			\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c \
				lib/utils/mem_region.c				\
				drivers/io/io_semihosting.c			\
				plat/sima/modalix/sima_modalix_helper.S  \
				plat/sima/modalix/sima_console.c  \
				drivers/ti/uart/aarch64/16550_console.S         \
				lib/semihosting/semihosting.c			\
				plat/sima/modalix/sima_io.c  \
				lib/semihosting/${ARCH}/semihosting_call.S	\
				plat/sima/modalix/modalix_bl2_setup.c  \
   				drivers/io/io_fip.c				\
   				drivers/io/io_memmap.c \
   				drivers/io/io_storage.c				\
				drivers/sima/modalix/sima_mbox_io.c \
				common/desc_image_load.c \
				lib/optee/optee_utils.c \
				${XLAT_TABLES_LIB_SRCS}


BL31_SOURCES		+=	drivers/arm/cci/cci.c			\
				drivers/arm/sp805/sp805.c			\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c \
				lib/utils/mem_region.c				\
				drivers/io/io_semihosting.c			\
				plat/sima/modalix/sima_modalix_helper.S  \
				drivers/ti/uart/aarch64/16550_console.S         \
				lib/semihosting/semihosting.c			\
				plat/sima/modalix/sima_io.c  \
				lib/semihosting/${ARCH}/semihosting_call.S	\
				lib/cpus/aarch64/cortex_a65.S		\
				lib/cpus/aarch64/cortex_a65ae.S		\
				plat/sima/modalix/sima_console.c  \
				plat/common/plat_psci_common.c  \
				common/desc_image_load.c \
   				drivers/io/io_memmap.c \
   				drivers/io/io_storage.c				\
				plat/sima/modalix/modalix_bl31_setup.c  \
				plat/common/plat_gicv3.c		\
				${GICV3_SOURCES} \
				${XLAT_TABLES_LIB_SRCS}

USE_COHERENT_MEM = 0
HW_ASSISTED_COHERENCY = 1
CTX_INCLUDE_AARCH32_REGS = 0

# --- Trusted Board Boot (TBBR) ------------------------------------------------
# TF-A does not pull in the authentication framework just because TBBR is
# enabled: the platform makefile must add the auth/crypto/img-parser modules,
# the chain-of-trust descriptors and a crypto backend itself. Mirrors
# plat/arm/common/arm_common.mk. The build flags come from the Yocto recipe; the
# ROTPK anchor, NV counters and mbedTLS heap come from modalix_rotpk.c.
ifneq (${TRUSTED_BOARD_BOOT},0)

    AUTH_SOURCES	:=	drivers/auth/auth_mod.c			\
				drivers/auth/crypto_mod.c		\
				drivers/auth/img_parser_mod.c		\
				drivers/auth/tbbr/tbbr_cot_common.c

    BL1_SOURCES		+=	${AUTH_SOURCES}				\
				drivers/auth/tbbr/tbbr_cot_bl1.c	\
				bl1/tbbr/tbbr_img_desc.c		\
				plat/common/tbbr/plat_tbbr.c		\
				plat/sima/modalix/modalix_rotpk.c

    BL2_SOURCES		+=	${AUTH_SOURCES}				\
				drivers/auth/tbbr/tbbr_cot_bl2.c	\
				plat/common/tbbr/plat_tbbr.c		\
				plat/sima/modalix/modalix_rotpk.c

    # mbedTLS X.509 image parser + crypto backend. Each .mk includes
    # mbedtls_common.mk (guarded), appends to MBEDTLS_SOURCES (which bl1/bl2.mk
    # fold into the image sources) and builds libmbedtls via MAKE_LIB.
    include drivers/auth/mbedtls/mbedtls_x509.mk
    include drivers/auth/mbedtls/mbedtls_crypto.mk

endif
