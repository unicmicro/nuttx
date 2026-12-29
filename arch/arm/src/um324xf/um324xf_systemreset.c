/****************************************************************************
 * arch/arm/src/um324xf/um324xf_systemreset.c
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

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>
#include <stdint.h>
#include <nuttx/arch.h>

#include "nvic.h"
#include "arm_internal.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void up_systemreset(void)
{
  uint32_t regval;

  /* Issue Cortex-M4 SYSRESETREQ */

  regval  = getreg32(NVIC_AIRCR);
  regval &= ~NVIC_AIRCR_VECTKEY_MASK;
  regval |= (NVIC_AIRCR_VECTKEY | NVIC_AIRCR_SYSRESETREQ);
  __asm__ __volatile__ ("dsb" ::: "memory");
  putreg32(regval, NVIC_AIRCR);
  __asm__ __volatile__ ("dsb" ::: "memory");

  for (; ; )
    {
      __asm__ __volatile__ ("nop");
    }
}
