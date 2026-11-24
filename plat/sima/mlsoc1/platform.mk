
LOG_LEVEL := 40
#include common/fdt_wrappers.mk


GICV3_SUPPORT_GIC600		:=	1
GICV3_OVERRIDE_DISTIF_PWR_OPS	:=	1
include drivers/arm/gic/v3/gicv3.mk
include lib/xlat_tables_v2/xlat_tables.mk

PLAT_INCLUDES := -Iplat/sima/mlsoc1/include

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
				plat/sima/mlsoc1/sima_console.c  \
				plat/sima/mlsoc1/mlsoc1_bl1_setup.c  \
				plat/sima/mlsoc1/sima_mlsoc1_helper.S  \
				plat/sima/mlsoc1/sima_io.c  \
				plat/sima/mlsoc1/init_ddr_533MHz.c  \
				plat/sima/mlsoc1/init_ddr_800MHz.c  \
				plat/sima/mlsoc1/init_ddr_933MHz.c  \
				plat/sima/mlsoc1/init_ddr_zebu.c  \
				plat/sima/mlsoc1/phy_init.c  \
				plat/sima/mlsoc1/ddr_firmware.c  \
				plat/sima/mlsoc1/ddr.c  \
				drivers/io/io_fip.c				\
   				drivers/io/io_memmap.c				\
   				drivers/io/io_storage.c				\
				drivers/sima/mlsoc1/sima_mbox_io.c \
				${XLAT_TABLES_LIB_SRCS}

BL2_SOURCES += drivers/arm/sp805/sp805.c			\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c \
				lib/utils/mem_region.c				\
				drivers/io/io_semihosting.c			\
				plat/sima/mlsoc1/sima_mlsoc1_helper.S  \
				plat/sima/mlsoc1/sima_console.c  \
				drivers/ti/uart/aarch64/16550_console.S         \
				lib/semihosting/semihosting.c			\
				plat/sima/mlsoc1/sima_io.c  \
				lib/semihosting/${ARCH}/semihosting_call.S	\
				plat/sima/mlsoc1/mlsoc1_bl2_setup.c  \
   				drivers/io/io_memmap.c \
   				drivers/io/io_storage.c				\
				drivers/sima/mlsoc1/sima_mbox_io.c \
				common/desc_image_load.c \
				${XLAT_TABLES_LIB_SRCS}


BL31_SOURCES		+=	drivers/arm/cci/cci.c			\
				drivers/arm/sp805/sp805.c			\
				drivers/delay_timer/delay_timer.c		\
				drivers/delay_timer/generic_delay_timer.c \
				lib/utils/mem_region.c				\
				drivers/io/io_semihosting.c			\
				plat/sima/mlsoc1/sima_mlsoc1_helper.S  \
				drivers/ti/uart/aarch64/16550_console.S         \
				lib/semihosting/semihosting.c			\
				plat/sima/mlsoc1/sima_io.c  \
				lib/semihosting/${ARCH}/semihosting_call.S	\
				lib/cpus/aarch64/cortex_a65.S		\
				lib/cpus/aarch64/cortex_a65ae.S		\
				plat/sima/mlsoc1/sima_console.c  \
				plat/common/plat_psci_common.c  \
				common/desc_image_load.c \
   				drivers/io/io_memmap.c \
   				drivers/io/io_storage.c				\
				plat/sima/mlsoc1/mlsoc1_bl31_setup.c  \
				plat/common/plat_gicv3.c		\
				${GICV3_SOURCES} \
				${XLAT_TABLES_LIB_SRCS}

USE_COHERENT_MEM = 0
HW_ASSISTED_COHERENCY = 1
CTX_INCLUDE_AARCH32_REGS = 0
