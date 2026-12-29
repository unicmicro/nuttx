/****************************************************************************
 * arch/arm/src/um324xf/um324xf_mpuinit.c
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

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>

#include <stdint.h>
#include <stdbool.h>

#include "arm_internal.h"
#include "mpu.h"
#include "chip.h"
#include "um324xf_mpuinit.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

#ifdef CONFIG_ARM_MPU
static void um324xf_mpu_set_region(uintptr_t base, uint8_t l2size,
                                   uint32_t srd, uint32_t attr)
{
  unsigned int region = mpu_allocregion();

  putreg32(region, MPU_RNR);
  putreg32((base & MPU_RBAR_ADDR_MASK) | region | MPU_RBAR_VALID, MPU_RBAR);
  putreg32(MPU_RASR_ENABLE | MPU_RASR_SIZE_LOG2(l2size) | srd | attr,
           MPU_RASR);
}
#endif

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void um324xf_mpuinitialize(void)
{
#ifdef CONFIG_ARM_MPU
  mpu_reset();

#ifdef CONFIG_UM324XF_MPU_PSRAM_PROTECT
  /* Region 0: Lock QSPI PSRAM Cold-Code backing window
   * Base: 0x38000000, Size: 2 MB (2^21), 8 x 256 KB subregions.
   * Subregions 0..5 enabled (1536 KB = 0x38000000..0x3817ffff),
   * Subregions 6..7 disabled (0x38180000..0x381fffff).
   * Attributes: Read-Only + Execute-Never (code executes via 0x00080000).
   */

  um324xf_mpu_set_region(UM324XF_QSPI_MEM_BASE, 21,
                         MPU_RASR_SRD_6 | MPU_RASR_SRD_7,
                         MPU_RASR_TEX_NOR | MPU_RASR_C |
                         MPU_RASR_AP_RORO | MPU_RASR_XN);

  /* Region 1: Isolate QSPI PSRAM Data partition
   * Base: 0x38180000 (512 KB aligned), Size: 512 KB (2^19).
   * Attributes: Normal Non-Cacheable Read/Write + Execute-Never.
   */

  um324xf_mpu_set_region(UM324XF_PSRAM_DATA_BASE, 19, 0,
                         MPU_RASR_TEX_NOR | MPU_RASR_AP_RWRW | MPU_RASR_XN);
#endif

  /* Region 2: Streaming DMA SRAM2
   * Base: 0x20028000 (32 KB aligned), Size: 32 KB (2^15).
   * Attributes: Normal Non-Cacheable Shareable Read/Write + Execute-Never.
   */

  um324xf_mpu_set_region(UM324XF_SRAM2_BASE, 15, 0,
                         MPU_RASR_TEX_NOR | MPU_RASR_S |
                         MPU_RASR_AP_RWRW | MPU_RASR_XN);

  /* Enable MPU with privileged default background map enabled */

  mpu_control(true, false, true);
#endif
}
