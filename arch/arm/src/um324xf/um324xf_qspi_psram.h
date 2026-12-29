/****************************************************************************
 * arch/arm/src/um324xf/um324xf_qspi_psram.h
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

#ifndef __ARCH_ARM_SRC_UM324XF_UM324XF_QSPI_PSRAM_H
#define __ARCH_ARM_SRC_UM324XF_UM324XF_QSPI_PSRAM_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>
#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>
#include <nuttx/mm/mm.h>

/* Section placement helpers for explicitly opted-in slow PSRAM objects
 * (0x38180000..0x381fffff). Never place task stacks or general DMA buffers
 * in PSRAM; use the chunked tCEM-safe read helpers for reads > 128 bytes.
 */

#define UM324XF_PSRAM_DATA   __attribute__((section(".psram_data")))
#define UM324XF_PSRAM_BSS    __attribute__((section(".psram_bss")))
#define UM324XF_PSRAM_NOINIT __attribute__((section(".psram_noinit")))
#define UM324XF_SRAM2_DMA    __attribute__((section(".sram2")))

/* Maximum safe burst length for memory-mapped QSPI PSRAM reads so CS# stays
 * asserted well below the 8 us APS1604M tCEM DRAM self-refresh limit.
 */

#define UM324XF_PSRAM_TCEM_CHUNK_BYTES 128u

#ifndef __ASSEMBLY__

#ifdef __cplusplus
extern "C"
{
#endif

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

int um324xf_qspi_psram_init(bool preserve_contents);
void um324xf_qspicache_enable(void);
void um324xf_qspicache_flush(void);
void um324xf_qspi_wait_idle(void);
bool um324xf_qspi_psram_ready(void);

/* tCEM-safe 128-byte chunked memory transfer helpers for QSPI PSRAM */

void um324xf_psram_read(FAR void *dst_sram, FAR const void *src_psram,
                        size_t len);
void um324xf_psram_write(FAR void *dst_psram, FAR const void *src,
                         size_t len);
void um324xf_psram_memcpy(FAR void *dst, FAR const void *src, size_t len);

/* Isolated secondary QSPI PSRAM heap API (0x38180000..0x381fffff) */

#ifdef CONFIG_UM324XF_PSRAM_HEAP
void um324xf_psram_heap_initialize(void);
FAR struct mm_heap_s *um324xf_psram_get_heap(void);
FAR void *um324xf_psram_malloc(size_t size);
FAR void *um324xf_psram_zalloc(size_t size);
FAR void *um324xf_psram_calloc(size_t nmemb, size_t size);
FAR void *um324xf_psram_memalign(size_t alignment, size_t size);
void um324xf_psram_free(FAR void *mem);
struct mallinfo um324xf_psram_mallinfo(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __ASSEMBLY__ */
#endif /* __ARCH_ARM_SRC_UM324XF_UM324XF_QSPI_PSRAM_H */
