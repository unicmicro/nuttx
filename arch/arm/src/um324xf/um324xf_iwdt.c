/****************************************************************************
 * arch/arm/src/um324xf/um324xf_iwdt.c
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
#include <nuttx/irq.h>

#include "arm_internal.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_iwdt.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define UM324XF_IWDT_CLK_HZ 32000ul /* Internal RCL nominal frequency */
#define IWDT_WRC_TIMEOUT    200000ul

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void um324xf_iwdt_wait_wrc(void)
{
  uint32_t timeout = IWDT_WRC_TIMEOUT;

  while ((getreg32(UM324XF_IWDT_CTRL) & IWDT_CTRL_WRC) == 0)
    {
      if (--timeout == 0)
        {
          break;
        }
    }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_iwdt_start
 *
 * Description:
 *   Enable and start the UM324xF Independent Watchdog (IWDT) with the given
 *   timeout in milliseconds.  Debug stall is enabled so SWD halts pause the
 *   counter rather than resetting the flight controller.
 *
 ****************************************************************************/

void um324xf_iwdt_start(uint32_t timeout_ms)
{
  irqstate_t flags;
  uint64_t ticks;
  uint32_t reload;

  if (timeout_ms == 0)
    {
      timeout_ms = 1u;
    }

  ticks = ((uint64_t)timeout_ms * UM324XF_IWDT_CLK_HZ) / 1000ull;
  if (ticks == 0)
    {
      ticks = 1ull;
    }
  else if (ticks > 0xffffffffull)
    {
      ticks = 0xffffffffull;
    }

  reload = (uint32_t)ticks;

  flags = enter_critical_section();

  /* Ungate IWDT clock and release IWDT reset in PMU (leave PMU unlocked) */

  putreg32(PMU_CPR_UNLOCK_KEY, UM324XF_PMU_CPR);
  modifyreg32(UM324XF_PMU_RCLCR, 1ul << 0, 0);
  modifyreg32(UM324XF_PMU_FCCR, 0, PMU_FCCR_IWDTEN);
  modifyreg32(UM324XF_PMU_FRCR, PMU_FRCR_IWDTRST, 0);

  /* Unlock IWDT registers */

  putreg32(IWDT_LOCK_UNLOCK_KEY, UM324XF_IWDT_LOCK);
  um324xf_iwdt_wait_wrc();

  /* Pause IWDT counter during Cortex-M4 SWD debug halt, DIV = /1 */

  putreg32(IWDT_STALL_EN, UM324XF_IWDT_STALL);

  /* Program reload value and wait for cross-domain synchronization */

  putreg32(reload, UM324XF_IWDT_LOAD);
  um324xf_iwdt_wait_wrc();

  /* Clear any stale carry/interrupt before enabling reset generation */

  putreg32(1ul, UM324XF_IWDT_CLR);

  /* Enable counter + system reset on first overflow */

  putreg32(IWDT_CTRL_INTEN | IWDT_CTRL_RSTEN | IWDT_CTRL_RST_ONE,
           UM324XF_IWDT_CTRL);
  um324xf_iwdt_wait_wrc();

  /* Re-lock IWDT registers */

  putreg32(IWDT_LOCK_LOCK_KEY, UM324XF_IWDT_LOCK);

  leave_critical_section(flags);
}

/****************************************************************************
 * Name: um324xf_iwdt_pet
 *
 * Description:
 *   Service (feed) the Independent Watchdog by unlocking IWDT_LOCK, writing
 *   IWDT_CLR to reload IWDT_CNT from IWDT_LOAD, and re-locking IWDT_LOCK.
 *
 ****************************************************************************/

void um324xf_iwdt_pet(void)
{
  irqstate_t flags = enter_critical_section();

  putreg32(IWDT_LOCK_UNLOCK_KEY, UM324XF_IWDT_LOCK);
  putreg32(1ul, UM324XF_IWDT_CLR);
  putreg32(IWDT_LOCK_LOCK_KEY, UM324XF_IWDT_LOCK);

  leave_critical_section(flags);
}
