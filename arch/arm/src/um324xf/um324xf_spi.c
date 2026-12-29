/****************************************************************************
 * arch/arm/src/um324xf/um324xf_spi.c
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

#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <assert.h>
#include <debug.h>

#include <nuttx/irq.h>
#include <nuttx/arch.h>
#include <nuttx/mutex.h>
#include <nuttx/spi/spi.h>
#include <arch/board/board.h>

#include "arm_internal.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_rcc.h"
#include "um324xf_gpio.h"
#include "um324xf_spi.h"

#ifdef CONFIG_UM324XF_SPI

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define UM324XF_SPI_FIFO_DEPTH 8u

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct um324xf_spidev_s
{
  struct spi_dev_s spi;
  uintptr_t        spibase;
  uintptr_t        rcm_ckenr;
  uintptr_t        rcm_rstr;
  uint32_t         rcm_bit;
  uint32_t         sck_gpio;
  uint32_t         miso_gpio;
  uint32_t         mosi_gpio;
  mutex_t          lock;
  uint32_t         frequency;
  uint32_t         actual;
  uint8_t          nbits;
  uint8_t          mode;
  uint8_t          bus;
  bool             initialized;
};

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

static int      spi_lock(FAR struct spi_dev_s *dev, bool lock);
static uint32_t spi_setfrequency(FAR struct spi_dev_s *dev,
                                 uint32_t frequency);
static void     spi_setmode(FAR struct spi_dev_s *dev, enum spi_mode_e mode);
static void     spi_setbits(FAR struct spi_dev_s *dev, int nbits);
#ifdef CONFIG_SPI_HWFEATURES
static int      spi_hwfeatures(FAR struct spi_dev_s *dev,
                               spi_hwfeatures_t features);
#endif
static uint32_t spi_send(FAR struct spi_dev_s *dev, uint32_t wd);
static void     spi_exchange(FAR struct spi_dev_s *dev,
                             FAR const void *txbuffer, FAR void *rxbuffer,
                             size_t nwords);
#ifndef CONFIG_SPI_EXCHANGE
static void     spi_sndblock(FAR struct spi_dev_s *dev,
                             FAR const void *txbuffer, size_t nwords);
static void     spi_recvblock(FAR struct spi_dev_s *dev,
                              FAR void *rxbuffer, size_t nwords);
#endif

/****************************************************************************
 * Private Data
 ****************************************************************************/

#ifdef CONFIG_UM324XF_SPI0
static const struct spi_ops_s g_spi1ops =
{
  .lock         = spi_lock,
  .select       = um324xf_spi1select,
  .setfrequency = spi_setfrequency,
  .setmode      = spi_setmode,
  .setbits      = spi_setbits,
#ifdef CONFIG_SPI_HWFEATURES
  .hwfeatures   = spi_hwfeatures,
#endif
  .status       = um324xf_spi1status,
  .send         = spi_send,
#ifdef CONFIG_SPI_EXCHANGE
  .exchange     = spi_exchange,
#else
  .sndblock     = spi_sndblock,
  .recvblock    = spi_recvblock,
#endif
};

static struct um324xf_spidev_s g_spi1dev =
{
  .spi       =
    {
      .ops   = &g_spi1ops,
    },
  .spibase   = UM324XF_SPI0_BASE,
  .rcm_ckenr = UM324XF_RCM_APB1CKENR,
  .rcm_rstr  = UM324XF_RCM_APB1RSTR,
  .rcm_bit   = RCM_APB1_SPI0,
  .sck_gpio  = BOARD_SPI0_SCK_GPIO,
  .miso_gpio = BOARD_SPI0_MISO_GPIO,
  .mosi_gpio = BOARD_SPI0_MOSI_GPIO,
  .lock      = NXMUTEX_INITIALIZER,
  .bus       = 1,
};
#endif

#ifdef CONFIG_UM324XF_SPI1
static const struct spi_ops_s g_spi2ops =
{
  .lock         = spi_lock,
  .select       = um324xf_spi2select,
  .setfrequency = spi_setfrequency,
  .setmode      = spi_setmode,
  .setbits      = spi_setbits,
#ifdef CONFIG_SPI_HWFEATURES
  .hwfeatures   = spi_hwfeatures,
#endif
  .status       = um324xf_spi2status,
  .send         = spi_send,
#ifdef CONFIG_SPI_EXCHANGE
  .exchange     = spi_exchange,
#else
  .sndblock     = spi_sndblock,
  .recvblock    = spi_recvblock,
#endif
};

