/*
 * Copyright (c) 2026, Sima ai. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * modalix TBBR platform glue: Root-of-Trust public key, non-volatile counters
 * and the mbedTLS scratch heap.
 *
 * The A65 chain of trust is anchored by a ROTPK *hash* that tRoot injects into
 * OCM shared memory before releasing the A65 - it is NOT held in fuses. This
 * deliberately makes A65 secure boot depend on tRoot: on a secure boot, if the
 * hand-off magic is absent, plat_get_rotpk_info() fails and no chain of trust
 * can be built. On a non-secure boot (tRoot's secure_boot flag is 0) the same
 * signed FIP is checked without the anchor (ROTPK_NOT_DEPLOYED).
 *
 * The OCM shmem layout (shmem_ocm_s) and SHMEM_OCM_ADDR are shared with the
 * rest of the modalix port via sima_io.h and kept byte-identical to troot
 * boot0/src/ocm.c.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <common/debug.h>
#include <drivers/auth/crypto_mod.h>	/* ROTPK_IS_HASH */
#include <lib/utils_def.h>
#include <plat/common/platform.h>	/* get_mbedtls_heap_helper */

#include <sima_io.h>			/* shmem_ocm_s, SHMEM_OCM_ADDR */

#define ROTPK_HANDOFF_MAGIC	0x4b544f52u	/* 'R','O','T','K' */
#define ROTPK_HASH_LEN		32U		/* SHA-256 */

/* A65 view of the tRoot<->A65 shared structure (OCM base is 0 on the A65, so
 * SHMEM_OCM_ADDR is used directly, exactly as the rest of the port does). */
#define SHMEM	((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))

/*
 * When ROTPK_IS_HASH is set, the TBBR cert framework expects the DER DigestInfo
 * of SHA-256(public key). Wrap the raw 32-byte hash from tRoot in the standard
 * SHA-256 DigestInfo prefix (same approach as plat/arm).
 */
static const unsigned char sha256_digestinfo_hdr[] = {
	0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48,
	0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20
};
static unsigned char rotpk_der[sizeof(sha256_digestinfo_hdr) + ROTPK_HASH_LEN];

int plat_get_rotpk_info(void *cookie, void **key_ptr, unsigned int *key_len,
			unsigned int *flags)
{
	(void)cookie;

	/*
	 * One TF-A build serves both flavours; tRoot decides which one a board
	 * is. A non-secure tRoot injects no ROTPK, so the chain is not anchored:
	 * every certificate is still parsed and signature-checked against its
	 * parent and every image against its hash, but the root key itself is
	 * not compared with anything. A stale ROTPK left in OCM by an earlier
	 * secure boot is deliberately ignored here. auth_mod logs the skip
	 * ("ROTPK is not deployed on platform") for every root certificate.
	 */
	if (get_secure_boot_status() == 0U) {
		*key_ptr = NULL;
		*key_len = 0U;
		*flags = ROTPK_NOT_DEPLOYED;
		return 0;
	}

	if (SHMEM->rotpk_valid != ROTPK_HANDOFF_MAGIC) {
		ERROR("ROTPK not injected by tRoot (magic=0x%x) - refusing boot\n",
		      SHMEM->rotpk_valid);
		return -1;
	}

	(void)memcpy(rotpk_der, sha256_digestinfo_hdr,
		     sizeof(sha256_digestinfo_hdr));
	(void)memcpy(rotpk_der + sizeof(sha256_digestinfo_hdr),
		     (const void *)SHMEM->rotpk_hash, ROTPK_HASH_LEN);

	*key_ptr = rotpk_der;
	*key_len = (unsigned int)sizeof(rotpk_der);
	*flags = ROTPK_IS_HASH;

	return 0;
}

/*
 * Non-volatile anti-rollback counters. PoC stubs (always 0). Production must
 * back these with eFuse counters, ideally tRoot-mediated like the ROTPK.
 */
int plat_get_nv_ctr(void *cookie, unsigned int *nv_ctr)
{
	(void)cookie;
	*nv_ctr = 0U;
	return 0;
}

int plat_set_nv_ctr(void *cookie, unsigned int nv_ctr)
{
	(void)cookie;
	(void)nv_ctr;
	return 0;	/* PoC: accept; production must persist + enforce monotonicity */
}

/*
 * tRoot stages the TBBR FIP in DRAM (ATF_LOAD_FIP) and publishes where it put
 * it via OCM. The A65 io_fip/io_memmap setup (sima_io.c) reads images + certs
 * straight from there, so it must be valid (rotpk_valid magic present) by the
 * time these are queried.
 */
uint64_t simaai_get_fip_base(void) { return SHMEM->fip_addr; }
uint64_t simaai_get_fip_size(void) { return SHMEM->fip_len; }

/* Scratch heap used by the mbedTLS crypto backend during cert verification. */
int plat_get_mbedtls_heap(void **heap_addr, size_t *heap_size)
{
	return get_mbedtls_heap_helper(heap_addr, heap_size);
}
