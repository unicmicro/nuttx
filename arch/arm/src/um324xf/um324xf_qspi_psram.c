/****************************************************************************
 * arch/arm/src/um324xf/um324xf_qspi_psram.c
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
#include <string.h>
#include <errno.h>

#include "arm_internal.h"
#include "chip.h"
#include "um324xf_rcc.h"
#include "um324xf_gpio.h"
#include "um324xf_qspi_psram.h"
#include "hardware/um324xf_qspi.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define PSRAM_PAGE_SIZE     128ul /* Splits consecutive DAC writes at 128 B */
#define PSRAM_READ_DUMMY    6ul   /* Fast Read Quad 0xEB wait cycles */
#define PSRAM_CAPTURE_DELAY 1ul   /* 1 ref_clk delay valid up to 84 MHz */
#define PSRAM_CSDA_CYCLES   4ul   /* >= 18 ns CS# high deselect time */

/****************************************************************************
 * Private Data
 ****************************************************************************/

static bool g_psram_ready = false;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void um324xf_qspi_delay_us(uint32_t us)
{
  /* Safe upper-bound cycle loop at up to 336 MHz (~84 loops per us) */

  volatile uint32_t loops = us * 90ul;

  while (loops-- > 0)
    {
      __asm__ __volatile__ ("nop");
    }
}