static struct um324xf_spidev_s g_spi2dev =
{
  .spi       =
    {
      .ops   = &g_spi2ops,
    },
  .spibase   = UM324XF_SPI1_BASE,
  .rcm_ckenr = UM324XF_RCM_APB2CKENR,
  .rcm_rstr  = UM324XF_RCM_APB2RSTR,
  .rcm_bit   = RCM_APB2_SPI1,
  .sck_gpio  = BOARD_SPI1_SCK_GPIO,
  .miso_gpio = BOARD_SPI1_MISO_GPIO,
  .mosi_gpio = BOARD_SPI1_MOSI_GPIO,
  .lock      = NXMUTEX_INITIALIZER,
  .bus       = 2,
};
#endif

#ifdef CONFIG_UM324XF_SPI2
static const struct spi_ops_s g_spi3ops =
{
  .lock         = spi_lock,
  .select       = um324xf_spi3select,
  .setfrequency = spi_setfrequency,
  .setmode      = spi_setmode,
  .setbits      = spi_setbits,
#ifdef CONFIG_SPI_HWFEATURES
  .hwfeatures   = spi_hwfeatures,
#endif
  .status       = um324xf_spi3status,
  .send         = spi_send,
#ifdef CONFIG_SPI_EXCHANGE
  .exchange     = spi_exchange,
#else
  .sndblock     = spi_sndblock,
  .recvblock    = spi_recvblock,
#endif
};

static struct um324xf_spidev_s g_spi3dev =
{
  .spi       =
    {
      .ops   = &g_spi3ops,
    },
  .spibase   = UM324XF_SPI2_BASE,
  .rcm_ckenr = UM324XF_RCM_APB2CKENR,
  .rcm_rstr  = UM324XF_RCM_APB2RSTR,
  .rcm_bit   = RCM_APB2_SPI2,
  .sck_gpio  = BOARD_SPI2_SCK_GPIO,
  .miso_gpio = BOARD_SPI2_MISO_GPIO,
  .mosi_gpio = BOARD_SPI2_MOSI_GPIO,
  .lock      = NXMUTEX_INITIALIZER,
  .bus       = 3,
};
#endif

#ifdef CONFIG_UM324XF_SPI3
static const struct spi_ops_s g_spi4ops =
{
  .lock         = spi_lock,
  .select       = um324xf_spi4select,
  .setfrequency = spi_setfrequency,
  .setmode      = spi_setmode,
  .setbits      = spi_setbits,
#ifdef CONFIG_SPI_HWFEATURES
  .hwfeatures   = spi_hwfeatures,
#endif
  .status       = um324xf_spi4status,
  .send         = spi_send,
#ifdef CONFIG_SPI_EXCHANGE
  .exchange     = spi_exchange,
#else
  .sndblock     = spi_sndblock,
  .recvblock    = spi_recvblock,
#endif
};

static struct um324xf_spidev_s g_spi4dev =
{
  .spi       =
    {
      .ops   = &g_spi4ops,
    },
  .spibase   = UM324XF_SPI3_BASE,
  .rcm_ckenr = UM324XF_RCM_APB2CKENR,
  .rcm_rstr  = UM324XF_RCM_APB2RSTR,
  .rcm_bit   = RCM_APB2_SPI3,
  .sck_gpio  = BOARD_SPI3_SCK_GPIO,
  .miso_gpio = BOARD_SPI3_MISO_GPIO,
  .mosi_gpio = BOARD_SPI3_MOSI_GPIO,
  .lock      = NXMUTEX_INITIALIZER,
  .bus       = 4,
};
#endif

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static inline uint32_t spi_getreg(FAR struct um324xf_spidev_s *priv,
                                  uint8_t offset)
{
  return getreg32(priv->spibase + offset);
}

static inline void spi_putreg(FAR struct um324xf_spidev_s *priv,
                              uint8_t offset, uint32_t value)
{
  putreg32(value, priv->spibase + offset);
}

static uint32_t spi_pclk_freq(FAR struct um324xf_spidev_s *priv)
{
  /* SPI0 sits on APB1 (PCLK1); SPI1..SPI3 sit on APB2 (PCLK2) */

  return (priv->bus == 1) ? um324xf_get_pclk1() : um324xf_get_pclk2();
}

