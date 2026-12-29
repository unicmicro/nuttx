# ##############################################################################
# arch/arm/src/um324xf/CMakeLists.txt
#
# SPDX-License-Identifier: Apache-2.0
#
# Licensed to the Apache Software Foundation (ASF) under one or more contributor
# license agreements.  See the NOTICE file distributed with this work for
# additional information regarding copyright ownership.  The ASF licenses this
# file to you under the Apache License, Version 2.0 (the "License"); you may not
# use this file except in compliance with the License.  You may obtain a copy of
# the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
# WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
# License for the specific language governing permissions and limitations under
# the License.
#
# ##############################################################################

list(
  APPEND
  SRCS
  um324xf_start.c
  um324xf_rcc.c
  um324xf_irq.c
  um324xf_gpio.c
  um324xf_timerisr.c
  um324xf_lowputc.c
  um324xf_allocateheap.c
  um324xf_idle.c
  um324xf_systemreset.c
  um324xf_uid.c)

if(CONFIG_UM324XF_QSPI_PSRAM)
  list(APPEND SRCS um324xf_qspi_psram.c)
endif()

if(CONFIG_ARM_MPU)
  list(APPEND SRCS um324xf_mpuinit.c)
endif()

if(CONFIG_UM324XF_PROGMEM)
  list(APPEND SRCS um324xf_efc.c)
endif()

if(CONFIG_UM324XF_HAVE_DMA)
  list(APPEND SRCS um324xf_dma.c)
endif()

if(CONFIG_UM324XF_HAVE_UART)
  list(APPEND SRCS um324xf_serial.c)
endif()

if(CONFIG_UM324XF_HAVE_SPI)
  list(APPEND SRCS um324xf_spi.c)
endif()

if(CONFIG_UM324XF_HAVE_I2C)
  list(APPEND SRCS um324xf_i2c.c)
endif()

if(CONFIG_UM324XF_IWDT)
  list(APPEND SRCS um324xf_iwdt.c)
endif()

if(CONFIG_UM324XF_USBDEV)
  list(APPEND SRCS um324xf_usbdev.c)
endif()

if(CONFIG_UM324XF_CAN_SOCKET)
  list(APPEND SRCS um324xf_can_sock.c)
endif()

target_sources(arch PRIVATE ${SRCS})
