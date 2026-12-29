/****************************************************************************
 * arch/arm/src/um324xf/um324xf_i2c.c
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
#include <nuttx/semaphore.h>
#include <nuttx/signal.h>
#include <nuttx/i2c/i2c_master.h>
#include <arch/board/board.h>

#include "arm_internal.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_rcc.h"
#include "um324xf_gpio.h"
#include "um324xf_i2c.h"

#ifdef CONFIG_UM324XF_I2C

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#ifndef CONFIG_UM324XF_I2CTIMEOSEC
#  define CONFIG_UM324XF_I2CTIMEOSEC 0
#endif
#ifndef CONFIG_UM324XF_I2CTIMEOMS
#  define CONFIG_UM324XF_I2CTIMEOMS  50
#endif

#define I2C_TIMEOUT_MS ((CONFIG_UM324XF_I2CTIMEOSEC * 1000) + \
                        CONFIG_UM324XF_I2CTIMEOMS)

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct um324xf_i2c_config_s
{
  uintptr_t base;
  uint32_t  clk_bit;
  uint32_t  scl_pin;
  uint32_t  sda_pin;
  uint8_t   irq;
};

struct um324xf_i2c_inst_s
{
  const struct i2c_ops_s             *ops;
  FAR const struct um324xf_i2c_config_s *config;
  mutex_t                             lock;
  sem_t                               sem_isr;
  uint32_t                            frequency;
  int                                 refs;

  /* Active transfer state */

  FAR struct i2c_msg_s               *msgs;
  int                                 msgc;
  int                                 msg_idx;
  size_t                              tx_idx;
  size_t                              rx_idx;
  size_t                              rx_outstanding;
  bool                                need_restart;
  volatile int                        error;
};

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

static int um324xf_i2c_transfer(FAR struct i2c_master_s *dev,
                                FAR struct i2c_msg_s *msgs, int count);
#ifdef CONFIG_I2C_RESET
static int um324xf_i2c_reset(FAR struct i2c_master_s *dev);
#endif

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct i2c_ops_s g_um324xf_i2c_ops =
{
  .transfer = um324xf_i2c_transfer,
#ifdef CONFIG_I2C_RESET
  .reset    = um324xf_i2c_reset,
#endif
};

#ifdef CONFIG_UM324XF_I2C0
static const struct um324xf_i2c_config_s g_i2c0_config =
{
  .base    = UM324XF_I2C0_BASE,
  .clk_bit = RCM_APB1_I2C0,
  .scl_pin = BOARD_I2C0_SCL_GPIO,
  .sda_pin = BOARD_I2C0_SDA_GPIO,
  .irq     = UM324XF_IRQ_I2C0,
};

static struct um324xf_i2c_inst_s g_i2c0_inst =
{
  .ops    = &g_um324xf_i2c_ops,
  .config = &g_i2c0_config,
  .lock   = NXMUTEX_INITIALIZER,
};
#endif

#ifdef CONFIG_UM324XF_I2C1
static const struct um324xf_i2c_config_s g_i2c1_config =
{
  .base    = UM324XF_I2C1_BASE,
  .clk_bit = RCM_APB1_I2C1,
  .scl_pin = BOARD_I2C1_SCL_GPIO,
  .sda_pin = BOARD_I2C1_SDA_GPIO,
  .irq     = UM324XF_IRQ_I2C1,
};

static struct um324xf_i2c_inst_s g_i2c1_inst =
{
  .ops    = &g_um324xf_i2c_ops,
  .config = &g_i2c1_config,
  .lock   = NXMUTEX_INITIALIZER,
};
#endif

#ifdef CONFIG_UM324XF_I2C2
static const struct um324xf_i2c_config_s g_i2c2_config =
{
  .base    = UM324XF_I2C2_BASE,
  .clk_bit = RCM_APB1_I2C2,
  .scl_pin = BOARD_I2C2_SCL_GPIO,
  .sda_pin = BOARD_I2C2_SDA_GPIO,
  .irq     = UM324XF_IRQ_I2C2,
};

