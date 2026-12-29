/****************************************************************************
 * arch/arm/src/um324xf/um324xf_dma.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_UM324XF_DMA_H
#define __ARCH_ARM_SRC_UM324XF_UM324XF_DMA_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>
#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>

#include "hardware/um324xf_dma.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Encoded DMA request specifier:
 *   bits [15:8] = controller index (0 = DMA0, 1 = DMA1)
 *   bits [7:0]  = hardware handshake request number (0..13)
 */

#define UM324XF_DMACHAN_SPEC(ctrl, req) ((((uint16_t)(ctrl) & 1u) << 8) | \
                                         ((uint16_t)(req) & 0xffu))
#define UM324XF_DMACHAN_CTRL(spec)      (((spec) >> 8) & 1u)
#define UM324XF_DMACHAN_REQ(spec)       ((spec) & 0xffu)

/* DMA callback event status flags */

#define UM324XF_DMA_INT_TFR             (1u << 0)
#define UM324XF_DMA_INT_BLOCK           (1u << 1)
#define UM324XF_DMA_INT_ERR             (1u << 2)

#ifndef __ASSEMBLY__

/****************************************************************************
 * Public Types
 ****************************************************************************/

typedef FAR void *DMA_HANDLE;
typedef CODE void (*dma_callback_t)(DMA_HANDLE handle, uint8_t status,
                                    FAR void *arg);

struct um324xf_dmacfg_s
{
  uint32_t paddr;      /* Peripheral register address */
  uint32_t maddr;      /* Memory buffer address */
  uint32_t ctl;        /* DMA_CTL width, increment, burst, and TT_FC bits */
  uint32_t cfg;        /* DMA_CFG priority and circular reload bits */
  uint16_t ntransfers; /* Number of source items (1..4095) */
};

#ifdef __cplusplus
extern "C"
{
#endif

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

void weak_function arm_dma_initialize(void);
DMA_HANDLE um324xf_dmachannel(uint16_t dmaspec);
void um324xf_dmafree(DMA_HANDLE handle);
void um324xf_dmasetup(DMA_HANDLE handle,
                      FAR const struct um324xf_dmacfg_s *cfg);
void um324xf_dmastart(DMA_HANDLE handle, dma_callback_t callback,
                      FAR void *arg, bool circular);
void um324xf_dmastop(DMA_HANDLE handle);
size_t um324xf_dmaresidual(DMA_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif /* __ASSEMBLY__ */
#endif /* __ARCH_ARM_SRC_UM324XF_UM324XF_DMA_H */
