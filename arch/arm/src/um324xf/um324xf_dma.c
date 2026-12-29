/****************************************************************************
 * arch/arm/src/um324xf/um324xf_dma.c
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
#include <assert.h>
#include <debug.h>

#include <nuttx/irq.h>
#include <nuttx/arch.h>
#include <nuttx/mutex.h>

#include "arm_internal.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_dma.h"

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct um324xf_dmachan_s
{
  uintptr_t      ctrl_base;
  uint8_t        ctrl;
  uint8_t        chan;
  uint8_t        irq;
  uint8_t        req;
  uint16_t       ntransfers;
  bool           inuse;
  dma_callback_t callback;
  FAR void      *arg;
};

/****************************************************************************
 * Private Data
 ****************************************************************************/

static mutex_t g_dmalock = NXMUTEX_INITIALIZER;

static struct um324xf_dmachan_s g_dmachans[16] =
{
  { UM324XF_DMA0_BASE, 0, 0, UM324XF_IRQ_DMA0_CH0, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 1, UM324XF_IRQ_DMA0_CH1, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 2, UM324XF_IRQ_DMA0_CH2, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 3, UM324XF_IRQ_DMA0_CH3, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 4, UM324XF_IRQ_DMA0_CH4, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 5, UM324XF_IRQ_DMA0_CH5, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 6, UM324XF_IRQ_DMA0_CH6, 0, 0, false, NULL, NULL },
  { UM324XF_DMA0_BASE, 0, 7, UM324XF_IRQ_DMA0_CH7, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 0, UM324XF_IRQ_DMA1_CH0, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 1, UM324XF_IRQ_DMA1_CH1, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 2, UM324XF_IRQ_DMA1_CH2, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 3, UM324XF_IRQ_DMA1_CH3, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 4, UM324XF_IRQ_DMA1_CH4, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 5, UM324XF_IRQ_DMA1_CH5, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 6, UM324XF_IRQ_DMA1_CH6, 0, 0, false, NULL, NULL },
  { UM324XF_DMA1_BASE, 1, 7, UM324XF_IRQ_DMA1_CH7, 0, 0, false, NULL, NULL },
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static int um324xf_dmaisr(int irq, FAR void *context, FAR void *arg)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)arg;
  uintptr_t base;
  uint32_t bit;
  uint8_t status = 0;

  UNUSED(irq);
  UNUSED(context);
  DEBUGASSERT(dmachan != NULL);

  base = dmachan->ctrl_base;
  bit  = 1ul << dmachan->chan;

  if ((getreg32(base + UM324XF_DMA_STATUSTFR_OFFSET) & bit) != 0)
    {
      putreg32(bit, base + UM324XF_DMA_CLEARTFR_OFFSET);
      status |= UM324XF_DMA_INT_TFR;
    }

  if ((getreg32(base + UM324XF_DMA_STATUSBLOCK_OFFSET) & bit) != 0)
    {
      putreg32(bit, base + UM324XF_DMA_CLEARBLOCK_OFFSET);
      status |= UM324XF_DMA_INT_BLOCK;
    }

  if ((getreg32(base + UM324XF_DMA_STATUSERR_OFFSET) & bit) != 0)
    {
      putreg32(bit, base + UM324XF_DMA_CLEARERR_OFFSET);
      status |= UM324XF_DMA_INT_ERR;
    }

  putreg32(bit, base + UM324XF_DMA_CLEARSRCT_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARDSTT_OFFSET);

  if (status != 0 && dmachan->callback != NULL)
    {
      dmachan->callback((DMA_HANDLE)dmachan, status, dmachan->arg);
    }

  return OK;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void weak_function arm_dma_initialize(void)
{
  int i;

#ifdef CONFIG_UM324XF_DMA0
  modifyreg32(UM324XF_RCM_AHB0CKENR, 0, RCM_AHB0_DMA0);
  putreg32(UM324XF_DMA_WE_CLR(0xffu),
           UM324XF_DMA0_BASE + UM324XF_DMA_CHENREG_OFFSET);
  putreg32(0xffu, UM324XF_DMA0_BASE + UM324XF_DMA_CLEARTFR_OFFSET);
  putreg32(0xffu, UM324XF_DMA0_BASE + UM324XF_DMA_CLEARBLOCK_OFFSET);
  putreg32(0xffu, UM324XF_DMA0_BASE + UM324XF_DMA_CLEARSRCT_OFFSET);
  putreg32(0xffu, UM324XF_DMA0_BASE + UM324XF_DMA_CLEARDSTT_OFFSET);
  putreg32(0xffu, UM324XF_DMA0_BASE + UM324XF_DMA_CLEARERR_OFFSET);
  putreg32(DMA_CFGREG_DMA_EN, UM324XF_DMA0_BASE + UM324XF_DMA_CFGREG_OFFSET);
#endif

#ifdef CONFIG_UM324XF_DMA1
  modifyreg32(UM324XF_RCM_AHB0CKENR, 0, RCM_AHB0_DMA1);
  putreg32(UM324XF_DMA_WE_CLR(0xffu),
           UM324XF_DMA1_BASE + UM324XF_DMA_CHENREG_OFFSET);
  putreg32(0xffu, UM324XF_DMA1_BASE + UM324XF_DMA_CLEARTFR_OFFSET);
  putreg32(0xffu, UM324XF_DMA1_BASE + UM324XF_DMA_CLEARBLOCK_OFFSET);
  putreg32(0xffu, UM324XF_DMA1_BASE + UM324XF_DMA_CLEARSRCT_OFFSET);
  putreg32(0xffu, UM324XF_DMA1_BASE + UM324XF_DMA_CLEARDSTT_OFFSET);
  putreg32(0xffu, UM324XF_DMA1_BASE + UM324XF_DMA_CLEARERR_OFFSET);
  putreg32(DMA_CFGREG_DMA_EN, UM324XF_DMA1_BASE + UM324XF_DMA_CFGREG_OFFSET);
#endif

  for (i = 0; i < 16; i++)
    {
      if ((g_dmachans[i].ctrl == 0 &&
#ifdef CONFIG_UM324XF_DMA0
           true
#else
           false
#endif
          ) ||
          (g_dmachans[i].ctrl == 1 &&
#ifdef CONFIG_UM324XF_DMA1
           true
#else
           false
#endif
          ))
        {
          irq_attach(g_dmachans[i].irq, um324xf_dmaisr, &g_dmachans[i]);
          up_enable_irq(g_dmachans[i].irq);
        }
    }
}