static struct um324xf_i2c_inst_s g_i2c2_inst =
{
  .ops    = &g_um324xf_i2c_ops,
  .config = &g_um324xf_i2c_ops == NULL ? NULL : &g_i2c2_config,
  .lock   = NXMUTEX_INITIALIZER,
};
#endif

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static inline uint32_t i2c_getreg(FAR struct um324xf_i2c_inst_s *priv,
                                  unsigned int offset)
{
  return getreg32(priv->config->base + offset);
}

static inline void i2c_putreg(FAR struct um324xf_i2c_inst_s *priv,
                              unsigned int offset, uint32_t val)
{
  putreg32(val, priv->config->base + offset);
}

static void um324xf_i2c_disable_wait(FAR struct um324xf_i2c_inst_s *priv)
{
  uint32_t timeout = 50000u;

  i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
  i2c_putreg(priv, UM324XF_I2C_SMBUSMASK_OFFSET, 0);
  i2c_putreg(priv, UM324XF_I2C_EN_OFFSET, 0);

  while ((i2c_getreg(priv, UM324XF_I2C_ENSR_OFFSET) & I2C_ENSR_IC_EN) != 0)
    {
      if (--timeout == 0)
        {
          break;
        }
    }
}

static void um324xf_i2c_setclock(FAR struct um324xf_i2c_inst_s *priv,
                                 uint32_t frequency)
{
  uint32_t pclk1;
  uint32_t spklen;
  uint32_t total;
  uint32_t hcnt;
  uint32_t lcnt;
  uint32_t sda_hold;
  uint32_t cr;

  if (frequency == 0)
    {
      frequency = 100000u;
    }

  if (frequency == priv->frequency)
    {
      return;
    }

  pclk1  = um324xf_get_pclk1();
  spklen = (pclk1 / 50000000u);
  if (spklen < 1u)
    {
      spklen = 1u;
    }

  um324xf_i2c_disable_wait(priv);

  total = pclk1 / frequency;
  if (total < (spklen + 16u))
    {
      total = spklen + 16u;
    }

  if (frequency <= 100000u)
    {
      hcnt = (total * 45u) / 100u;
      if (hcnt < (spklen + 7u))
        {
          hcnt = spklen + 7u;
        }

      lcnt = total - hcnt;
      if (lcnt < 8u)
        {
          lcnt = 8u;
        }

      i2c_putreg(priv, UM324XF_I2C_SSSCLHCNT_OFFSET, hcnt - spklen - 7u);
      i2c_putreg(priv, UM324XF_I2C_SSSCLLCNT_OFFSET, lcnt - 1u);
      cr = I2C_CR_SPEED_STD;
    }
  else
    {
      hcnt = (total * 36u) / 100u;
      if (hcnt < (spklen + 7u))
        {
          hcnt = spklen + 7u;
        }

      lcnt = total - hcnt;
      if (lcnt < 8u)
        {
          lcnt = 8u;
        }

      i2c_putreg(priv, UM324XF_I2C_FSSCLHCNT_OFFSET, hcnt - spklen - 7u);
      i2c_putreg(priv, UM324XF_I2C_FSSCLLCNT_OFFSET, lcnt - 1u);
      cr = I2C_CR_SPEED_FAST;
    }

  sda_hold = pclk1 / 3333333u; /* ~300 ns data hold */
  if (sda_hold < 2u)
    {
      sda_hold = 2u;
    }

  if (sda_hold >= (lcnt - 2u))
    {
      sda_hold = (lcnt > 4u) ? (lcnt / 2u) : 1u;
    }

  i2c_putreg(priv, UM324XF_I2C_FSSPKLEN_OFFSET, spklen);
  i2c_putreg(priv, UM324XF_I2C_SDAHOLD_OFFSET, sda_hold);
  i2c_putreg(priv, UM324XF_I2C_RXTL_OFFSET, 0);
  i2c_putreg(priv, UM324XF_I2C_TXTL_OFFSET, 1);

  cr |= (I2C_CR_MASTER_MODE | I2C_CR_RESTART_EN |
         I2C_CR_SLAVE_DISABLE | I2C_CR_TX_EMPTY_CTRL);
  i2c_putreg(priv, UM324XF_I2C_CR_OFFSET, cr);

  /* Mask out-of-reset SMBUS interrupts! */

  i2c_putreg(priv, UM324XF_I2C_SMBUSMASK_OFFSET, 0);
  i2c_putreg(priv, UM324XF_I2C_CLRSMBUS_OFFSET, 0x1ffu);
  (void)i2c_getreg(priv, UM324XF_I2C_CLR_OFFSET);

  priv->frequency = frequency;
}

