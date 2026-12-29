/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_dma.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_DMA_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_DMA_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* DMA0 / DMA1 Per-Channel Offsets (stride = 0x58, 8 channels per DMA) ******/

#define UM324XF_DMA_CH_STRIDE           0x0058
#define UM324XF_DMA_CH_OFFSET(ch)       ((ch) * UM324XF_DMA_CH_STRIDE)

#define UM324XF_DMA_CH_SAR_OFFSET       0x0000
#define UM324XF_DMA_CH_DAR_OFFSET       0x0008
#define UM324XF_DMA_CH_CTL_OFFSET       0x0018
#define UM324XF_DMA_CH_CTLH_OFFSET      0x001c
#define UM324XF_DMA_CH_CFG_OFFSET       0x0040
#define UM324XF_DMA_CH_CFGH_OFFSET      0x0044

/* DMA Common Register Offsets **********************************************/

#define UM324XF_DMA_RAWTFR_OFFSET       0x02c0
#define UM324XF_DMA_RAWBLOCK_OFFSET     0x02c8
#define UM324XF_DMA_RAWSRCTRAN_OFFSET   0x02d0
#define UM324XF_DMA_RAWDSTTRAN_OFFSET   0x02d8
#define UM324XF_DMA_RAWERR_OFFSET       0x02e0
#define UM324XF_DMA_STATUSTFR_OFFSET    0x02e8
#define UM324XF_DMA_STATUSBLOCK_OFFSET  0x02f0
#define UM324XF_DMA_STATUSSRCT_OFFSET   0x02f8
#define UM324XF_DMA_STATUSDSTT_OFFSET   0x0300
#define UM324XF_DMA_STATUSERR_OFFSET    0x0308
#define UM324XF_DMA_MASKTFR_OFFSET      0x0310
#define UM324XF_DMA_MASKBLOCK_OFFSET    0x0318
#define UM324XF_DMA_MASKSRCTRAN_OFFSET  0x0320
#define UM324XF_DMA_MASKDSTTRAN_OFFSET  0x0328
#define UM324XF_DMA_MASKERR_OFFSET      0x0330
#define UM324XF_DMA_CLEARTFR_OFFSET     0x0338
#define UM324XF_DMA_CLEARBLOCK_OFFSET   0x0340
#define UM324XF_DMA_CLEARSRCT_OFFSET    0x0348
#define UM324XF_DMA_CLEARDSTT_OFFSET    0x0350
#define UM324XF_DMA_CLEARERR_OFFSET     0x0358
#define UM324XF_DMA_STATUSINT_OFFSET    0x0360
#define UM324XF_DMA_CFGREG_OFFSET       0x0398
#define UM324XF_DMA_CHENREG_OFFSET      0x03a0

/* Write-enable helper for CHENREG and MASK* registers (bit + (bit << 8)) ***/

#define UM324XF_DMA_WE_SET(mask)        ((((uint32_t)(mask)) << 8) | ((uint32_t)(mask)))
#define UM324XF_DMA_WE_CLR(mask)        (((uint32_t)(mask)) << 8)

/* CTL Register Bits */

