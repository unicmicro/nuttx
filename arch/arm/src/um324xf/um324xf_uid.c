/****************************************************************************
 * arch/arm/src/um324xf/um324xf_uid.c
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

#include "arm_internal.h"
#include "chip.h"
#include "um324xf_uid.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void um324xf_get_uniqueid(uint8_t uniqueid[16])
{
  int i;

  /* 128-bit Unique Device ID at 0x04008048 (4 x 32-bit words, MSB first) */

  for (i = 0; i < 4; i++)
    {
      uint32_t w = getreg32(UM324XF_UID_BASE + ((uint32_t)i * 4u));

      uniqueid[i * 4 + 0] = (uint8_t)(w >> 24);
      uniqueid[i * 4 + 1] = (uint8_t)(w >> 16);
      uniqueid[i * 4 + 2] = (uint8_t)(w >> 8);
      uniqueid[i * 4 + 3] = (uint8_t)(w >> 0);
    }
}
