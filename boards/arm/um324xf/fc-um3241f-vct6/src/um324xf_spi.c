/****************************************************************************
 * boards/arm/um324xf/fc-um3241f-vct6/src/um324xf_spi.c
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
#include <stdbool.h>
#include <debug.h>

#include <nuttx/spi/spi.h>

#include "um324xf_gpio.h"
#include "um324xf_spi.h"
#include "fc_um3241f.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_spidev_initialize
 *
 * Description:
 *   Configure SPI chip-select GPIOs in inactive-high state.
 *
 ****************************************************************************/

void um324xf_spidev_initialize(void)
{
#ifdef CONFIG_UM324XF_SPI0
  um324xf_configgpio(GPIO_SPI0_CS_OSD);
#endif

#ifdef CONFIG_UM324XF_SPI1
  um324xf_configgpio(GPIO_SPI1_CS_W25Q128);
#endif

#ifdef CONFIG_UM324XF_SPI2
  um324xf_configgpio(GPIO_SPI2_CS_ICM42688);
#endif

#ifdef CONFIG_UM324XF_SPI3
  um324xf_configgpio(GPIO_SPI3_CS_W25Q32);
#endif
}

#ifdef CONFIG_UM324XF_SPI0
void um324xf_spi1select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected)
{
  UNUSED(dev);
  UNUSED(devid);
  um324xf_gpiowrite(GPIO_SPI0_CS_OSD, !selected);
}

uint8_t um324xf_spi1status(FAR struct spi_dev_s *dev, uint32_t devid)
{
  UNUSED(dev);
  UNUSED(devid);
  return 0;
}
#endif

#ifdef CONFIG_UM324XF_SPI1
void um324xf_spi2select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected)
{
  UNUSED(dev);
  if (devid == SPIDEV_FLASH(0))
    {
      um324xf_gpiowrite(GPIO_SPI1_CS_W25Q128, !selected);
    }
}

uint8_t um324xf_spi2status(FAR struct spi_dev_s *dev, uint32_t devid)
{
  UNUSED(dev);
  return (devid == SPIDEV_FLASH(0)) ? SPI_STATUS_PRESENT : 0;
}
#endif

#ifdef CONFIG_UM324XF_SPI2
void um324xf_spi3select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected)
{
  UNUSED(dev);
  UNUSED(devid);
  um324xf_gpiowrite(GPIO_SPI2_CS_ICM42688, !selected);
}

uint8_t um324xf_spi3status(FAR struct spi_dev_s *dev, uint32_t devid)
{
  UNUSED(dev);
  UNUSED(devid);
  return 0;
}
#endif

#ifdef CONFIG_UM324XF_SPI3
void um324xf_spi4select(FAR struct spi_dev_s *dev, uint32_t devid,
                        bool selected)
{
  UNUSED(dev);
  if (devid == SPIDEV_FLASH(1) || devid == SPIDEV_FLASH(0))
    {
      um324xf_gpiowrite(GPIO_SPI3_CS_W25Q32, !selected);
    }
}

uint8_t um324xf_spi4status(FAR struct spi_dev_s *dev, uint32_t devid)
{
  UNUSED(dev);
  UNUSED(devid);
  return SPI_STATUS_PRESENT;
}
#endif
