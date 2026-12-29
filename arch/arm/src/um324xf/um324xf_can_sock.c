/****************************************************************************
 * arch/arm/src/um324xf/um324xf_can_sock.c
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
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <debug.h>

#include <net/if.h>
#include <nuttx/irq.h>
#include <nuttx/arch.h>
#include <nuttx/wqueue.h>
#include <nuttx/net/ioctl.h>
#include <nuttx/net/netdev.h>
#include <nuttx/net/can.h>
#include <arch/board/board.h>

#include "arm_internal.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_rcc.h"
#include "um324xf_gpio.h"
#include "um324xf_can.h"

#ifdef CONFIG_UM324XF_CAN_SOCKET

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define CANWORK LPWORK

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct um324xf_can_s
{
  uintptr_t           base;
  uint32_t            clk_bit;
  uint32_t            rx_pin;
  uint32_t            tx_pin;
  uint32_t            baud;
  uint16_t            samplep;
  uint8_t             port;
  uint8_t             irq;
  bool                bifup;

  uint32_t            bus_errors;
  uint32_t            rx_overruns;

  struct net_driver_s dev;
  struct work_s       irqwork;
  struct work_s       pollwork;

  struct can_frame    tx_frame;
  struct can_frame    rx_frame;
};

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

static int  um324xf_can_ifup(FAR struct net_driver_s *dev);
static int  um324xf_can_ifdown(FAR struct net_driver_s *dev);
static int  um324xf_can_txavail(FAR struct net_driver_s *dev);
#ifdef CONFIG_NETDEV_IOCTL
static int  um324xf_can_ioctl(FAR struct net_driver_s *dev, int cmd,
                              unsigned long arg);
#endif

/****************************************************************************
 * Private Data
 ****************************************************************************/

#ifdef CONFIG_UM324XF_CAN0
static struct um324xf_can_s g_can0priv =
{
  .base    = UM324XF_CAN0_BASE,
  .clk_bit = RCM_APB3_CAN0,
  .rx_pin  = BOARD_CAN0_RX_GPIO,
  .tx_pin  = BOARD_CAN0_TX_GPIO,
  .baud    = CONFIG_UM324XF_CAN0_BAUD,
  .samplep = 85,
  .port    = 0,
  .irq     = UM324XF_IRQ_CAN0,
};
#endif

#ifdef CONFIG_UM324XF_CAN1
static struct um324xf_can_s g_can1priv =
{
  .base    = UM324XF_CAN1_BASE,
  .clk_bit = RCM_APB3_CAN1,
  .rx_pin  = BOARD_CAN1_RX_GPIO,
  .tx_pin  = BOARD_CAN1_TX_GPIO,
  .baud    = CONFIG_UM324XF_CAN1_BAUD,
  .samplep = 85,
  .port    = 1,
  .irq     = UM324XF_IRQ_CAN1,
};
#endif

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static inline uint32_t can_getreg(FAR struct um324xf_can_s *priv,
                                  unsigned int offset)
{
  return getreg32(priv->base + offset);
}

static inline void can_putreg(FAR struct um324xf_can_s *priv,
                              unsigned int offset, uint32_t val)
{
  putreg32(val, priv->base + offset);
}

/* Safe CONFIG0 helper: CONFIG0 packs MR [7:0] (RW), CMR [15:8] (WO),
 * SR [23:16] (RO), and ISR [31:24] (W1C) into one 32-bit word. Never write
 * back bits [31:8] unintentionally!
 */

static inline void can_write_config0_cmd(FAR struct um324xf_can_s *priv,
                                         uint32_t cmd_or_w1c)
{
  uint32_t mode = can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET) &
                  CAN_CONFIG0_MODE_MASK;

  can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET, mode | cmd_or_w1c);
}

