/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_iwdt.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_IWDT_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_IWDT_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* IWDT Register Addresses (APB0 0x40b06000; clock gate in PMU_FCCR) ********/

#define UM324XF_IWDT_LOAD     (UM324XF_IWDT_BASE + 0x0000)
#define UM324XF_IWDT_CNT      (UM324XF_IWDT_BASE + 0x0004)
#define UM324XF_IWDT_CTRL     (UM324XF_IWDT_BASE + 0x0008)
#define UM324XF_IWDT_CLR      (UM324XF_IWDT_BASE + 0x000c)
#define UM324XF_IWDT_INTRAW   (UM324XF_IWDT_BASE + 0x0010)
#define UM324XF_IWDT_MINTS    (UM324XF_IWDT_BASE + 0x0014)
#define UM324XF_IWDT_STALL    (UM324XF_IWDT_BASE + 0x0018)
#define UM324XF_IWDT_LOCK     (UM324XF_IWDT_BASE + 0x001c)

#define IWDT_LOCK_UNLOCK_KEY  0x1acce551ul
#define IWDT_LOCK_LOCK_KEY    0x00000001ul

#define IWDT_CTRL_INTEN       (1ul << 0)
#define IWDT_CTRL_RSTEN       (1ul << 1)
#define IWDT_CTRL_RST_ONE     (1ul << 2)  /* 1 = reset on first overflow */
#define IWDT_CTRL_WRC         (1ul << 31) /* 1 = write complete */

#define IWDT_STALL_EN         (1ul << 8)  /* 1 = pause counter on debug halt */
#define IWDT_STALL_DIV_SHIFT  (16)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_IWDT_H */