static void um324xf_i2c_feed_fifo(FAR struct um324xf_i2c_inst_s *priv)
{
  while (priv->msg_idx < priv->msgc)
    {
      FAR struct i2c_msg_s *msg = &priv->msgs[priv->msg_idx];
      bool is_read = (msg->flags & I2C_M_READ) != 0;

      /* Do not overflow either the 4-entry TX command FIFO or RX data FIFO */

      if ((i2c_getreg(priv, UM324XF_I2C_SR_OFFSET) & I2C_SR_TFNF) == 0)
        {
          break;
        }

      if (is_read &&
          (priv->rx_outstanding >= (UM324XF_I2C_FIFO_DEPTH - 1)))
        {
          break;
        }

      if (msg->length == 0)
        {
          priv->msg_idx++;
          continue;
        }

      uint32_t cmd = is_read ? I2C_DATACMD_READ :
                     (uint32_t)msg->buffer[priv->tx_idx];

      if (priv->tx_idx == 0 && priv->need_restart)
        {
          cmd |= I2C_DATACMD_RESTART;
          priv->need_restart = false;
        }

      priv->tx_idx++;

      /* Issue STOP on the final byte unless I2C_M_NOSTOP is requested */

      bool last_byte_of_msg = (priv->tx_idx >= (size_t)msg->length);
      bool last_msg = ((priv->msg_idx + 1) >= priv->msgc);

      if (last_byte_of_msg)
        {
          if (last_msg)
            {
              if ((msg->flags & I2C_M_NOSTOP) == 0)
                {
                  cmd |= I2C_DATACMD_STOP;
                }
            }
          else
            {
              FAR struct i2c_msg_s *next = &priv->msgs[priv->msg_idx + 1];

              if ((next->flags & I2C_M_NOSTART) == 0)
                {
                  priv->need_restart = true;
                }
            }
        }

      if (is_read)
        {
          priv->rx_outstanding++;
        }

      i2c_putreg(priv, UM324XF_I2C_DATACMD_OFFSET, cmd);

      if (last_byte_of_msg)
        {
          priv->msg_idx++;
          priv->tx_idx = 0;
        }
    }

  /* If all TX commands have been queued, mask TX_EMPTY interrupt */

  if (priv->msg_idx >= priv->msgc)
    {
      uint32_t mask = i2c_getreg(priv, UM324XF_I2C_INTMASK_OFFSET);

      mask &= ~I2C_INT_TX_EMPTY;
      i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, mask);
    }
}

static void um324xf_i2c_drain_rx(FAR struct um324xf_i2c_inst_s *priv)
{
  while ((i2c_getreg(priv, UM324XF_I2C_SR_OFFSET) & I2C_SR_RFNE) != 0)
    {
      uint8_t byte = (uint8_t)(i2c_getreg(priv, UM324XF_I2C_DATACMD_OFFSET) &
                               I2C_DATACMD_DATA_MASK);

      if (priv->rx_outstanding > 0)
        {
          priv->rx_outstanding--;
        }

      /* Advance to current active read buffer */

      int rmsg;
      size_t rpos = priv->rx_idx;

      for (rmsg = 0; rmsg < priv->msgc; rmsg++)
        {
          if ((priv->msgs[rmsg].flags & I2C_M_READ) != 0)
            {
              if (rpos < (size_t)priv->msgs[rmsg].length)
                {
                  priv->msgs[rmsg].buffer[rpos] = byte;
                  priv->rx_idx++;
                  break;
                }

              rpos -= (size_t)priv->msgs[rmsg].length;
            }
        }
    }
}