static void spi_drain_rxfifo(FAR struct um324xf_spidev_s *priv)
{
  while ((spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) & SPI_CSTAT_RXAVL) != 0)
    {
      (void)spi_getreg(priv, UM324XF_SPI_RXREG_OFFSET);
    }
}

static int spi_lock(FAR struct spi_dev_s *dev, bool lock)
{
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;

  if (lock)
    {
      return nxmutex_lock(&priv->lock);
    }

  return nxmutex_unlock(&priv->lock);
}

static uint32_t spi_setfrequency(FAR struct spi_dev_s *dev,
                                 uint32_t frequency)
{
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;
  uint32_t pclk;
  uint32_t div;

  if (frequency == 0)
    {
      frequency = 400000u;
    }

  if (priv->frequency == frequency && priv->actual != 0)
    {
      return priv->actual;
    }

  pclk = spi_pclk_freq(priv);
  div  = (pclk + frequency - 1u) / frequency;
  if (div < 2u)
    {
      div = 2u;
    }
  else if (div > 65535u)
    {
      div = 65535u;
    }

  spi_putreg(priv, UM324XF_SPI_SPBRG_OFFSET, div);

  priv->frequency = frequency;
  priv->actual    = pclk / div;
  return priv->actual;
}

static void spi_setmode(FAR struct spi_dev_s *dev, enum spi_mode_e mode)
{
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;
  uint32_t cctl;
  uint32_t modebits;

  if (mode == priv->mode)
    {
      return;
    }

  switch (mode)
    {
      case SPIDEV_MODE0:
        modebits = 0;
        break;
      case SPIDEV_MODE1:
        modebits = SPI_CCTL_CKPH;
        break;
      case SPIDEV_MODE2:
        modebits = SPI_CCTL_CKPL;
        break;
      case SPIDEV_MODE3:
        modebits = SPI_CCTL_CKPL | SPI_CCTL_CKPH;
        break;
      default:
        return;
    }

  uint32_t gctl;

  gctl = spi_getreg(priv, UM324XF_SPI_GCTL_OFFSET);
  if ((gctl & SPI_GCTL_EN) != 0)
    {
      spi_putreg(priv, UM324XF_SPI_GCTL_OFFSET, gctl & ~SPI_GCTL_EN);
    }

  cctl  = spi_getreg(priv, UM324XF_SPI_CCTL_OFFSET);
  cctl &= ~(SPI_CCTL_CKPL | SPI_CCTL_CKPH | SPI_CCTL_TI_MOD);
  cctl |= modebits;
  spi_putreg(priv, UM324XF_SPI_CCTL_OFFSET, cctl);

  if ((gctl & SPI_GCTL_EN) != 0)
    {
      spi_putreg(priv, UM324XF_SPI_GCTL_OFFSET, gctl);
    }

  priv->mode = (uint8_t)mode;
}

static void spi_setbits(FAR struct spi_dev_s *dev, int nbits)
{
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;
  uint32_t cctl;

  uint32_t gctl;

  if (nbits < 2 || nbits > 32 || nbits == priv->nbits)
    {
      return;
    }

  gctl = spi_getreg(priv, UM324XF_SPI_GCTL_OFFSET);
  if ((gctl & SPI_GCTL_EN) != 0)
    {
      spi_putreg(priv, UM324XF_SPI_GCTL_OFFSET, gctl & ~SPI_GCTL_EN);
    }

  cctl  = spi_getreg(priv, UM324XF_SPI_CCTL_OFFSET);
  cctl &= ~SPI_CCTL_SPILEN_MASK;
  cctl |= SPI_CCTL_SPILEN(nbits);
  spi_putreg(priv, UM324XF_SPI_CCTL_OFFSET, cctl);

  if ((gctl & SPI_GCTL_EN) != 0)
    {
      spi_putreg(priv, UM324XF_SPI_GCTL_OFFSET, gctl);
    }

  priv->nbits = (uint8_t)nbits;
}

#ifdef CONFIG_SPI_HWFEATURES
static int spi_hwfeatures(FAR struct spi_dev_s *dev,
                          spi_hwfeatures_t features)
{
#ifdef CONFIG_SPI_BITORDER
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;
  uint32_t cctl = spi_getreg(priv, UM324XF_SPI_CCTL_OFFSET);

  if ((features & HWFEAT_LSBFIRST) != 0)
    {
      cctl |= SPI_CCTL_LSBFE;
    }
  else
    {
      cctl &= ~SPI_CCTL_LSBFE;
    }

  spi_putreg(priv, UM324XF_SPI_CCTL_OFFSET, cctl);
  return ((features & ~HWFEAT_LSBFIRST) == 0) ? OK : -ENOSYS;
#else
  UNUSED(dev);
  return (features == 0) ? OK : -ENOSYS;
#endif
}
#endif