static int um324xf_can_bittiming(FAR struct um324xf_can_s *priv)
{
  uint32_t pclk3 = um324xf_get_pclk3();
  uint32_t baud  = priv->baud;
  uint32_t best_err = 0xffffffffu;
  uint32_t best_brp = 2;
  uint32_t best_tseg1 = 10;
  uint32_t best_tseg2 = 1;
  uint32_t brp;
  uint32_t cfg1;

  if (baud == 0 || baud > 1000000u)
    {
      return -EINVAL;
    }

  /* UM324xF CAN bitrate formula:
   *   bitrate = f_PCLK3 / (2 * (BRP + 1) * (3 + TSEG1 + TSEG2))
   * where BRP in [0..63], TSEG1 in [0..15] (1..16 tq), TSEG2 in [0..7]
   * (1..8 tq), and total quanta N = 3 + TSEG1 + TSEG2.
   */

  for (brp = 0; brp < 64; brp++)
    {
      uint32_t denom_base = 2u * (brp + 1u);
      uint32_t nq = (pclk3 + ((denom_base * baud) / 2u)) /
                    (denom_base * baud);

      if (nq < 6u || nq > 25u)
        {
          continue;
        }

      uint32_t actual = pclk3 / (denom_base * nq);
      uint32_t err    = (actual > baud) ? (actual - baud) : (baud - actual);

      /* Aim for ~80-87.5% sample point: (1 + (TSEG1 + 1)) / nq */

      uint32_t tseg2_tq = (nq * (100u - priv->samplep) + 50u) / 100u;

      if (tseg2_tq < 2u)
        {
          tseg2_tq = 2u;
        }
      else if (tseg2_tq > 8u)
        {
          tseg2_tq = 8u;
        }

      uint32_t tseg1_tq = nq - 1u - tseg2_tq;

      if (tseg1_tq < 2u || tseg1_tq > 16u)
        {
          continue;
        }

      if (err < best_err || (err == 0 && nq >= 12u && nq <= 18u))
        {
          best_err   = err;
          best_brp   = brp;
          best_tseg1 = tseg1_tq - 1u;
          best_tseg2 = tseg2_tq - 1u;
          if (err == 0 && nq == 14u)
            {
              break;
            }
        }
    }

  if (best_err > (baud / 50u))
    {
      return -EINVAL;
    }

  cfg1  = can_getreg(priv, UM324XF_CAN_CONFIG1_OFFSET);
  cfg1 &= ~CAN_CONFIG1_BTR_MASK;
  cfg1 |= ((best_brp << CAN_CONFIG1_BRP_SHIFT) |
           (1ul << CAN_CONFIG1_SJW_SHIFT) |
           (best_tseg1 << CAN_CONFIG1_TSEG1_SHIFT) |
           (best_tseg2 << CAN_CONFIG1_TSEG2_SHIFT));
  can_putreg(priv, UM324XF_CAN_CONFIG1_OFFSET, cfg1);

  return OK;
}

static int um324xf_can_setup(FAR struct um324xf_can_s *priv)
{
  int ret;

  modifyreg32(UM324XF_RCM_APB3CKENR, 0, priv->clk_bit);

  /* Enter Reset Mode (RM = 1) with single 32-bit filter (AFM = 1) */

  can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET,
             CAN_CONFIG0_RM | CAN_CONFIG0_AFM | CAN_CONFIG0_RXF_CLR |
             CAN_CONFIG0_ISR_ALL);

  /* Disable all interrupts while configuring */

  can_putreg(priv, UM324XF_CAN_CONFIG1_OFFSET, 0);

  /* AMR resets to 0 (match all bits); set 0xffffffff to accept all IDs! */

  can_putreg(priv, UM324XF_CAN_ACR_OFFSET, 0x00000000ul);
  can_putreg(priv, UM324XF_CAN_AMR_OFFSET, 0xfffffffful);

  ret = um324xf_can_bittiming(priv);
  if (ret < 0)
    {
      return ret;
    }

  /* Clear error counters and pending interrupt flags */

  can_putreg(priv, UM324XF_CAN_ERRCR_OFFSET, 0);
  can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET,
             CAN_CONFIG0_RM | CAN_CONFIG0_AFM | CAN_CONFIG0_ISR_ALL);

  /* Exit Reset Mode -> normal active bus participation */

  can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET, CAN_CONFIG0_AFM);

  return OK;
}

static bool um324xf_can_txready(FAR struct um324xf_can_s *priv)
{
  return (can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET) &
          CAN_CONFIG0_TBS) != 0;
}

