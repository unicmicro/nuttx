/****************************************************************************
 * arch/arm/src/um324xf/hardware/um324xf_tim.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_TIM_H
#define __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_TIM_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "hardware/um324xf_memorymap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* TIM0..TIM13 Register Offsets (All 14 timers have 32-bit CNT/ARR/CCRx) ****/

#define UM324XF_TIM_CR1_OFFSET    0x0000
#define UM324XF_TIM_CR2_OFFSET    0x0004
#define UM324XF_TIM_SMCR_OFFSET   0x0008
#define UM324XF_TIM_DIER_OFFSET   0x000c
#define UM324XF_TIM_SR_OFFSET     0x0010 /* R/W0C: write 0 to clear flags */
#define UM324XF_TIM_EGR_OFFSET    0x0014 /* Write-only */
#define UM324XF_TIM_CCMR1_OFFSET  0x0018
#define UM324XF_TIM_CCMR2_OFFSET  0x001c
#define UM324XF_TIM_CCER_OFFSET   0x0020
#define UM324XF_TIM_CNT_OFFSET    0x0024
#define UM324XF_TIM_PSC_OFFSET    0x0028
#define UM324XF_TIM_ARR_OFFSET    0x002c
#define UM324XF_TIM_RCR_OFFSET    0x0030
#define UM324XF_TIM_CCR1_OFFSET   0x0034
#define UM324XF_TIM_CCR2_OFFSET   0x0038
#define UM324XF_TIM_CCR3_OFFSET   0x003c
#define UM324XF_TIM_CCR4_OFFSET   0x0040
#define UM324XF_TIM_BDTR_OFFSET   0x0044
#define UM324XF_TIM_DCR_OFFSET    0x0048
#define UM324XF_TIM_DMAR_OFFSET   0x004c

/* CR1 Bits */

#define TIM_CR1_CEN               (1ul << 0)
#define TIM_CR1_UDIS              (1ul << 1)
#define TIM_CR1_URS               (1ul << 2)
#define TIM_CR1_OPM               (1ul << 3)
#define TIM_CR1_DIR               (1ul << 4)
#define TIM_CR1_CMS_SHIFT         (5)
#define TIM_CR1_CMS_MASK          (3ul << TIM_CR1_CMS_SHIFT)
#define TIM_CR1_ARPE              (1ul << 7)
#define TIM_CR1_CKD_SHIFT         (8)
#define TIM_CR1_CKD_MASK          (3ul << TIM_CR1_CKD_SHIFT)

/* CR2 Bits */

#define TIM_CR2_CCDS              (1ul << 3)
#define TIM_CR2_MMS_SHIFT         (4)
#define TIM_CR2_MMS_MASK          (7ul << TIM_CR2_MMS_SHIFT)
#define TIM_CR2_TI1S              (1ul << 7)

/* SMCR Bits */

#define TIM_SMCR_SMS_SHIFT        (0)
#define TIM_SMCR_SMS_MASK         (7ul << TIM_SMCR_SMS_SHIFT)
#define TIM_SMCR_TS_SHIFT         (4)
#define TIM_SMCR_TS_MASK          (7ul << TIM_SMCR_TS_SHIFT)
#  define TIM_SMCR_TS_ITR0        (0ul << TIM_SMCR_TS_SHIFT)
#  define TIM_SMCR_TS_TI1F_ED     (4ul << TIM_SMCR_TS_SHIFT)

/* DIER Bits (Note: bits 16..19 are CCxOF_DISABLE, 1 = disabled!) */