#define DMA_CTL_INT_EN                  (1ul << 0)
#define DMA_CTL_DST_WIDTH_SHIFT         (1)
#  define DMA_CTL_DST_WIDTH_8           (0ul << DMA_CTL_DST_WIDTH_SHIFT)
#  define DMA_CTL_DST_WIDTH_16          (1ul << DMA_CTL_DST_WIDTH_SHIFT)
#  define DMA_CTL_DST_WIDTH_32          (2ul << DMA_CTL_DST_WIDTH_SHIFT)
#define DMA_CTL_SRC_WIDTH_SHIFT         (4)
#  define DMA_CTL_SRC_WIDTH_8           (0ul << DMA_CTL_SRC_WIDTH_SHIFT)
#  define DMA_CTL_SRC_WIDTH_16          (1ul << DMA_CTL_SRC_WIDTH_SHIFT)
#  define DMA_CTL_SRC_WIDTH_32          (2ul << DMA_CTL_SRC_WIDTH_SHIFT)
#define DMA_CTL_DINC_SHIFT              (7)
#  define DMA_CTL_DINC_INC              (0ul << DMA_CTL_DINC_SHIFT)
#  define DMA_CTL_DINC_DEC              (1ul << DMA_CTL_DINC_SHIFT)
#  define DMA_CTL_DINC_FIXED            (2ul << DMA_CTL_DINC_SHIFT)
#define DMA_CTL_SINC_SHIFT              (9)
#  define DMA_CTL_SINC_INC              (0ul << DMA_CTL_SINC_SHIFT)
#  define DMA_CTL_SINC_DEC              (1ul << DMA_CTL_SINC_SHIFT)
#  define DMA_CTL_SINC_FIXED            (2ul << DMA_CTL_SINC_SHIFT)
#define DMA_CTL_DST_MSIZE_SHIFT         (11)
#  define DMA_CTL_DST_MSIZE_1           (0ul << DMA_CTL_DST_MSIZE_SHIFT)
#  define DMA_CTL_DST_MSIZE_4           (1ul << DMA_CTL_DST_MSIZE_SHIFT)
#define DMA_CTL_SRC_MSIZE_SHIFT         (14)
#  define DMA_CTL_SRC_MSIZE_1           (0ul << DMA_CTL_SRC_MSIZE_SHIFT)
#  define DMA_CTL_SRC_MSIZE_4           (1ul << DMA_CTL_SRC_MSIZE_SHIFT)
#define DMA_CTL_TT_FC_SHIFT             (20)
#  define DMA_CTL_TT_M2M                (0ul << DMA_CTL_TT_FC_SHIFT)
#  define DMA_CTL_TT_M2P                (1ul << DMA_CTL_TT_FC_SHIFT)
#  define DMA_CTL_TT_P2M                (2ul << DMA_CTL_TT_FC_SHIFT)
#  define DMA_CTL_TT_P2P                (3ul << DMA_CTL_TT_FC_SHIFT)

#define DMA_CTLH_BLOCK_TS_MASK          (0xffful)

/* CFG & CFGH Register Bits (bit 20 limits AHB burst to avoid starvation) */

#define DMA_CFG_PRIOR_SHIFT             (5)
#define DMA_CFG_CH_SUSP                 (1ul << 8)
#define DMA_CFG_FIFO_EMPTY              (1ul << 9)
#define DMA_CFG_HS_SEL_DST_SW           (1ul << 10)
#define DMA_CFG_HS_SEL_SRC_SW           (1ul << 11)
#define DMA_CFG_MAX_ABRST_1             (1ul << 20)
#define DMA_CFG_RELOAD_SRC              (1ul << 30)
#define DMA_CFG_RELOAD_DST              (1ul << 31)

#define DMA_CFGH_FIFO_MODE              (1ul << 1)
#define DMA_CFGH_PROTCTL_DEFAULT        (1ul << 2)
#define DMA_CFGH_SRC_PER_SHIFT          (7)
#define DMA_CFGH_DEST_PER_SHIFT         (11)

#define DMA_CFGREG_DMA_EN               (1ul << 0)

/* Peripheral Handshake Numbers *********************************************/

/* DMA0 Handshakes */

#define UM324XF_DMA0_REQ_SPI1_RX        3
#define UM324XF_DMA0_REQ_SPI1_TX        4
#define UM324XF_DMA0_REQ_SPI2_RX        0
#define UM324XF_DMA0_REQ_SPI2_TX        5
#define UM324XF_DMA0_REQ_TIM3_CH3       7
#define UM324XF_DMA0_REQ_TIM3_CH4       8
#define UM324XF_DMA0_REQ_TIM3_UP        6
#define UM324XF_DMA0_REQ_TIM12_CH1      8
#define UM324XF_DMA0_REQ_TIM12_CH2      9
#define UM324XF_DMA0_REQ_TIM12_CH3      10
#define UM324XF_DMA0_REQ_TIM12_CH4      11
#define UM324XF_DMA0_REQ_TIM12_UP       12

/* DMA1 Handshakes */

#define UM324XF_DMA1_REQ_SPI0_RX        0
#define UM324XF_DMA1_REQ_SPI0_TX        3
#define UM324XF_DMA1_REQ_SPI3_RX        8
#define UM324XF_DMA1_REQ_SPI3_TX        9
#define UM324XF_DMA1_REQ_TIM0_CH2       6
#define UM324XF_DMA1_REQ_TIM0_UP        5
#define UM324XF_DMA1_REQ_ADC0           4

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_DMA_H */