static int um324xf_can_transmit(FAR struct um324xf_can_s *priv)
{
  FAR struct can_frame *frame = (FAR struct can_frame *)priv->dev.d_buf;
  uint32_t fi;
  uint8_t dlc;
  bool rtr;
  bool eff;

  if (!um324xf_can_txready(priv))
    {
      return -EBUSY;
    }

  dlc = frame->can_dlc;
  if (dlc > 8)
    {
      dlc = 8;
    }

  rtr = (frame->can_id & CAN_RTR_FLAG) != 0;
  eff = (frame->can_id & CAN_EFF_FLAG) != 0;

  /* Rewind auto-incrementing TXBUF write pointer via W1C TI bit */

  can_write_config0_cmd(priv, CAN_CONFIG0_TI);

  fi = (uint32_t)dlc | (rtr ? (1ul << 6) : 0u) | (eff ? (1ul << 7) : 0u);

  if (eff)
    {
      /* Extended 29-bit frame packing across 4 x 32-bit TXBUF words */

      uint32_t id = frame->can_id & CAN_EFF_MASK;
      uint32_t w0 = fi |
                    (((id >> 21) & 0xffu) << 8) |
                    (((id >> 13) & 0xffu) << 16) |
                    (((id >> 5)  & 0xffu) << 24);
      uint32_t w1 = ((id & 0x1fu) << 3) |
                    ((uint32_t)frame->data[0] << 8) |
                    ((uint32_t)frame->data[1] << 16) |
                    ((uint32_t)frame->data[2] << 24);
      uint32_t w2 = ((uint32_t)frame->data[3] << 0) |
                    ((uint32_t)frame->data[4] << 8) |
                    ((uint32_t)frame->data[5] << 16) |
                    ((uint32_t)frame->data[6] << 24);
      uint32_t w3 = (uint32_t)frame->data[7];

      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w0);
      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w1);
      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w2);
      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w3);
    }
  else
    {
      /* Standard 11-bit frame packing across 3 x 32-bit TXBUF words */

      uint32_t id = frame->can_id & CAN_SFF_MASK;
      uint32_t w0 = fi |
                    (((id >> 3) & 0xffu) << 8) |
                    (((id & 0x7u) << 5) << 16) |
                    ((uint32_t)frame->data[0] << 24);
      uint32_t w1 = ((uint32_t)frame->data[1] << 0) |
                    ((uint32_t)frame->data[2] << 8) |
                    ((uint32_t)frame->data[3] << 16) |
                    ((uint32_t)frame->data[4] << 24);
      uint32_t w2 = ((uint32_t)frame->data[5] << 0) |
                    ((uint32_t)frame->data[6] << 8) |
                    ((uint32_t)frame->data[7] << 16);

      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w0);
      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w1);
      can_putreg(priv, UM324XF_CAN_TXBUF_OFFSET, w2);
    }

  /* Issue Transmission Request (TR) without corrupting CONFIG0 mode bits */

  can_write_config0_cmd(priv, CAN_CONFIG0_TR);
  NETDEV_TXPACKETS(&priv->dev);
  return OK;
}

static int um324xf_can_txpoll(FAR struct net_driver_s *dev)
{
  FAR struct um324xf_can_s *priv =
    (FAR struct um324xf_can_s *)dev->d_private;

  if (priv->dev.d_len > 0)
    {
      um324xf_can_transmit(priv);
      if (!um324xf_can_txready(priv))
        {
          return -EBUSY;
        }
    }

  return 0;
}

static void um324xf_can_txavail_work(FAR void *arg)
{
  FAR struct um324xf_can_s *priv = (FAR struct um324xf_can_s *)arg;

  net_lock();
  if (priv->bifup && um324xf_can_txready(priv))
    {
      devif_poll(&priv->dev, um324xf_can_txpoll);
    }

  net_unlock();
}

static int um324xf_can_txavail(FAR struct net_driver_s *dev)
{
  FAR struct um324xf_can_s *priv =
    (FAR struct um324xf_can_s *)dev->d_private;

  if (work_available(&priv->pollwork))
    {
      work_queue(CANWORK, &priv->pollwork, um324xf_can_txavail_work,
                 priv, 0);
    }

  return OK;
}

