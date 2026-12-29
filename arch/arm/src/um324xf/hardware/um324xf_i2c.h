/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_i2c.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_I2C_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_I2C_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* I2C0..I2C2 Register Offsets (DesignWare APB I2C, 4-entry FIFOs) **********/

#define UM324XF_I2C_CR_OFFSET          0x0000
#define UM324XF_I2C_TAR_OFFSET         0x0004
#define UM324XF_I2C_SAR_OFFSET         0x0008
#define UM324XF_I2C_DATACMD_OFFSET     0x0010
#define UM324XF_I2C_SSSCLHCNT_OFFSET   0x0014
#define UM324XF_I2C_SSSCLLCNT_OFFSET   0x0018
#define UM324XF_I2C_FSSCLHCNT_OFFSET   0x001c
#define UM324XF_I2C_FSSCLLCNT_OFFSET   0x0020
#define UM324XF_I2C_ISR_OFFSET         0x002c
#define UM324XF_I2C_INTMASK_OFFSET     0x0030
#define UM324XF_I2C_RAWISR_OFFSET      0x0034
#define UM324XF_I2C_RXTL_OFFSET        0x0038
#define UM324XF_I2C_TXTL_OFFSET        0x003c
#define UM324XF_I2C_CLR_OFFSET         0x0040 /* Read-to-clear all */
#define UM324XF_I2C_CLRRXUNDER_OFFSET  0x0044
#define UM324XF_I2C_CLRRXOVER_OFFSET   0x0048
#define UM324XF_I2C_CLRTXOVER_OFFSET   0x004c
#define UM324XF_I2C_CLRRDREQ_OFFSET    0x0050
#define UM324XF_I2C_CLRTXABRT_OFFSET   0x0054 /* Read un-flushes TX FIFO */
#define UM324XF_I2C_CLRRXDONE_OFFSET   0x0058
#define UM324XF_I2C_CLRACTIVITY_OFFSET 0x005c
#define UM324XF_I2C_CLRSTOPDET_OFFSET  0x0060
#define UM324XF_I2C_CLRSTARTDET_OFFSET 0x0064
#define UM324XF_I2C_CLRGENCALL_OFFSET  0x0068
#define UM324XF_I2C_EN_OFFSET          0x006c
#define UM324XF_I2C_SR_OFFSET          0x0070
#define UM324XF_I2C_TXFLR_OFFSET       0x0074
#define UM324XF_I2C_RXFLR_OFFSET       0x0078
#define UM324XF_I2C_SDAHOLD_OFFSET     0x007c
#define UM324XF_I2C_TXABRTSRC_OFFSET   0x0080 /* Undocumented in struct */
#define UM324XF_I2C_DMACR_OFFSET       0x0088
#define UM324XF_I2C_DMATDLR_OFFSET     0x008c
#define UM324XF_I2C_DMARDLR_OFFSET     0x0090
#define UM324XF_I2C_SDASETUP_OFFSET    0x0094
#define UM324XF_I2C_ENSR_OFFSET        0x009c
#define UM324XF_I2C_FSSPKLEN_OFFSET    0x00a0
#define UM324XF_I2C_SMBUSISR_OFFSET    0x00c8
#define UM324XF_I2C_SMBUSMASK_OFFSET   0x00cc /* Resets to 0x1ff; write 0 */
#define UM324XF_I2C_CLRSMBUS_OFFSET    0x00d4 /* Write-1-to-clear 0x1ff */

#define UM324XF_I2C_FIFO_DEPTH         4

/* Control Register (CR) */

#define I2C_CR_MASTER_MODE             (1ul << 0)
#define I2C_CR_SPEED_SHIFT             (1)
#define I2C_CR_SPEED_MASK              (3ul << I2C_CR_SPEED_SHIFT)
#  define I2C_CR_SPEED_STD             (1ul << I2C_CR_SPEED_SHIFT)
#  define I2C_CR_SPEED_FAST            (2ul << I2C_CR_SPEED_SHIFT)
#define I2C_CR_10ADDR_SLAVE            (1ul << 3)
#define I2C_CR_10ADDR_MASTER           (1ul << 4)
#define I2C_CR_RESTART_EN              (1ul << 5)
#define I2C_CR_SLAVE_DISABLE           (1ul << 6)
#define I2C_CR_TX_EMPTY_CTRL           (1ul << 8)

/* Data / Command Register (DATACMD) */

#define I2C_DATACMD_DATA_MASK          (0xfful)
#define I2C_DATACMD_READ               (1ul << 8)
#define I2C_DATACMD_STOP               (1ul << 9)
#define I2C_DATACMD_RESTART            (1ul << 10)

/* Interrupt Status / Mask (ISR / INTMASK / RAWISR; 1 in INTMASK = enabled) */

#define I2C_INT_RX_UNDER               (1ul << 0)
#define I2C_INT_RX_OVER                (1ul << 1)
#define I2C_INT_RX_FULL                (1ul << 2)
#define I2C_INT_TX_OVER                (1ul << 3)
#define I2C_INT_TX_EMPTY               (1ul << 4)
#define I2C_INT_RD_REQ                 (1ul << 5)
#define I2C_INT_TX_ABRT                (1ul << 6)
#define I2C_INT_RX_DONE                (1ul << 7)
#define I2C_INT_ACTIVITY               (1ul << 8)
#define I2C_INT_STOP_DET               (1ul << 9)
#define I2C_INT_START_DET              (1ul << 10)
#define I2C_INT_GEN_CALL               (1ul << 11)

/* Enable / Status (EN / SR / ENSR) */

#define I2C_EN_ENABLE                  (1ul << 0)
#define I2C_EN_ABORT                   (1ul << 1)
#define I2C_ENSR_IC_EN                 (1ul << 0)

#define I2C_SR_ACTIVITY                (1ul << 0)
#define I2C_SR_TFNF                    (1ul << 1)
#define I2C_SR_TFE                     (1ul << 2)
#define I2C_SR_RFNE                    (1ul << 3)
#define I2C_SR_RFF                     (1ul << 4)
#define I2C_SR_MST_ACTIVITY            (1ul << 5)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_I2C_H */
