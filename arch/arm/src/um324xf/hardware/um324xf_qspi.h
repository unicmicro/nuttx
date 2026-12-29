/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_qspi.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_QSPI_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_QSPI_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* QSPI Register Addresses (APB3 0x40e02000; clock gate in RCM_AHBCKENR) ****/

#define UM324XF_QSPI_CR        (UM324XF_QSPI_BASE + 0x0000)
#define UM324XF_QSPI_DRIR      (UM324XF_QSPI_BASE + 0x0004)
#define UM324XF_QSPI_DWIR      (UM324XF_QSPI_BASE + 0x0008)
#define UM324XF_QSPI_DDLR      (UM324XF_QSPI_BASE + 0x000c)
#define UM324XF_QSPI_RDCR      (UM324XF_QSPI_BASE + 0x0010)
#define UM324XF_QSPI_DSCR      (UM324XF_QSPI_BASE + 0x0014)
#define UM324XF_QSPI_WCR       (UM324XF_QSPI_BASE + 0x0038)
#define UM324XF_QSPI_IFR       (UM324XF_QSPI_BASE + 0x0040)
#define UM324XF_QSPI_IMR       (UM324XF_QSPI_BASE + 0x0044)
#define UM324XF_QSPI_WPCR      (UM324XF_QSPI_BASE + 0x0058)
#define UM324XF_QSPI_FCR       (UM324XF_QSPI_BASE + 0x0090)
#define UM324XF_QSPI_FCAR      (UM324XF_QSPI_BASE + 0x0094)
#define UM324XF_QSPI_FCRLR     (UM324XF_QSPI_BASE + 0x00a0)
#define UM324XF_QSPI_FCRHR     (UM324XF_QSPI_BASE + 0x00a4)

/* QSPI_CR Bits */

#define QSPI_CR_EN             (1ul << 0)
#define QSPI_CR_CPOL           (1ul << 1)
#define QSPI_CR_CPHA           (1ul << 2)
#define QSPI_CR_DAC_EN         (1ul << 7)
#define QSPI_CR_BAUD_SHIFT     (19)
#define QSPI_CR_BAUD_MASK      (0xful << QSPI_CR_BAUD_SHIFT)
#  define QSPI_CR_BAUD_DIV4    (0x1ul << QSPI_CR_BAUD_SHIFT) /* 84 MHz @ 336 MHz */
#  define QSPI_CR_BAUD_DIV14   (0x6ul << QSPI_CR_BAUD_SHIFT) /* 24 MHz @ 336 MHz */
#  define QSPI_CR_BAUD_DIV32   (0xful << QSPI_CR_BAUD_SHIFT) /* 10.5 MHz @ 336 MHz */
#define QSPI_CR_IDLES          (1ul << 31)

/* QSPI_DRIR Bits (Note: IMODE is global for DAC + STIG!) */

#define QSPI_DRIR_RINST_SHIFT  (0)
#define QSPI_DRIR_IMODE_SHIFT  (8)
#define QSPI_DRIR_IMODE_MASK   (3ul << QSPI_DRIR_IMODE_SHIFT)
#  define QSPI_IMODE_1LINE     (0ul << QSPI_DRIR_IMODE_SHIFT)
#  define QSPI_IMODE_4LINES    (2ul << QSPI_DRIR_IMODE_SHIFT)
#define QSPI_DRIR_ADMODE_4L    (2ul << 12)
#define QSPI_DRIR_DMODE_4L     (2ul << 16)
#define QSPI_DRIR_DCYC_SHIFT   (24)

/* QSPI_DWIR Bits */

#define QSPI_DWIR_WINST_SHIFT  (0)
#define QSPI_DWIR_WELD         (1ul << 8) /* 1 = Disable automatic WREN 0x06 */
#define QSPI_DWIR_ADMODE_4L    (2ul << 12)
#define QSPI_DWIR_DMODE_4L     (2ul << 16)

/* QSPI_DDLR / RDCR / DSCR / WCR / IFR / FCR Bits */

#define QSPI_DDLR_CSDA_SHIFT   (24)

#define QSPI_RDCR_RSVD0        (1ul << 0) /* Must always stay 1 */
#define QSPI_RDCR_DLYR_SHIFT   (1)
#define QSPI_RDCR_SMES_FALLING (0ul << 5)

#define QSPI_DSCR_ADSIZE_3B    (2ul << 0)
#define QSPI_DSCR_PASIZE_SHIFT (4)
#define QSPI_DSCR_BKSIZE_64K   (16ul << 16)

#define QSPI_WCR_PDIS          (1ul << 14) /* 1 = Disable status polling */
#define QSPI_IFR_ALL           (0x3ffeul)

#define QSPI_FCR_CMDT          (1ul << 0)  /* Trigger STIG command */
#define QSPI_FCR_CMDS          (1ul << 1)  /* STIG command busy */
#define QSPI_FCR_ADNUM_3B      (2ul << 16)
#define QSPI_FCR_ADDR_EN       (1ul << 19)
#define QSPI_FCR_RDNUM_2B      (1ul << 20)
#define QSPI_FCR_RD_EN         (1ul << 23)
#define QSPI_FCR_OPCODE_SHIFT  (24)

/* APS1604M-3SQR PSRAM Commands & Identification */

#define APS1604M_CMD_RSTEN     0x66ul
#define APS1604M_CMD_RST       0x99ul
#define APS1604M_CMD_RDID      0x9ful
#define APS1604M_CMD_EQIO      0x35ul
#define APS1604M_CMD_RSTQIO    0xf5ul
#define APS1604M_CMD_QREAD     0xebul
#define APS1604M_CMD_QWRITE    0x38ul
#define APS1604M_KNOWN_GOOD_ID 0x5d0dul

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_QSPI_H */