static int um324xf_i2c_isr(int irq, FAR void *context, FAR void *arg)
{
  FAR struct um324xf_i2c_inst_s *priv = (FAR struct um324xf_i2c_inst_s *)arg;
  uint32_t stat;

  UNUSED(irq);
  UNUSED(context);

  /* Clear any unexpected SMBUS interrupt flags */

  if (i2c_getreg(priv, UM324XF_I2C_SMBUSISR_OFFSET) != 0)
    {
      i2c_putreg(priv, UM324XF_I2C_SMBUSMASK_OFFSET, 0);
      i2c_putreg(priv, UM324XF_I2C_CLRSMBUS_OFFSET, 0x1ffu);
    }

  stat = i2c_getreg(priv, UM324XF_I2C_ISR_OFFSET);

  if ((stat & I2C_INT_TX_ABRT) != 0)
    {
      /* Reading CLRTXABRT clears TX_ABRT and un-flushes the TX FIFO */

      (void)i2c_getreg(priv, UM324XF_I2C_CLRTXABRT_OFFSET);
      (void)i2c_getreg(priv, UM324XF_I2C_CLRSTOPDET_OFFSET);
      i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
      priv->error = -EIO;
      nxsem_post(&priv->sem_isr);
      return OK;
    }

  if ((stat & (I2C_INT_RX_OVER | I2C_INT_TX_OVER | I2C_INT_RX_UNDER)) != 0)
    {
      (void)i2c_getreg(priv, UM324XF_I2C_CLRRXOVER_OFFSET);
      (void)i2c_getreg(priv, UM324XF_I2C_CLRTXOVER_OFFSET);
      (void)i2c_getreg(priv, UM324XF_I2C_CLRRXUNDER_OFFSET);
      i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
      priv->error = -EIO;
      nxsem_post(&priv->sem_isr);
      return OK;
    }

  if ((stat & I2C_INT_RX_FULL) != 0)
    {
      um324xf_i2c_drain_rx(priv);
    }

  if ((stat & I2C_INT_TX_EMPTY) != 0)
    {
      um324xf_i2c_feed_fifo(priv);
    }

  if ((stat & I2C_INT_STOP_DET) != 0)
    {
      (void)i2c_getreg(priv, UM324XF_I2C_CLRSTOPDET_OFFSET);
      um324xf_i2c_drain_rx(priv);

      if (priv->msg_idx >= priv->msgc && priv->rx_outstanding == 0)
        {
          i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
          nxsem_post(&priv->sem_isr);
          return OK;
        }
    }

  /* If final message requested I2C_M_NOSTOP, complete once FIFOs settle */

  if (priv->msg_idx >= priv->msgc && priv->rx_outstanding == 0 &&
      (priv->msgs[priv->msgc - 1].flags & I2C_M_NOSTOP) != 0 &&
      (i2c_getreg(priv, UM324XF_I2C_SR_OFFSET) & I2C_SR_TFE) != 0)
    {
      i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
      nxsem_post(&priv->sem_isr);
    }

  return OK;
}

static void um324xf_i2c_hw_init(FAR struct um324xf_i2c_inst_s *priv)
{
  modifyreg32(UM324XF_RCM_APB1CKENR, 0, priv->config->clk_bit);

  /* Pulse APB1 reset to guarantee clean controller state */

  modifyreg32(UM324XF_RCM_APB1RSTR, 0, priv->config->clk_bit);
  modifyreg32(UM324XF_RCM_APB1RSTR, priv->config->clk_bit, 0);

  um324xf_configgpio(priv->config->scl_pin);
  um324xf_configgpio(priv->config->sda_pin);

  priv->frequency = 0;
  um324xf_i2c_setclock(priv, 100000u);
}

