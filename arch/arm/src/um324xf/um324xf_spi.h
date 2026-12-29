/****************************************************************************
 * arch/arm/src/um324xf/um324xf_spi.h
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

#ifndef __ARCH_ARM_SRC_UM324XF_UM324XF_SPI_H
#define __ARCH_ARM_SRC_UM324XF_UM324XF_SPI_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>
#include <stdint.h>
#include <stdbool.h>
#include <nuttx/spi/spi.h>

#include "hardware/um324xf_spi.h"

#ifndef __ASSEMBLY__

#ifdef __cplusplus
extern "C"
{
#endif

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Note: bus numbers use 1-based NuttX convention matching PX4_BUS_OFFSET=1:
 *   bus 1 -> hardware SPI0 (schematic SPI1)
 *   bus 2 -> hardware SPI1 (schematic SPI2)
 *   bus 3 -> hardware SPI2 (schematic SPI3)
 *   bus 4 -> hardware SPI3 (schematic SPI4)
 */

FAR struct spi_dev_s *um324xf_spibus_initialize(int bus);

/* Board-provided chip-select & status callbacks */

#ifdef CONFIG_UM324XF_SPI0
void um324xf_spi1select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected);
uint8_t um324xf_spi1status(FAR struct spi_dev_s *dev, uint32_t devid);
#endif

#ifdef CONFIG_UM324XF_SPI1
void um324xf_spi2select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected);
uint8_t um324xf_spi2status(FAR struct spi_dev_s *dev, uint32_t devid);
#endif

#ifdef CONFIG_UM324XF_SPI2
void um324xf_spi3select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected);
uint8_t um324xf_spi3status(FAR struct spi_dev_s *dev, uint32_t devid);
#endif

#ifdef CONFIG_UM324XF_SPI3
void um324xf_spi4select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected);
uint8_t um324xf_spi4status(FAR struct spi_dev_s *dev, uint32_t devid);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __ASSEMBLY__ */
#endif /* __ARCH_ARM_SRC_UM324XF_UM324XF_SPI_H */
