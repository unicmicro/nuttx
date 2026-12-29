/****************************************************************************
 * boards/arm/um324xf/fc-um3241f-vct6/src/um324xf_bringup.c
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

#include <stdbool.h>
#include <stdio.h>
#include <debug.h>
#include <errno.h>

#include <nuttx/fs/fs.h>
#include <nuttx/leds/userled.h>
#include <nuttx/mtd/mtd.h>
#include <nuttx/spi/spi.h>
#include <nuttx/timers/watchdog.h>

#include "um324xf.h"
#include "fc_um3241f.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

#if defined(CONFIG_UM324XF_SPI1) && defined(CONFIG_MTD_W25)
static void um324xf_spiflash_init(void)
{
  FAR struct spi_dev_s *spi;
  FAR struct mtd_dev_s *mtd;
  int ret;

  /* U9: 16 MB Winbond W25Q128JVSIQ on NuttX SPI bus 2 (hardware SPI1) */

  spi = um324xf_spibus_initialize(2);
  if (spi == NULL)
    {
      ferr("ERROR: Failed to initialize SPI bus 2\n");
      return;
    }

  mtd = w25_initialize(spi);
  if (mtd == NULL)
    {
      ferr("ERROR: Failed to detect W25Q128 on SPI bus 2\n");
      return;
    }

  ret = register_mtddriver("/dev/mtd0", mtd, 0755, NULL);
  if (ret < 0)
    {
      ferr("ERROR: register_mtddriver /dev/mtd0 failed: %d\n", ret);
      return;
    }

#ifdef CONFIG_FS_LITTLEFS
  ret = nx_mount("/dev/mtd0", FC_FLASH_MOUNTPOINT, "littlefs", 0, NULL);
  if (ret < 0)
    {
      ret = nx_mount("/dev/mtd0", FC_FLASH_MOUNTPOINT, "littlefs", 0,
                     "autoformat");
    }

  if (ret < 0)
    {
      ferr("ERROR: Failed to mount LittleFS at %s: %d\n",
           FC_FLASH_MOUNTPOINT, ret);
    }
#endif
}
#endif

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_bringup
 *
 * Description:
 *   Initialize board-level filesystems, LEDs, watchdog, and CAN interfaces.
 *
 ****************************************************************************/

int um324xf_bringup(void)
{
  int ret = OK;

#ifdef CONFIG_FS_PROCFS
  ret = nx_mount(NULL, FC_PROCFS_MOUNTPOINT, "procfs", 0, NULL);
  if (ret < 0)
    {
      serr("ERROR: Failed to mount procfs at %s: %d\n",
           FC_PROCFS_MOUNTPOINT, ret);
    }
#endif

#ifdef CONFIG_USERLED_LOWER
  ret = userled_lower_initialize("/dev/userleds");
  if (ret < 0)
    {
      serr("ERROR: userled_lower_initialize failed: %d\n", ret);
    }
#endif

#if defined(CONFIG_UM324XF_IWDT) && defined(CONFIG_WATCHDOG)
  ret = um324xf_iwdt_initialize("/dev/watchdog0", 32000);
  if (ret < 0)
    {
      serr("ERROR: um324xf_iwdt_initialize failed: %d\n", ret);
    }
#endif

#if defined(CONFIG_UM324XF_SPI1) && defined(CONFIG_MTD_W25)
  um324xf_spiflash_init();
#endif

#if defined(CONFIG_UM324XF_CAN1) && defined(CONFIG_UM324XF_CAN_SOCKET)
  ret = um324xf_cansockinitialize(1);
  if (ret < 0)
    {
      serr("ERROR: um324xf_cansockinitialize(1) failed: %d\n", ret);
    }
#endif

  UNUSED(ret);
  return OK;
}