static void um324xf_can_drain_rxfifo(FAR struct um324xf_can_s *priv)
{
  while (true)
    {
      uint32_t rmc = (can_getreg(priv, UM324XF_CAN_CONFIG1_OFFSET) &
                      CAN_CONFIG1_RMC_MASK) >> CAN_CONFIG1_RMC_SHIFT;
      uint32_t cfg0 = can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET);

      if (rmc == 0 && (cfg0 & CAN_CONFIG0_RBS) == 0)
        {
          break;
        }

      uint32_t w0 = can_getreg(priv, UM324XF_CAN_RXBUF_OFFSET);
      uint32_t w1 = can_getreg(priv, UM324XF_CAN_RXBUF_OFFSET);
      uint32_t w2 = can_getreg(priv, UM324XF_CAN_RXBUF_OFFSET);
      uint32_t w3 = 0;

      bool eff    = (w0 & 0x80u) != 0;
      bool rtr    = (w0 & 0x40u) != 0;
      uint8_t dlc = (uint8_t)(w0 & 0x0fu);

      if (dlc > 8)
        {
          dlc = 8;
        }

      if (eff)
        {
          w3 = can_getreg(priv, UM324XF_CAN_RXBUF_OFFSET);
        }

      /* Release this frame in RX FIFO and decrement RMC */

      can_write_config0_cmd(priv, CAN_CONFIG0_RI);

      memset(&priv->rx_frame, 0, sizeof(priv->rx_frame));
      priv->rx_frame.can_dlc = dlc;

      if (eff)
        {
          uint32_t id = (((w0 >> 8)  & 0xffu) << 21) |
                        (((w0 >> 16) & 0xffu) << 13) |
                        (((w0 >> 24) & 0xffu) << 5)  |
                        ((w1 >> 3)   & 0x1fu);

          priv->rx_frame.can_id = id | CAN_EFF_FLAG;
          if (!rtr)
            {
              priv->rx_frame.data[0] = (uint8_t)((w1 >> 8)  & 0xffu);
              priv->rx_frame.data[1] = (uint8_t)((w1 >> 16) & 0xffu);
              priv->rx_frame.data[2] = (uint8_t)((w1 >> 24) & 0xffu);
              priv->rx_frame.data[3] = (uint8_t)((w2 >> 0)  & 0xffu);
              priv->rx_frame.data[4] = (uint8_t)((w2 >> 8)  & 0xffu);
              priv->rx_frame.data[5] = (uint8_t)((w2 >> 16) & 0xffu);
              priv->rx_frame.data[6] = (uint8_t)((w2 >> 24) & 0xffu);
              priv->rx_frame.data[7] = (uint8_t)((w3 >> 0)  & 0xffu);
            }
        }
      else
        {
          uint32_t id = (((w0 >> 8)  & 0xffu) << 3) |
                        (((w0 >> 21) & 0x07u));

          priv->rx_frame.can_id = id;
          if (!rtr)
            {
              priv->rx_frame.data[0] = (uint8_t)((w0 >> 24) & 0xffu);
              priv->rx_frame.data[1] = (uint8_t)((w1 >> 0)  & 0xffu);
              priv->rx_frame.data[2] = (uint8_t)((w1 >> 8)  & 0xffu);
              priv->rx_frame.data[3] = (uint8_t)((w1 >> 16) & 0xffu);
              priv->rx_frame.data[4] = (uint8_t)((w1 >> 24) & 0xffu);
              priv->rx_frame.data[5] = (uint8_t)((w2 >> 0)  & 0xffu);
              priv->rx_frame.data[6] = (uint8_t)((w2 >> 8)  & 0xffu);
              priv->rx_frame.data[7] = (uint8_t)((w2 >> 16) & 0xffu);
            }
        }

      if (rtr)
        {
          priv->rx_frame.can_id |= CAN_RTR_FLAG;
        }

      priv->dev.d_len = sizeof(struct can_frame);
      priv->dev.d_buf = (FAR uint8_t *)&priv->rx_frame;
      NETDEV_RXPACKETS(&priv->dev);
      can_input(&priv->dev);
      priv->dev.d_buf = (FAR uint8_t *)&priv->tx_frame;
    }
}