static uint32_t spi_send(FAR struct spi_dev_s *dev, uint32_t wd)
{
  uint32_t rx = 0;

  if (((FAR struct um324xf_spidev_s *)dev)->nbits <= 8)
    {
      uint8_t tx8 = (uint8_t)wd;
      uint8_t rx8 = 0;

      spi_exchange(dev, &tx8, &rx8, 1);
      rx = rx8;
    }
  else if (((FAR struct um324xf_spidev_s *)dev)->nbits <= 16)
    {
      uint16_t tx16 = (uint16_t)wd;
      uint16_t rx16 = 0;

      spi_exchange(dev, &tx16, &rx16, 1);
      rx = rx16;
    }
  else
    {
      spi_exchange(dev, &wd, &rx, 1);
    }

  return rx;
}

static void spi_exchange(FAR struct spi_dev_s *dev,
                         FAR const void *txbuffer, FAR void *rxbuffer,
                         size_t nwords)
{
  FAR struct um324xf_spidev_s *priv = (FAR struct um324xf_spidev_s *)dev;
  size_t tx_rem = nwords;
  size_t rx_rem = nwords;
  size_t inflight = 0;
  uint32_t timeout;

  if (nwords == 0)
    {
      return;
    }

  spi_drain_rxfifo(priv);

  if (priv->nbits <= 8)
    {
      FAR const uint8_t *tx8 = (FAR const uint8_t *)txbuffer;
      FAR uint8_t *rx8       = (FAR uint8_t *)rxbuffer;

      while (rx_rem > 0)
        {
          while (tx_rem > 0 && inflight < UM324XF_SPI_FIFO_DEPTH &&
                 (spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_TXFULL) == 0)
            {
              uint32_t data = (tx8 != NULL) ? *tx8++ : 0xffu;

              spi_putreg(priv, UM324XF_SPI_TXREG_OFFSET, data);
              tx_rem--;
              inflight++;
            }

          timeout = 500000u;
          while ((spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_RXAVL) != 0 && rx_rem > 0)
            {
              uint8_t val = (uint8_t)spi_getreg(priv,
                                                UM324XF_SPI_RXREG_OFFSET);

              if (rx8 != NULL)
                {
                  *rx8++ = val;
                }

              rx_rem--;
              if (inflight > 0)
                {
                  inflight--;
                }
            }

          if (tx_rem == 0 && rx_rem > 0 && --timeout == 0)
            {
              break;
            }
        }
    }
  else if (priv->nbits <= 16)
    {
      FAR const uint16_t *tx16 = (FAR const uint16_t *)txbuffer;
      FAR uint16_t *rx16       = (FAR uint16_t *)rxbuffer;

      while (rx_rem > 0)
        {
          while (tx_rem > 0 && inflight < UM324XF_SPI_FIFO_DEPTH &&
                 (spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_TXFULL) == 0)
            {
              uint32_t data = (tx16 != NULL) ? *tx16++ : 0xffffu;

              spi_putreg(priv, UM324XF_SPI_TXREG_OFFSET, data);
              tx_rem--;
              inflight++;
            }

          while ((spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_RXAVL) != 0 && rx_rem > 0)
            {
              uint16_t val = (uint16_t)spi_getreg(priv,
                                                  UM324XF_SPI_RXREG_OFFSET);

              if (rx16 != NULL)
                {
                  *rx16++ = val;
                }

              rx_rem--;
              if (inflight > 0)
                {
                  inflight--;
                }
            }
        }
    }
  else
    {
      FAR const uint32_t *tx32 = (FAR const uint32_t *)txbuffer;
      FAR uint32_t *rx32       = (FAR uint32_t *)rxbuffer;

      while (rx_rem > 0)
        {
          while (tx_rem > 0 && inflight < UM324XF_SPI_FIFO_DEPTH &&
                 (spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_TXFULL) == 0)
            {
              uint32_t data = (tx32 != NULL) ? *tx32++ : 0xfffffffful;

              spi_putreg(priv, UM324XF_SPI_TXREG_OFFSET, data);
              tx_rem--;
              inflight++;
            }

          while ((spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) &
                  SPI_CSTAT_RXAVL) != 0 && rx_rem > 0)
            {
              uint32_t val = spi_getreg(priv, UM324XF_SPI_RXREG_OFFSET);

              if (rx32 != NULL)
                {
                  *rx32++ = val;
                }

              rx_rem--;
              if (inflight > 0)
                {
                  inflight--;
                }
            }
        }
    }

  /* Guarantee shift register is completely empty before CS can deassert */

  timeout = 200000u;
  while ((spi_getreg(priv, UM324XF_SPI_CSTAT_OFFSET) & SPI_CSTAT_TXEPT) == 0)
    {
      if (--timeout == 0)
        {
          break;
        }
    }
}