DMA_HANDLE um324xf_dmachannel(uint16_t dmaspec)
{
  FAR struct um324xf_dmachan_s *dmachan = NULL;
  unsigned int ctrl = UM324XF_DMACHAN_CTRL(dmaspec);
  unsigned int req  = UM324XF_DMACHAN_REQ(dmaspec);
  unsigned int base_idx = ctrl * 8;
  unsigned int i;

  nxmutex_lock(&g_dmalock);

  for (i = base_idx; i < base_idx + 8; i++)
    {
      if (!g_dmachans[i].inuse)
        {
          g_dmachans[i].inuse      = true;
          g_dmachans[i].req        = (uint8_t)req;
          g_dmachans[i].ntransfers = 0;
          g_dmachans[i].callback   = NULL;
          g_dmachans[i].arg        = NULL;
          dmachan                  = &g_dmachans[i];
          break;
        }
    }

  nxmutex_unlock(&g_dmalock);
  return (DMA_HANDLE)dmachan;
}

void um324xf_dmafree(DMA_HANDLE handle)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)handle;

  if (dmachan != NULL)
    {
      um324xf_dmastop(handle);

      nxmutex_lock(&g_dmalock);
      dmachan->inuse    = false;
      dmachan->callback = NULL;
      dmachan->arg      = NULL;
      nxmutex_unlock(&g_dmalock);
    }
}

void um324xf_dmasetup(DMA_HANDLE handle,
                      FAR const struct um324xf_dmacfg_s *cfg)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)handle;
  uintptr_t chbase;
  uint32_t ttfc;
  uint32_t sar;
  uint32_t dar;
  uint32_t cfgreg;
  uint32_t cfgh;

  DEBUGASSERT(dmachan != NULL && cfg != NULL);

  um324xf_dmastop(handle);

  chbase = dmachan->ctrl_base + UM324XF_DMA_CH_OFFSET(dmachan->chan);
  ttfc   = cfg->ctl & (3ul << DMA_CTL_TT_FC_SHIFT);

  if (ttfc == DMA_CTL_TT_M2P)
    {
      sar    = cfg->maddr;
      dar    = cfg->paddr;
      cfgreg = (cfg->cfg & ~DMA_CFG_HS_SEL_DST_SW) | DMA_CFG_HS_SEL_SRC_SW;
    }
  else if (ttfc == DMA_CTL_TT_P2M)
    {
      sar    = cfg->paddr;
      dar    = cfg->maddr;
      cfgreg = (cfg->cfg & ~DMA_CFG_HS_SEL_SRC_SW) | DMA_CFG_HS_SEL_DST_SW;
    }
  else
    {
      sar    = cfg->paddr;
      dar    = cfg->maddr;
      cfgreg = cfg->cfg | DMA_CFG_HS_SEL_SRC_SW | DMA_CFG_HS_SEL_DST_SW;
    }

  /* Enforce MAX_ABRST_1 (bit 20) so DMA bursts never starve Cortex-M4 bus */

  cfgreg |= DMA_CFG_MAX_ABRST_1;

  cfgh = DMA_CFGH_PROTCTL_DEFAULT |
         ((uint32_t)dmachan->req << DMA_CFGH_SRC_PER_SHIFT) |
         ((uint32_t)dmachan->req << DMA_CFGH_DEST_PER_SHIFT);

  dmachan->ntransfers = cfg->ntransfers & DMA_CTLH_BLOCK_TS_MASK;

  putreg32(sar, chbase + UM324XF_DMA_CH_SAR_OFFSET);
  putreg32(dar, chbase + UM324XF_DMA_CH_DAR_OFFSET);
  putreg32(cfg->ctl | DMA_CTL_INT_EN, chbase + UM324XF_DMA_CH_CTL_OFFSET);
  putreg32(dmachan->ntransfers, chbase + UM324XF_DMA_CH_CTLH_OFFSET);
  putreg32(cfgreg, chbase + UM324XF_DMA_CH_CFG_OFFSET);
  putreg32(cfgh, chbase + UM324XF_DMA_CH_CFGH_OFFSET);
}