static int um324xf_i2c_transfer(FAR struct i2c_master_s *dev,
                                FAR struct i2c_msg_s *msgs, int count)
{
  FAR struct um324xf_i2c_inst_s *priv = (FAR struct um324xf_i2c_inst_s *)dev;
  int ret = OK;
  int seg_start = 0;

  if (msgs == NULL || count <= 0)
    {
      return -EINVAL;
    }

  ret = nxmutex_lock(&priv->lock);
  if (ret < 0)
    {
      return ret;
    }

  /* Group consecutive messages targeting the same slave address & speed */

  while (seg_start < count && ret == OK)
    {
      uint16_t addr = msgs[seg_start].addr;
      uint32_t freq = msgs[seg_start].frequency;
      int seg_end   = seg_start + 1;

      while (seg_end < count &&
             msgs[seg_end].addr == addr &&
             msgs[seg_end].frequency == freq)
        {
          seg_end++;
        }

      um324xf_i2c_disable_wait(priv);
      um324xf_i2c_setclock(priv, freq);

      /* Program target slave address while EN == 0 */

      uint32_t cr = i2c_getreg(priv, UM324XF_I2C_CR_OFFSET);

      if ((msgs[seg_start].flags & I2C_M_TEN) != 0)
        {
          cr |= I2C_CR_10ADDR_MASTER;
        }
      else
        {
          cr &= ~I2C_CR_10ADDR_MASTER;
        }

      i2c_putreg(priv, UM324XF_I2C_CR_OFFSET, cr);
      i2c_putreg(priv, UM324XF_I2C_TAR_OFFSET, addr & 0x3ffu);

      /* Reset transfer state */

      nxsem_reset(&priv->sem_isr, 0);
      priv->msgs           = &msgs[seg_start];
      priv->msgc           = seg_end - seg_start;
      priv->msg_idx        = 0;
      priv->tx_idx         = 0;
      priv->rx_idx         = 0;
      priv->rx_outstanding = 0;
      priv->need_restart   = false;
      priv->error          = OK;

      /* Enable controller and unmask transfer interrupts */

      i2c_putreg(priv, UM324XF_I2C_SMBUSMASK_OFFSET, 0);
      i2c_putreg(priv, UM324XF_I2C_CLRSMBUS_OFFSET, 0x1ffu);
      (void)i2c_getreg(priv, UM324XF_I2C_CLR_OFFSET);
      i2c_putreg(priv, UM324XF_I2C_EN_OFFSET, I2C_EN_ENABLE);

      i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET,
                 I2C_INT_TX_EMPTY | I2C_INT_RX_FULL | I2C_INT_TX_ABRT |
                 I2C_INT_STOP_DET | I2C_INT_RX_OVER | I2C_INT_TX_OVER |
                 I2C_INT_RX_UNDER);

      ret = nxsem_tickwait_uninterruptible(&priv->sem_isr,
                                           MSEC2TICK(I2C_TIMEOUT_MS));
      if (ret < 0)
        {
          /* Timeout: abort controller and disable */

          i2c_putreg(priv, UM324XF_I2C_INTMASK_OFFSET, 0);
          i2c_putreg(priv, UM324XF_I2C_EN_OFFSET,
                     I2C_EN_ENABLE | I2C_EN_ABORT);
          up_udelay(50);
          um324xf_i2c_disable_wait(priv);
          ret = -ETIMEDOUT;
          break;
        }

      um324xf_i2c_disable_wait(priv);

      if (priv->error != OK)
        {
          ret = priv->error;
          break;
        }

      seg_start = seg_end;
    }

  nxmutex_unlock(&priv->lock);
  return ret;
}

#ifdef CONFIG_I2C_RESET
/****************************************************************************
 * Name: um324xf_i2c_reset
 *
 * Description:
 *   Recover a stuck I2C bus using 9 clock pulses + STOP condition.
 *   Because UM324xF GPIO output stage has no open-drain bit, open-drain is
 *   emulated cleanly by toggling pin mode between INPUT+PULLUP (high-Z '1')
 *   and OUTPUT+CLR (driven low '0') so external devices are never fought!
 *
 ****************************************************************************/

static void i2c_od_pin_high(uint32_t base_pin)
{
  um324xf_configgpio((base_pin & (GPIO_PORT_MASK | GPIO_PIN_MASK)) |
                     GPIO_INPUT | GPIO_PULLUP | GPIO_SCHMITT);
}

