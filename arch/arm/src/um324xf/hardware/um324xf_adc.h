/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_adc.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_ADC_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_ADC_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* ADC0..ADC1 Register Offsets **********************************************/

#define UM324XF_ADC_ANCTRL_OFFSET    0x0000
#define UM324XF_ADC_DGCTRL_OFFSET    0x0004
#define UM324XF_ADC_CLKCTRL_OFFSET   0x0008
#define UM324XF_ADC_CHAVGCFG0_OFFSET 0x000c
#define UM324XF_ADC_CHAVGCFG1_OFFSET 0x0010
#define UM324XF_ADC_RGLCHCFG0_OFFSET 0x0014
#define UM324XF_ADC_RGLCHCFG1_OFFSET 0x0018
#define UM324XF_ADC_RGLCHCFG2_OFFSET 0x001c
#define UM324XF_ADC_RGLCHCFG3_OFFSET 0x0020
#define UM324XF_ADC_INJCHCFG_OFFSET  0x0024
#define UM324XF_ADC_CHDAT_OFFSET(n)  (0x0028 + ((n) * 4))
#define UM324XF_ADC_FIFO_OUT_OFFSET  0x0070
#define UM324XF_ADC_STAT_OFFSET      0x007c
#define UM324XF_ADC_INTSTAT_OFFSET   0x0080
#define UM324XF_ADC_INTEN_OFFSET     0x0084
#define UM324XF_ADC_MINTSTAT_OFFSET  0x0088

/* ANCTRL Bits */

#define ADC_ANCTRL_RGL_START         (1ul << 0) /* Write-1 command */
#define ADC_ANCTRL_INJ_START         (1ul << 1) /* Write-1 command */
#define ADC_ANCTRL_ADC_STOP          (1ul << 2) /* Write-1 command */
#define ADC_ANCTRL_POWER_ON          (1ul << 3)
#define ADC_ANCTRL_VREFP_VDDA        (0ul << 4)

/* DGCTRL Bits */

#define ADC_DGCTRL_ADCC_EN           (1ul << 0)
#define ADC_DGCTRL_RGL_MOD_SHIFT     (2)
#  define ADC_DGCTRL_RGL_SINGLE      (0ul << ADC_DGCTRL_RGL_MOD_SHIFT)
#  define ADC_DGCTRL_RGL_CONT        (1ul << ADC_DGCTRL_RGL_MOD_SHIFT)
#define ADC_DGCTRL_DATA_R_CLR        (1ul << 22)
#define ADC_DGCTRL_FIFO_EN           (1ul << 23)

/* CLKCTRL Bits */

#define ADC_CLKCTRL_PCLK_DIV_SHIFT   (0)
#define ADC_CLKCTRL_STABL_TIME_SHIFT (17)
#define ADC_CLKCTRL_SOC_WIDTH_SHIFT  (22)
#define ADC_CLKCTRL_CH_SWITCH_SHIFT  (24)

/* RGLCHCFG3 Sequence Length (0..19 -> 1..20 ranks) */

#define ADC_RGLCHCFG3_LENG_SHIFT     (10)

/* CHDAT Bits */

#define ADC_CHDAT_DATA_MASK          (0xffful)
#define ADC_CHDAT_DATA_VALID         (1ul << 16)

/* STAT & INTSTAT Bits (INTSTAT is W1C) */

#define ADC_STAT_IDLE_STATE          (1ul << 0)
#define ADC_INTSTAT_EORC             (1ul << 0)
#define ADC_INTSTAT_EOIC             (1ul << 1)
#define ADC_INTSTAT_ALL              (0x7ful)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_ADC_H */