static void um324xf_qspi_stig_cmd(uint32_t opcode, uint32_t flags,
                                  uint32_t addr)
{
  uint32_t timeout = 100000ul;

  while (((getreg32(UM324XF_QSPI_FCR) & QSPI_FCR_CMDS) != 0) &&
         (--timeout > 0))
    {
    }

  um324xf_qspi_wait_idle();

  if ((flags & QSPI_FCR_ADDR_EN) != 0)
    {
      putreg32(addr, UM324XF_QSPI_FCAR);
    }

  putreg32(((opcode & 0xfful) << QSPI_FCR_OPCODE_SHIFT) | flags |
           QSPI_FCR_CMDT,
           UM324XF_QSPI_FCR);

  timeout = 100000ul;
  while (((getreg32(UM324XF_QSPI_FCR) & QSPI_FCR_CMDS) != 0) &&
         (--timeout > 0))
    {
    }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void um324xf_qspi_wait_idle(void)
{
  uint32_t i;
  uint32_t timeout = 100000ul;

  while (((getreg32(UM324XF_QSPI_CR) & QSPI_CR_IDLES) == 0) &&
         (--timeout > 0))
    {
    }

  /* QSPI_CR.IDLES is retimed; wait >= 4 ref_clk periods */

  for (i = 0; i < 8; i++)
    {
      __asm__ __volatile__ ("nop");
    }
}

void um324xf_qspicache_enable(void)
{
  putreg32(QSPICACHE_CR_EN | QSPICACHE_CR_CLR, UM324XF_QSPICACHE_CR);
  __asm__ __volatile__ ("dsb\nisb" ::: "memory");
}

void um324xf_qspicache_flush(void)
{
  if ((getreg32(UM324XF_QSPICACHE_CR) & QSPICACHE_CR_EN) != 0)
    {
      putreg32(QSPICACHE_CR_EN | QSPICACHE_CR_CLR, UM324XF_QSPICACHE_CR);
    }
  else
    {
      putreg32(QSPICACHE_CR_CLR, UM324XF_QSPICACHE_CR);
    }

  __asm__ __volatile__ ("dsb\nisb" ::: "memory");
}

bool um324xf_qspi_psram_ready(void)
{
  return g_psram_ready;
}

int um324xf_qspi_psram_init(bool preserve_contents)
{
  uint32_t id;

  /* Configure SiP QSPI pins PE10..PE15 (AF10, 12 mA, pull-up, Schmitt) */

  um324xf_configgpio(GPIO_QSPI_SCK);
  um324xf_configgpio(GPIO_QSPI_CSN);
  um324xf_configgpio(GPIO_QSPI_DQ0);
  um324xf_configgpio(GPIO_QSPI_DQ1);
  um324xf_configgpio(GPIO_QSPI_DQ2);
  um324xf_configgpio(GPIO_QSPI_DQ3);

  /* Enable QSPI AHB clock (registers sit at 0x40e02000, clock is on AHB) */

  modifyreg32(UM324XF_RCM_AHBCKENR, 0, RCM_AHB_QSPI);
  modifyreg32(UM324XF_RCM_AHBRSTR, RCM_AHB_QSPI, 0);
  (void)getreg32(UM324XF_RCM_AHBCKENR);

  /* Disable QSPICACHE while re-synchronizing the controller */

  putreg32(0, UM324XF_QSPICACHE_CR);
  __asm__ __volatile__ ("dsb\nisb" ::: "memory");

  /* Wait for power-up tPU (150 us) only if QSPI was not already in QPI */

  if (!preserve_contents ||
      ((getreg32(UM324XF_QSPI_DRIR) & QSPI_DRIR_IMODE_MASK) !=
       QSPI_IMODE_4LINES))
    {
      um324xf_qspi_delay_us(200);
    }

  /* Put controller into slow 1-line mode (~24 MHz <= 33 MHz RDID max) */

  um324xf_qspi_wait_idle();
  putreg32(0, UM324XF_QSPI_CR);

  /* Read: 0xEB Fast Read Quad, 6 dummy; Write: 0x38 Quad Write, WELD */

  putreg32((APS1604M_CMD_QREAD << QSPI_DRIR_RINST_SHIFT) |
           QSPI_IMODE_1LINE |
           QSPI_DRIR_ADMODE_4L |
           QSPI_DRIR_DMODE_4L |
           (PSRAM_READ_DUMMY << QSPI_DRIR_DCYC_SHIFT),
           UM324XF_QSPI_DRIR);

  putreg32((APS1604M_CMD_QWRITE << QSPI_DWIR_WINST_SHIFT) |
           QSPI_DWIR_WELD |
           QSPI_DWIR_ADMODE_4L |
           QSPI_DWIR_DMODE_4L,
           UM324XF_QSPI_DWIR);

  putreg32((PSRAM_CSDA_CYCLES << QSPI_DDLR_CSDA_SHIFT), UM324XF_QSPI_DDLR);

  putreg32(QSPI_RDCR_RSVD0 |
           (PSRAM_CAPTURE_DELAY << QSPI_RDCR_DLYR_SHIFT) |
           QSPI_RDCR_SMES_FALLING,
           UM324XF_QSPI_RDCR);

  putreg32(QSPI_DSCR_ADSIZE_3B |
           (PSRAM_PAGE_SIZE << QSPI_DSCR_PASIZE_SHIFT) |
           QSPI_DSCR_BKSIZE_64K,
           UM324XF_QSPI_DSCR);

  /* Disable automatic flash status polling (PSRAM has no WIP status reg) */

  putreg32(QSPI_WCR_PDIS, UM324XF_QSPI_WCR);
  putreg32(0, UM324XF_QSPI_IMR);
  putreg32(QSPI_IFR_ALL, UM324XF_QSPI_IFR);

  /* Enable QSPI + DAC at DIV14 (24 MHz @ 336 MHz) for QPI exit & ID read */

  putreg32(QSPI_CR_EN | QSPI_CR_DAC_EN | QSPI_CR_BAUD_DIV14,
           UM324XF_QSPI_CR);
  um324xf_qspi_wait_idle();

  /* Exit QPI (0xF5 on 4 lines) in case PSRAM was already in QPI mode,
   * without issuing RST (0x99) when preserve_contents is true if RDID
   * passes, or resetting SPI interface state while DRAM self-refreshes.
   */

  modifyreg32(UM324XF_QSPI_DRIR, QSPI_DRIR_IMODE_MASK, QSPI_IMODE_4LINES);
  um324xf_qspi_stig_cmd(APS1604M_CMD_RSTQIO, 0, 0);
  um324xf_qspi_wait_idle();

  modifyreg32(UM324XF_QSPI_DRIR, QSPI_DRIR_IMODE_MASK, QSPI_IMODE_1LINE);
  if (!preserve_contents)
    {
      um324xf_qspi_stig_cmd(APS1604M_CMD_RSTEN, 0, 0);
      um324xf_qspi_stig_cmd(APS1604M_CMD_RST, 0, 0);
      um324xf_qspi_delay_us(2);
    }

  /* Read 16-bit MF_ID / KGD (0x0D / 0x5D -> 0x5D0D) */

  um324xf_qspi_stig_cmd(APS1604M_CMD_RDID,
                        QSPI_FCR_ADDR_EN | QSPI_FCR_ADNUM_3B |
                        QSPI_FCR_RD_EN | QSPI_FCR_RDNUM_2B,
                        0);
  id = getreg32(UM324XF_QSPI_FCRLR) & 0xfffful;

  if (id != APS1604M_KNOWN_GOOD_ID)
    {
      /* Retry once after explicit interface reset */

      um324xf_qspi_stig_cmd(APS1604M_CMD_RSTEN, 0, 0);
      um324xf_qspi_stig_cmd(APS1604M_CMD_RST, 0, 0);
      um324xf_qspi_delay_us(2);
      um324xf_qspi_stig_cmd(APS1604M_CMD_RDID,
                            QSPI_FCR_ADDR_EN | QSPI_FCR_ADNUM_3B |
                            QSPI_FCR_RD_EN | QSPI_FCR_RDNUM_2B,
                            0);
      id = getreg32(UM324XF_QSPI_FCRLR) & 0xfffful;
    }

  if (id != APS1604M_KNOWN_GOOD_ID)
    {
      g_psram_ready = false;
      return -ENODEV;
    }

  /* Enter Quad Mode (0x35 on 1 line) -> switch global IMODE to 4 lines */

  um324xf_qspi_stig_cmd(APS1604M_CMD_EQIO, 0, 0);
  um324xf_qspi_wait_idle();
  modifyreg32(UM324XF_QSPI_DRIR, QSPI_DRIR_IMODE_MASK, QSPI_IMODE_4LINES);

  /* Raise QSPI SCLK to SYSCLK / 4 = 84 MHz (within APS1604M page spec) */

  putreg32(0, UM324XF_QSPI_CR);
  putreg32(QSPI_CR_EN | QSPI_CR_DAC_EN | QSPI_CR_BAUD_DIV4, UM324XF_QSPI_CR);
  um324xf_qspi_wait_idle();

  g_psram_ready = true;
  return OK;
}

void um324xf_psram_read(FAR void *dst_sram, FAR const void *src_psram,
                        size_t len)
{
  FAR uint8_t *d = (FAR uint8_t *)dst_sram;
  FAR const volatile uint8_t *s = (FAR const volatile uint8_t *)src_psram;

  while (len > 0)
    {
      size_t chunk = (len > UM324XF_PSRAM_TCEM_CHUNK_BYTES) ?
                     UM324XF_PSRAM_TCEM_CHUNK_BYTES : len;
      size_t rem = chunk;

      if ((((uintptr_t)d | (uintptr_t)s) & 3u) == 0)
        {
          FAR uint32_t *dw = (FAR uint32_t *)d;
          FAR const volatile uint32_t *sw =
            (FAR const volatile uint32_t *)s;

          while (rem >= 4)
            {
              *dw++ = *sw++;
              rem -= 4;
            }

          d = (FAR uint8_t *)dw;
          s = (FAR const volatile uint8_t *)sw;
        }

      while (rem-- > 0)
        {
          *d++ = *s++;
        }

      len -= chunk;
      if (len > 0)
        {
          /* Force CS# high between 128-byte read bursts for DRAM refresh */

          um324xf_qspi_wait_idle();
        }
    }
}

void um324xf_psram_write(FAR void *dst_psram, FAR const void *src,
                         size_t len)
{
  /* QSPI_DSCR.PA_SIZE = 128 already splits consecutive DAC writes in HW,
   * and chunking with wait_idle guarantees deterministic bus turnaround.
   */

  um324xf_psram_read(dst_psram, src, len);
  um324xf_qspi_wait_idle();
}

void um324xf_psram_memcpy(FAR void *dst, FAR const void *src, size_t len)
{
  um324xf_psram_read(dst, src, len);
  um324xf_qspi_wait_idle();
}