static void i2c_od_pin_low(uint32_t base_pin)
{
  um324xf_configgpio((base_pin & (GPIO_PORT_MASK | GPIO_PIN_MASK)) |
                     GPIO_OUTPUT | GPIO_OUTPUT_CLEAR | GPIO_PULLUP |
                     GPIO_DRIVE_8MA);
}

static int um324xf_i2c_reset(FAR struct i2c_master_s *dev)
{
  FAR struct um324xf_i2c_inst_s *priv = (FAR struct um324xf_i2c_inst_s *)dev;
  uint32_t scl = priv->config->scl_pin;
  uint32_t sda = priv->config->sda_pin;
  int i;
  int ret;

  ret = nxmutex_lock(&priv->lock);
  if (ret < 0)
    {
      return ret;
    }

  um324xf_i2c_disable_wait(priv);

  /* Release both lines high via pull-up input mode */

  i2c_od_pin_high(scl);
  i2c_od_pin_high(sda);
  up_udelay(10);

  /* Clock up to 9 pulses until slave releases SDA */

  for (i = 0; i < 9; i++)
    {
      if (um324xf_gpioread(sda))
        {
          break;
        }

      i2c_od_pin_low(scl);
      up_udelay(10);
      i2c_od_pin_high(scl);
      up_udelay(10);
    }

  /* Generate STOP condition (SDA low -> SCL high -> SDA high) */

  i2c_od_pin_low(scl);
  up_udelay(5);
  i2c_od_pin_low(sda);
  up_udelay(5);
  i2c_od_pin_high(scl);
  up_udelay(10);
  i2c_od_pin_high(sda);
  up_udelay(10);

  /* Re-initialize hardware I2C peripheral and AF4 pin mux */

  um324xf_i2c_hw_init(priv);

  nxmutex_unlock(&priv->lock);
  return OK;
}
#endif /* CONFIG_I2C_RESET */

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_i2cbus_initialize
 *
 * Description:
 *   Initialize 1-based I2C port (1 -> I2C0, 2 -> I2C1, 3 -> I2C2).
 *
 ****************************************************************************/

FAR struct i2c_master_s *um324xf_i2cbus_initialize(int port)
{
  FAR struct um324xf_i2c_inst_s *priv = NULL;

  switch (port)
    {
#ifdef CONFIG_UM324XF_I2C0
      case 1:
        priv = &g_i2c0_inst;
        break;
#endif
#ifdef CONFIG_UM324XF_I2C1
      case 2:
        priv = &g_i2c1_inst;
        break;
#endif
#ifdef CONFIG_UM324XF_I2C2
      case 3:
        priv = &g_i2c2_inst;
        break;
#endif
      default:
        return NULL;
    }

  nxmutex_lock(&priv->lock);

  if (priv->refs++ == 0)
    {
      nxsem_init(&priv->sem_isr, 0, 0);
      um324xf_i2c_hw_init(priv);
      irq_attach(priv->config->irq, um324xf_i2c_isr, priv);
      up_enable_irq(priv->config->irq);
    }

  nxmutex_unlock(&priv->lock);
  return (FAR struct i2c_master_s *)priv;
}

/****************************************************************************
 * Name: um324xf_i2cbus_uninitialize
 ****************************************************************************/

int um324xf_i2cbus_uninitialize(FAR struct i2c_master_s *dev)
{
  FAR struct um324xf_i2c_inst_s *priv = (FAR struct um324xf_i2c_inst_s *)dev;

  if (priv == NULL)
    {
      return -EINVAL;
    }

  nxmutex_lock(&priv->lock);

  if (priv->refs > 0 && --priv->refs == 0)
    {
      up_disable_irq(priv->config->irq);
      irq_detach(priv->config->irq);
      um324xf_i2c_disable_wait(priv);
      nxsem_destroy(&priv->sem_isr);
    }

  nxmutex_unlock(&priv->lock);
  return OK;
}

#endif /* CONFIG_UM324XF_I2C */
