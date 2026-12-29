/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_can.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_CAN_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_CAN_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* CAN0..CAN1 Register Offsets (32-bit word accesses only) ******************/

#define UM324XF_CAN_CONFIG0_OFFSET  0x0000 /* [7:0]MR [15:8]CMR [23:16]SR [31:24]ISR */
#define UM324XF_CAN_CONFIG1_OFFSET  0x0004 /* [7:0]IMR [12:8]RMC [31:16]BTR0/1 */
#define UM324XF_CAN_TXBUF_OFFSET    0x0008 /* Auto-incrementing TX window */
#define UM324XF_CAN_RXBUF_OFFSET    0x000c /* Auto-incrementing RX FIFO window */
#define UM324XF_CAN_ACR_OFFSET      0x0010 /* Acceptance Code */
#define UM324XF_CAN_AMR_OFFSET      0x0014 /* Acceptance Mask (1 = don't care) */
#define UM324XF_CAN_ERRCR_OFFSET    0x0018 /* ECC, RXERR, TXERR, ALC */

/* CONFIG0 Bits: NEVER do raw RMW on CONFIG0 without masking to MODE_MASK! */

#define CAN_CONFIG0_AFM             (1ul << 0)  /* 1 = Single filter, 0 = Dual */
#define CAN_CONFIG0_LOM             (1ul << 1)  /* Listen-only mode */
#define CAN_CONFIG0_RM              (1ul << 2)  /* Reset mode */
#define CAN_CONFIG0_MODE_MASK       (CAN_CONFIG0_AFM | CAN_CONFIG0_LOM | CAN_CONFIG0_RM)
#define CAN_CONFIG0_RXF_CLR         (1ul << 7)  /* Self-clearing RX FIFO reset */

#define CAN_CONFIG0_AT              (1ul << 9)  /* Abort transmission (WO) */
#define CAN_CONFIG0_TR              (1ul << 10) /* Transmission request (WO) */

#define CAN_CONFIG0_BS              (1ul << 16) /* Bus-Off status (RO) */
#define CAN_CONFIG0_ES              (1ul << 17) /* Error warning status (RO) */
#define CAN_CONFIG0_TS              (1ul << 18) /* Transmit status (RO) */
#define CAN_CONFIG0_RS              (1ul << 19) /* Receive status (RO) */
#define CAN_CONFIG0_TBS             (1ul << 21) /* TX buffer free (RO) */
#define CAN_CONFIG0_DSO             (1ul << 22) /* Data overrun status (RO) */
#define CAN_CONFIG0_RBS             (1ul << 23) /* RX buffer status (RO) */

#define CAN_CONFIG0_DOI             (1ul << 24) /* Data overrun IRQ (W1C) */
#define CAN_CONFIG0_BEI             (1ul << 25) /* Bus error IRQ (W1C) */
#define CAN_CONFIG0_TI              (1ul << 26) /* TX IRQ & TX ptr rewind (W1C) */
#define CAN_CONFIG0_RI              (1ul << 27) /* RX IRQ & RX frame ack (W1C) */
#define CAN_CONFIG0_EPI             (1ul << 28) /* Error passive IRQ (W1C) */
#define CAN_CONFIG0_EWI             (1ul << 29) /* Error warning/bus-off (W1C) */
#define CAN_CONFIG0_ALI             (1ul << 30) /* Arbitration lost IRQ (W1C) */
#define CAN_CONFIG0_ISR_ALL         (0x7ful << 24)

/* CONFIG1 Bits (safe for RMW) */

#define CAN_CONFIG1_DOIM            (1ul << 0)
#define CAN_CONFIG1_BEIM            (1ul << 1)
#define CAN_CONFIG1_TIM             (1ul << 2)
#define CAN_CONFIG1_RIM             (1ul << 3)
#define CAN_CONFIG1_EPIM            (1ul << 4)
#define CAN_CONFIG1_EWIM            (1ul << 5)
#define CAN_CONFIG1_ALIM            (1ul << 6)
#define CAN_CONFIG1_IMR_MASK        (0x7ful << 0)

#define CAN_CONFIG1_RMC_SHIFT       (8)
#define CAN_CONFIG1_RMC_MASK        (0x1ful << CAN_CONFIG1_RMC_SHIFT)

#define CAN_CONFIG1_BRP_SHIFT       (16)
#define CAN_CONFIG1_BRP_MASK        (0x3ful << CAN_CONFIG1_BRP_SHIFT)
#define CAN_CONFIG1_SJW_SHIFT       (22)
#define CAN_CONFIG1_SJW_MASK        (0x3ul << CAN_CONFIG1_SJW_SHIFT)
#define CAN_CONFIG1_TSEG1_SHIFT     (24)
#define CAN_CONFIG1_TSEG1_MASK      (0xful << CAN_CONFIG1_TSEG1_SHIFT)
#define CAN_CONFIG1_TSEG2_SHIFT     (28)
#define CAN_CONFIG1_TSEG2_MASK      (0x7ul << CAN_CONFIG1_TSEG2_SHIFT)
#define CAN_CONFIG1_SAM             (1ul << 31)
#define CAN_CONFIG1_BTR_MASK        (0xffff0000ul)

/* ERRCR Bits */

#define CAN_ERRCR_BER               (1ul << 0)
#define CAN_ERRCR_STFER             (1ul << 1)
#define CAN_ERRCR_CRCER             (1ul << 2)
#define CAN_ERRCR_FRMER             (1ul << 3)
#define CAN_ERRCR_ACKER             (1ul << 4)
#define CAN_ERRCR_EDIR              (1ul << 5) /* 1 = RX error, 0 = TX error */
#define CAN_ERRCR_TXWRN             (1ul << 6)
#define CAN_ERRCR_RXWRN             (1ul << 7)
#define CAN_ERRCR_RXERR_SHIFT       (8)
#define CAN_ERRCR_TXERR_SHIFT       (16)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_CAN_H */
