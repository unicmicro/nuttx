/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_spi.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_SPI_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_SPI_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* SPI0..SPI3 Register Offsets **********************************************/

#define UM324XF_SPI_TXREG_OFFSET    0x0000
#define UM324XF_SPI_RXREG_OFFSET    0x0004
#define UM324XF_SPI_CSTAT_OFFSET    0x0008
#define UM324XF_SPI_INTSTAT_OFFSET  0x000c
#define UM324XF_SPI_MINTSTAT_OFFSET 0x0010
#define UM324XF_SPI_INTEN_OFFSET    0x0014
#define UM324XF_SPI_INTCLR_OFFSET   0x0018
#define UM324XF_SPI_GCTL_OFFSET     0x001c
#define UM324XF_SPI_CCTL_OFFSET     0x0020
#define UM324XF_SPI_SPBRG_OFFSET    0x0024
#define UM324XF_SPI_RXDNR_OFFSET    0x0028
#define UM324XF_SPI_TXDNR_OFFSET    0x002c
#define UM324XF_SPI_SCSR_OFFSET     0x0030

/* Current Status Register (CSTAT) */

#define SPI_CSTAT_TXEPT             (1ul << 0) /* TXFIFO + shift reg empty */
#define SPI_CSTAT_RXAVL             (1ul << 1) /* >= 1 item in RXFIFO */
#define SPI_CSTAT_TXFULL            (1ul << 2) /* TXFIFO full (8 entries) */
#define SPI_CSTAT_RXAVL_4BYTE       (1ul << 3) /* >= 4 items in RXFIFO */

/* Interrupt Flags / Mask / Clear (INTSTAT / MINTSTAT / INTEN / INTCLR) */

#define SPI_INT_TX                  (1ul << 0)
#define SPI_INT_RX                  (1ul << 1)
#define SPI_INT_UNDERRUN            (1ul << 2)
#define SPI_INT_RXOERR              (1ul << 3)
#define SPI_INT_RXMATCH             (1ul << 4)
#define SPI_INT_RXFIFO_FULL         (1ul << 5)
#define SPI_INT_TXEPT               (1ul << 6)
#define SPI_INT_TXMATCH             (1ul << 7)
#define SPI_INT_ALL                 (0xfful)

/* Global Control Register (GCTL) */

#define SPI_GCTL_EN                 (1ul << 0)
#define SPI_GCTL_INT_EN             (1ul << 1)
#define SPI_GCTL_MM                 (1ul << 2) /* 1 = Master mode */
#define SPI_GCTL_TXEN               (1ul << 3)
#define SPI_GCTL_RXEN               (1ul << 4)
#define SPI_GCTL_RXTLF_SHIFT        (5)
#define SPI_GCTL_RXTLF_MASK         (3ul << SPI_GCTL_RXTLF_SHIFT)
#define SPI_GCTL_TXTLF_SHIFT        (7)
#define SPI_GCTL_TXTLF_MASK         (3ul << SPI_GCTL_TXTLF_SHIFT)
#define SPI_GCTL_DMAMODE            (1ul << 9)
#define SPI_GCTL_CSN_SEL            (1ul << 10) /* 0 = Software SCSR */
#define SPI_GCTL_BIDIRMODE          (1ul << 11)
#define SPI_GCTL_HALF_DIR           (1ul << 12)

/* Common Control Register (CCTL) */

#define SPI_CCTL_CKPH               (1ul << 0) /* CPHA */
#define SPI_CCTL_CKPL               (1ul << 1) /* CPOL */
#define SPI_CCTL_TI_MOD             (1ul << 2)
#define SPI_CCTL_TXEDGE             (1ul << 3)
#define SPI_CCTL_RXEDGE             (1ul << 4)
#define SPI_CCTL_LSBFE              (1ul << 5) /* 1 = LSB first */
#define SPI_CCTL_TX_STITCH          (1ul << 6)
#define SPI_CCTL_RX_STITCH          (1ul << 7)
#define SPI_CCTL_SPILEN_SHIFT       (8)
#define SPI_CCTL_SPILEN_MASK        (0x1ful << SPI_CCTL_SPILEN_SHIFT)
#define SPI_CCTL_SPILEN(bits)       (((uint32_t)((bits) - 1) & 0x1ful) << SPI_CCTL_SPILEN_SHIFT)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_SPI_H */
