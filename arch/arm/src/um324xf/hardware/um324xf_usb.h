/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_usb.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_USB_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_USB_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* USB Full-Speed Device Controller Register Addresses **********************/

#define UM324XF_USB_WORKINGMODE     (UM324XF_USB_BASE + 0x0000)
#define UM324XF_USB_EPCSR(ep)       (UM324XF_USB_BASE + 0x0004 + ((ep) * 4))
#define UM324XF_USB_ADDR            (UM324XF_USB_BASE + 0x0018)
#define UM324XF_USB_SETUP03DATA     (UM324XF_USB_BASE + 0x001c)
#define UM324XF_USB_SETUP47DATA     (UM324XF_USB_BASE + 0x0020)
#define UM324XF_USB_EPADDR          (UM324XF_USB_BASE + 0x0024)
#define UM324XF_USB_CURRENTPID      (UM324XF_USB_BASE + 0x0028)
#define UM324XF_USB_FRAMENUM        (UM324XF_USB_BASE + 0x002c)
#define UM324XF_USB_STATUSDETCNT    (UM324XF_USB_BASE + 0x0034)
#define UM324XF_USB_EPSENDBN(ep)    (UM324XF_USB_BASE + 0x0040 + ((ep) * 4))
#define UM324XF_USB_EPFIFO(ep)      (UM324XF_USB_BASE + 0x0100 + ((ep) * 4))
#define UM324XF_USB_EPMEM(ep)       (UM324XF_USB_BASE + 0x0200 + ((ep) * 0x40))
#define UM324XF_USB_INTSTATRAW      (UM324XF_USB_BASE + 0xffe4)
#define UM324XF_USB_INTEN           (UM324XF_USB_BASE + 0xffe8)
#define UM324XF_USB_INTCLR          (UM324XF_USB_BASE + 0xfff0)

#define UM324XF_USB_NEP             5  /* EP0..EP4 */
#define UM324XF_USB_MAXPACKET       64 /* Fixed 64-byte buffer per EP */

/* WORKINGMODE Bits */

#define USB_WORKINGMODE_FULLSPEED   (1ul << 0)
#define USB_WORKINGMODE_SUSPEND     (1ul << 1)
#define USB_WORKINGMODE_FORCE_RST   (1ul << 2)
#define USB_WORKINGMODE_BUS_AUTORST (1ul << 3)
#define USB_WORKINGMODE_DPPU        (1ul << 4)
#define USB_WORKINGMODE_DPPU_LO     (1ul << 6)
#define USB_WORKINGMODE_CONNECT     (USB_WORKINGMODE_DPPU | USB_WORKINGMODE_DPPU_LO)
#define USB_WORKINGMODE_REMOTE_WKUP (1ul << 20)
#define USB_WORKINGMODE_TOK_NOEOP   (1ul << 23)
#define USB_WORKINGMODE_DAT_NOEOP   (1ul << 24)

/* EPNCSR Bits (Always strip ACTION_MASK before writing back!) */

#define USB_EPCSR_RX_COUNT_MASK     (0xfful << 0)
#define USB_EPCSR_EN                (1ul << 8)
#define USB_EPCSR_FIFOCLR           (1ul << 9)  /* Write-1-to-act */
#define USB_EPCSR_DATA_START        (1ul << 10) /* Write-1-to-act */
#define USB_EPCSR_RECEIVED_DONE     (1ul << 11) /* Write-1-to-act */
#define USB_EPCSR_SEND_STALL        (1ul << 12) /* One-shot EP0, level EP1..4 */
#define USB_EPCSR_SEND_STALL_DONE   (1ul << 13) /* Write-1-to-clear */
#define USB_EPCSR_IN_TOG_VAL        (1ul << 14)
#define USB_EPCSR_IN_TOG_EN         (1ul << 15) /* Write-1-to-act */
#define USB_EPCSR_OUT_TOG_VAL       (1ul << 16)
#define USB_EPCSR_OUT_TOG_WANT      (1ul << 17)
#define USB_EPCSR_OUT_TOG_EN        (1ul << 18) /* Write-1-to-act */
#define USB_EPCSR_OUT_TOG_ERR       (1ul << 19)
#define USB_EPCSR_RECEIVED_ACK      (1ul << 24) /* Read-only */

#define USB_EPNCSR_ACTION_MASK      (USB_EPCSR_FIFOCLR | \
                                     USB_EPCSR_DATA_START | \
                                     USB_EPCSR_RECEIVED_DONE | \
                                     USB_EPCSR_SEND_STALL_DONE | \
                                     USB_EPCSR_IN_TOG_EN | \
                                     USB_EPCSR_OUT_TOG_EN)
#define USB_EP0CSR_ACTION_MASK      (USB_EPNCSR_ACTION_MASK | \
                                     USB_EPCSR_SEND_STALL)

/* INTSTATRAW / INTEN / INTCLR Shared Bit Positions */

#define USB_INT_BUS_RESET           (1ul << 0)
#define USB_INT_SUSPEND             (1ul << 1)
#define USB_INT_RESUME              (1ul << 2)
#define USB_INT_SOF                 (1ul << 3)
#define USB_INT_SETUPTOK            (1ul << 4)
#define USB_INT_SUDAV               (1ul << 5)
#define USB_INT_EP_IN(ep)           (1ul << (6 + ((ep) * 3)))
#define USB_INT_EP_OUT(ep)          (1ul << (7 + ((ep) * 3)))
#define USB_INT_EP_ACK(ep)          (1ul << (8 + ((ep) * 3)))
#define USB_INT_SETADDR             (1ul << 22)
#define USB_INT_EP_IN_HSERR(ep)     (1ul << (25 + (ep)))
#define USB_INT_ALL                 0xfffffffful

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_USB_H */
