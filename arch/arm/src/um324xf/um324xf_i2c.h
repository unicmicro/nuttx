/****************************************************************************
 * arch/arm/src/um324xf/um324xf_i2c.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_UM324XF_I2C_H
#define __ARCH_ARM_SRC_UM324XF_UM324XF_I2C_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>
#include <nuttx/i2c/i2c_master.h>

#include "hardware/um324xf_i2c.h"

#ifndef __ASSEMBLY__

#ifdef __cplusplus
extern "C"
{
#endif

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Note: port numbers use 1-based NuttX convention matching PX4_BUS_OFFSET=1:
 *   port 1 -> hardware I2C0 (schematic I2C1)
 *   port 2 -> hardware I2C1 (schematic I2C2)
 *   port 3 -> hardware I2C2 (schematic I2C3)
 */

FAR struct i2c_master_s *um324xf_i2cbus_initialize(int port);
int um324xf_i2cbus_uninitialize(FAR struct i2c_master_s *dev);

#ifdef __cplusplus
}
#endif

#endif /* __ASSEMBLY__ */
#endif /* __ARCH_ARM_SRC_UM324XF_UM324XF_I2C_H */