#define TIM_DIER_UIE              (1ul << 0)
#define TIM_DIER_CC1IE            (1ul << 1)
#define TIM_DIER_CC2IE            (1ul << 2)
#define TIM_DIER_CC3IE            (1ul << 3)
#define TIM_DIER_CC4IE            (1ul << 4)
#define TIM_DIER_COMIE            (1ul << 5)
#define TIM_DIER_TIE              (1ul << 6)
#define TIM_DIER_BIE              (1ul << 7)
#define TIM_DIER_UDE              (1ul << 8)
#define TIM_DIER_CC1DE            (1ul << 9)
#define TIM_DIER_CC2DE            (1ul << 10)
#define TIM_DIER_CC3DE            (1ul << 11)
#define TIM_DIER_CC4DE            (1ul << 12)
#define TIM_DIER_CCOF_DISABLE_ALL (0xful << 16)

/* SR Bits (Write 0 to clear!) */

#define TIM_SR_UIF                (1ul << 0)
#define TIM_SR_CC1IF              (1ul << 1)
#define TIM_SR_CC2IF              (1ul << 2)
#define TIM_SR_CC3IF              (1ul << 3)
#define TIM_SR_CC4IF              (1ul << 4)
#define TIM_SR_COMIF              (1ul << 5)
#define TIM_SR_TIF                (1ul << 6)
#define TIM_SR_BIF                (1ul << 7)
#define TIM_SR_CC1OF              (1ul << 9)
#define TIM_SR_CC2OF              (1ul << 10)
#define TIM_SR_CC3OF              (1ul << 11)
#define TIM_SR_CC4OF              (1ul << 12)

/* EGR Bits (Write-only) */

#define TIM_EGR_UG                (1ul << 0)
#define TIM_EGR_CC1G              (1ul << 1)
#define TIM_EGR_CC2G              (1ul << 2)
#define TIM_EGR_CC3G              (1ul << 3)
#define TIM_EGR_CC4G              (1ul << 4)
#define TIM_EGR_COMG              (1ul << 5)
#define TIM_EGR_TG                (1ul << 6)
#define TIM_EGR_BG                (1ul << 7)

/* CCMR1 / CCMR2 Output Compare & Input Capture Helpers */

#define TIM_CCMR_CCS_OUTPUT       (0ul)
#define TIM_CCMR_CCS_IC_TI1       (1ul)
#define TIM_CCMR_CCS_IC_TI2       (2ul)
#define TIM_CCMR_CCS_IC_TRC       (3ul)

#define TIM_CCMR_OCPE             (1ul << 3)
#define TIM_CCMR_OCM_SHIFT        (4)
#define TIM_CCMR_OCM_MASK         (7ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_FROZEN     (0ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_TOGGLE     (3ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_FORCE_LOW  (4ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_FORCE_HIGH (5ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_PWM1       (6ul << TIM_CCMR_OCM_SHIFT)
#  define TIM_CCMR_OCM_PWM2       (7ul << TIM_CCMR_OCM_SHIFT)

/* CCER Bits (4 bits per channel) */

#define TIM_CCER_CC1E             (1ul << 0)
#define TIM_CCER_CC1P             (1ul << 1)
#define TIM_CCER_CC1NE            (1ul << 2)
#define TIM_CCER_CC1NP            (1ul << 3)
#define TIM_CCER_CC2E             (1ul << 4)
#define TIM_CCER_CC2P             (1ul << 5)
#define TIM_CCER_CC3E             (1ul << 8)
#define TIM_CCER_CC3P             (1ul << 9)
#define TIM_CCER_CC4E             (1ul << 12)
#define TIM_CCER_CC4P             (1ul << 13)

/* BDTR Bits (Required on TIM0 and TIM7) */

#define TIM_BDTR_OSSI             (1ul << 10)
#define TIM_BDTR_OSSR             (1ul << 11)
#define TIM_BDTR_BKE              (1ul << 12)
#define TIM_BDTR_BKP              (1ul << 13)
#define TIM_BDTR_AOE              (1ul << 14)
#define TIM_BDTR_MOE              (1ul << 15)

/* DCR Bits */

#define TIM_DCR_DBA_SHIFT         (0)
#define TIM_DCR_DBL_SHIFT         (8)

#endif /* __ARCH_ARM_SRC_UM324XF_HARDWARE_UM324XF_TIM_H */