static void um324xf_can_irq_work(FAR void *arg)
{
  FAR struct um324xf_can_s *priv = (FAR struct um324xf_can_s *)arg;
  uint32_t cfg0;

  net_lock();

  if (!priv->bifup)
    {
      net_unlock();
      return;
    }

  cfg0 = can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET);

  /* Drain any pending received frames first */

  um324xf_can_drain_rxfifo(priv);

  /* Handle RX FIFO data overrun */

  if ((cfg0 & (CAN_CONFIG0_DOI | CAN_CONFIG0_DSO)) != 0)
    {
      priv->rx_overruns++;
      can_write_config0_cmd(priv, CAN_CONFIG0_RXF_CLR | CAN_CONFIG0_DOI);
    }

  /* Handle bus errors and automatic bus-off recovery */

  if ((cfg0 & (CAN_CONFIG0_BEI | CAN_CONFIG0_EPI |
               CAN_CONFIG0_EWI | CAN_CONFIG0_ALI)) != 0)
    {
      priv->bus_errors++;
      can_write_config0_cmd(priv, CAN_CONFIG0_BEI | CAN_CONFIG0_EPI |
                                  CAN_CONFIG0_EWI | CAN_CONFIG0_ALI);

      if ((cfg0 & CAN_CONFIG0_BS) != 0)
        {
          /* Clear RM (1 -> 0) to initiate 128 x 11 recessive bus-off exit */

          can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET,
                     CAN_CONFIG0_RM | CAN_CONFIG0_AFM);
          can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET, CAN_CONFIG0_AFM);
        }
    }

  /* Handle TX complete and poll upper layer for more frames */

  if ((cfg0 & CAN_CONFIG0_TI) != 0 || um324xf_can_txready(priv))
    {
      if ((cfg0 & CAN_CONFIG0_TI) != 0)
        {
          can_write_config0_cmd(priv, CAN_CONFIG0_TI);
          NETDEV_TXDONE(&priv->dev);
        }

      if (um324xf_can_txready(priv))
        {
          devif_poll(&priv->dev, um324xf_can_txpoll);
        }
    }

  /* Re-enable CAN interrupts in CONFIG1 */

  modifyreg32(priv->base + UM324XF_CAN_CONFIG1_OFFSET, 0,
              CAN_CONFIG1_RIM | CAN_CONFIG1_TIM | CAN_CONFIG1_DOIM |
              CAN_CONFIG1_EWIM | CAN_CONFIG1_EPIM);

  net_unlock();
}

static int um324xf_can_isr(int irq, FAR void *context, FAR void *arg)
{
  FAR struct um324xf_can_s *priv = (FAR struct um324xf_can_s *)arg;

  UNUSED(irq);
  UNUSED(context);

  /* Mask peripheral interrupts until LPWORK processes them */

  modifyreg32(priv->base + UM324XF_CAN_CONFIG1_OFFSET,
              CAN_CONFIG1_IMR_MASK, 0);

  work_queue(CANWORK, &priv->irqwork, um324xf_can_irq_work, priv, 0);
  return OK;
}

static int um324xf_can_ifup(FAR struct net_driver_s *dev)
{
  FAR struct um324xf_can_s *priv =
    (FAR struct um324xf_can_s *)dev->d_private;
  int ret;

  ret = um324xf_can_setup(priv);
  if (ret < 0)
    {
      return ret;
    }

  priv->bus_errors  = 0;
  priv->rx_overruns = 0;
  priv->bifup       = true;
  priv->dev.d_buf   = (FAR uint8_t *)&priv->tx_frame;

  modifyreg32(priv->base + UM324XF_CAN_CONFIG1_OFFSET, 0,
              CAN_CONFIG1_RIM | CAN_CONFIG1_TIM | CAN_CONFIG1_DOIM |
              CAN_CONFIG1_EWIM | CAN_CONFIG1_EPIM);

  up_enable_irq(priv->irq);
  return OK;
}

static int um324xf_can_ifdown(FAR struct net_driver_s *dev)
{
  FAR struct um324xf_can_s *priv =
    (FAR struct um324xf_can_s *)dev->d_private;
  irqstate_t flags;

  flags = enter_critical_section();
  up_disable_irq(priv->irq);
  priv->bifup = false;

  modifyreg32(UM324XF_RCM_APB3CKENR, 0, priv->clk_bit);
  modifyreg32(priv->base + UM324XF_CAN_CONFIG1_OFFSET,
              CAN_CONFIG1_IMR_MASK, 0);
  can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET,
             CAN_CONFIG0_RM | CAN_CONFIG0_AFM | CAN_CONFIG0_ISR_ALL);
  leave_critical_section(flags);

  return OK;
}