void um324xf_dmastart(DMA_HANDLE handle, dma_callback_t callback,
                      FAR void *arg, bool circular)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)handle;
  uintptr_t base;
  uintptr_t chbase;
  uint32_t bit;
  uint32_t cfgreg;

  DEBUGASSERT(dmachan != NULL);

  base   = dmachan->ctrl_base;
  chbase = base + UM324XF_DMA_CH_OFFSET(dmachan->chan);
  bit    = 1ul << dmachan->chan;

  dmachan->callback = callback;
  dmachan->arg      = arg;

  cfgreg = getreg32(chbase + UM324XF_DMA_CH_CFG_OFFSET);
  if (circular)
    {
      uint32_t ttfc = getreg32(chbase + UM324XF_DMA_CH_CTL_OFFSET) &
                      (3ul << DMA_CTL_TT_FC_SHIFT);

      if (ttfc == DMA_CTL_TT_M2P)
        {
          cfgreg |= DMA_CFG_RELOAD_SRC;
        }
      else
        {
          cfgreg |= DMA_CFG_RELOAD_DST;
        }
    }
  else
    {
      cfgreg &= ~(DMA_CFG_RELOAD_SRC | DMA_CFG_RELOAD_DST);
    }

  putreg32(cfgreg, chbase + UM324XF_DMA_CH_CFG_OFFSET);

  putreg32(bit, base + UM324XF_DMA_CLEARTFR_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARBLOCK_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARSRCT_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARDSTT_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARERR_OFFSET);

  if (callback != NULL)
    {
      if (circular)
        {
          putreg32(UM324XF_DMA_WE_SET(bit),
                   base + UM324XF_DMA_MASKBLOCK_OFFSET);
        }
      else
        {
          putreg32(UM324XF_DMA_WE_SET(bit),
                   base + UM324XF_DMA_MASKTFR_OFFSET);
        }

      putreg32(UM324XF_DMA_WE_SET(bit), base + UM324XF_DMA_MASKERR_OFFSET);
    }

  putreg32(UM324XF_DMA_WE_SET(bit), base + UM324XF_DMA_CHENREG_OFFSET);
}

void um324xf_dmastop(DMA_HANDLE handle)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)handle;
  uintptr_t base;
  uint32_t bit;
  uint32_t timeout = 50000u;

  if (dmachan == NULL)
    {
      return;
    }

  base = dmachan->ctrl_base;
  bit  = 1ul << dmachan->chan;

  putreg32(UM324XF_DMA_WE_CLR(bit), base + UM324XF_DMA_MASKTFR_OFFSET);
  putreg32(UM324XF_DMA_WE_CLR(bit), base + UM324XF_DMA_MASKBLOCK_OFFSET);
  putreg32(UM324XF_DMA_WE_CLR(bit), base + UM324XF_DMA_MASKERR_OFFSET);
  putreg32(UM324XF_DMA_WE_CLR(bit), base + UM324XF_DMA_CHENREG_OFFSET);

  while ((getreg32(base + UM324XF_DMA_CHENREG_OFFSET) & bit) != 0)
    {
      if (--timeout == 0)
        {
          break;
        }
    }

  putreg32(bit, base + UM324XF_DMA_CLEARTFR_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARBLOCK_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARSRCT_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARDSTT_OFFSET);
  putreg32(bit, base + UM324XF_DMA_CLEARERR_OFFSET);
}

size_t um324xf_dmaresidual(DMA_HANDLE handle)
{
  FAR struct um324xf_dmachan_s *dmachan =
    (FAR struct um324xf_dmachan_s *)handle;
  uintptr_t chbase;
  uint32_t bit;
  uint32_t done;

  if (dmachan == NULL)
    {
      return 0;
    }

  bit = 1ul << dmachan->chan;
  if ((getreg32(dmachan->ctrl_base + UM324XF_DMA_CHENREG_OFFSET) & bit) == 0)
    {
      return 0;
    }

  /* UM324xF CTLH.BLOCK_TS counts UP from 0 as items are transferred */

  chbase = dmachan->ctrl_base + UM324XF_DMA_CH_OFFSET(dmachan->chan);
  done   = getreg32(chbase + UM324XF_DMA_CH_CTLH_OFFSET) &
           DMA_CTLH_BLOCK_TS_MASK;

  if (done >= dmachan->ntransfers)
    {
      return 0;
    }

  return (size_t)(dmachan->ntransfers - done);
}
