/****************************************************************************
 * boards/arm/um324xf/fc-um3241f-vct6/src/um324xf_usb.c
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

#include <nuttx/usb/usbdev.h>

#include "um324xf_gpio.h"
#include "um324xf_usbdev.h"
#include "hardware/um324xf_pinmap.h"
#include "fc_um3241f.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_usbdev_boardinit
 *
 * Description:
 *   Configure USB Type-C Full-Speed pins PA11 (DM) and PA12 (DP).
 *
 ****************************************************************************/

void um324xf_usbdev_boardinit(void)
{
  um324xf_configgpio(GPIO_USB_DM);
  um324xf_configgpio(GPIO_USB_DP);
}

/****************************************************************************
 * Name: um324xf_usbsuspend
 *
 * Description:
 *   Handle USB suspend/resume notification from the USB device controller.
 *
 ****************************************************************************/

void um324xf_usbsuspend(FAR struct usbdev_s *dev, bool resume)
{
  UNUSED(dev);
  uinfo("resume: %d\n", resume);
}