#ifdef CONFIG_NETDEV_IOCTL
static int um324xf_can_ioctl(FAR struct net_driver_s *dev, int cmd,
                             unsigned long arg)
{
  FAR struct um324xf_can_s *priv =
    (FAR struct um324xf_can_s *)dev->d_private;
  int ret = OK;

  switch (cmd)
    {
      case SIOCGCANBITRATE:
        {
          FAR struct can_ioctl_data_s *data =
            (FAR struct can_ioctl_data_s *)((uintptr_t)arg);

          data->arbi_bitrate = priv->baud;
          data->arbi_samplep = priv->samplep;
          data->data_bitrate = 0;
          data->data_samplep = 0;
        }
        break;

      case SIOCSCANBITRATE:
        {
          FAR struct can_ioctl_data_s *data =
            (FAR struct can_ioctl_data_s *)((uintptr_t)arg);
          uint32_t old_baud    = priv->baud;
          uint16_t old_samplep = priv->samplep;

          priv->baud = data->arbi_bitrate;
          if (data->arbi_samplep >= 50 && data->arbi_samplep <= 90)
            {
              priv->samplep = data->arbi_samplep;
            }

          ret = um324xf_can_bittiming(priv);
          if (ret < 0)
            {
              priv->baud    = old_baud;
              priv->samplep = old_samplep;
            }
        }
        break;

      case SIOCCANRECOVERY:
        if ((can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET) &
             CAN_CONFIG0_BS) != 0)
          {
            can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET,
                       CAN_CONFIG0_RM | CAN_CONFIG0_AFM);
            can_putreg(priv, UM324XF_CAN_CONFIG0_OFFSET, CAN_CONFIG0_AFM);
          }
        break;

      case SIOCGCANERRORS:
        {
          FAR struct can_ioctl_errors_s *errs =
            (FAR struct can_ioctl_errors_s *)((uintptr_t)arg);
          uint32_t cfg0  = can_getreg(priv, UM324XF_CAN_CONFIG0_OFFSET);
          uint32_t errcr = can_getreg(priv, UM324XF_CAN_ERRCR_OFFSET);
          uint8_t rxerr =
            (uint8_t)((errcr >> CAN_ERRCR_RXERR_SHIFT) & 0xffu);
          uint8_t txerr =
            (uint8_t)((errcr >> CAN_ERRCR_TXERR_SHIFT) & 0xffu);

          if ((cfg0 & CAN_CONFIG0_BS) != 0)
            {
              errs->state = CAN_ERRSTATE_BUSOFF;
            }
          else if (rxerr >= 128u || txerr >= 128u)
            {
              errs->state = CAN_ERRSTATE_PASSIVE;
            }
          else if ((cfg0 & CAN_CONFIG0_ES) != 0 ||
                   rxerr >= 96u || txerr >= 96u)
            {
              errs->state = CAN_ERRSTATE_WARNING;
            }
          else
            {
              errs->state = CAN_ERRSTATE_ACTIVE;
            }

          errs->txerr       = txerr;
          errs->rxerr       = rxerr;
          errs->errors      = priv->bus_errors;
          errs->rx_overruns = priv->rx_overruns;
        }
        break;

      default:
        ret = -ENOTTY;
        break;
    }

  return ret;
}
#endif /* CONFIG_NETDEV_IOCTL */

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_cansockinitialize
 *
 * Description:
 *   Initialize 0-based hardware CAN instance (0 = CAN0, 1 = CAN1) as a
 *   NuttX SocketCAN network device (can0, can1).
 *
 ****************************************************************************/

int um324xf_cansockinitialize(int intf)
{
  FAR struct um324xf_can_s *priv = NULL;

  switch (intf)
    {
#ifdef CONFIG_UM324XF_CAN0
      case 0:
        priv = &g_can0priv;
        break;
#endif
#ifdef CONFIG_UM324XF_CAN1
      case 1:
        priv = &g_can1priv;
        break;
#endif
      default:
        return -EINVAL;
    }

  um324xf_configgpio(priv->rx_pin);
  um324xf_configgpio(priv->tx_pin);

  irq_attach(priv->irq, um324xf_can_isr, priv);

  priv->dev.d_ifup    = um324xf_can_ifup;
  priv->dev.d_ifdown  = um324xf_can_ifdown;
  priv->dev.d_txavail = um324xf_can_txavail;
#ifdef CONFIG_NETDEV_IOCTL
  priv->dev.d_ioctl   = um324xf_can_ioctl;
#endif
  priv->dev.d_private = priv;

  um324xf_can_ifdown(&priv->dev);

  return netdev_register(&priv->dev, NET_LL_CAN);
}

#endif /* CONFIG_UM324XF_CAN_SOCKET */