#ifndef CONFIG_SPI_EXCHANGE
static void spi_sndblock(FAR struct spi_dev_s *dev,
                         FAR const void *txbuffer, size_t nwords)
{
  spi_exchange(dev, txbuffer, NULL, nwords);
}

static void spi_recvblock(FAR struct spi_dev_s *dev,
                          FAR void *rxbuffer, size_t nwords)
{
  spi_exchange(dev, NULL, rxbuffer, nwords);
}
#endif

static void um324xf_spi_bus_init(FAR struct um324xf_spidev_s *priv)
{
  irqstate_t flags;

  if (priv->initialized)
    {
      return;
    }

  flags = enter_critical_section();

  modifyreg32(priv->rcm_ckenr, 0, priv->rcm_bit);
  modifyreg32(priv->rcm_rstr, 0, priv->rcm_bit);
  modifyreg32(priv->rcm_rstr, priv->rcm_bit, 0);

  if (priv->sck_gpio != 0)
    {
      um324xf_configgpio(priv->sck_gpio);
    }

  if (priv->miso_gpio != 0)
    {
      um324xf_configgpio(priv->miso_gpio);
    }

  if (priv->mosi_gpio != 0)
    {
      um324xf_configgpio(priv->mosi_gpio);
    }

  /* Disable interrupts, keep software SCSR high (GPIO CS driven by board) */

  spi_putreg(priv, UM324XF_SPI_INTEN_OFFSET, 0);
  spi_putreg(priv, UM324XF_SPI_INTCLR_OFFSET, SPI_INT_ALL);
  spi_putreg(priv, UM324XF_SPI_SCSR_OFFSET, 0xffu);

  /* Default 8-bit Motorola Mode 0 */

  priv->nbits = 0;
  priv->mode  = 0xff;
  spi_putreg(priv, UM324XF_SPI_CCTL_OFFSET, SPI_CCTL_SPILEN(8));
  priv->nbits = 8;
  priv->mode  = SPIDEV_MODE0;

  /* Default 400 kHz startup clock */

  priv->frequency = 0;
  priv->actual    = 0;
  spi_setfrequency(&priv->spi, 400000u);

  /* Enable master + full-duplex TX/RX with software CS (CSN_SEL = 0) */

  spi_putreg(priv, UM324XF_SPI_GCTL_OFFSET,
             SPI_GCTL_MM | SPI_GCTL_TXEN | SPI_GCTL_RXEN | SPI_GCTL_EN);
  spi_drain_rxfifo(priv);

  priv->initialized = true;
  leave_critical_section(flags);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_spibus_initialize
 *
 * Description:
 *   Initialize 1-based SPI bus (1 -> SPI0, 2 -> SPI1, 3 -> SPI2, 4 -> SPI3).
 *
 ****************************************************************************/

FAR struct spi_dev_s *um324xf_spibus_initialize(int bus)
{
  FAR struct um324xf_spidev_s *priv = NULL;

  switch (bus)
    {
#ifdef CONFIG_UM324XF_SPI0
      case 1:
        priv = &g_spi1dev;
        break;
#endif
#ifdef CONFIG_UM324XF_SPI1
      case 2:
        priv = &g_spi2dev;
        break;
#endif
#ifdef CONFIG_UM324XF_SPI2
      case 3:
        priv = &g_spi3dev;
        break;
#endif
#ifdef CONFIG_UM324XF_SPI3
      case 4:
        priv = &g_spi4dev;
        break;
#endif
      default:
        return NULL;
    }

  um324xf_spi_bus_init(priv);
  return &priv->spi;
}

#endif /* CONFIG_UM324XF_SPI */
