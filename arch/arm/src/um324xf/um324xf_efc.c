/****************************************************************************
 * arch/arm/src/um324xf/um324xf_efc.c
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

#include <nuttx/irq.h>
#include <nuttx/progmem.h>

#include "arm_internal.h"
#include "um324xf_rcc.h"
#include "um324xf_efc.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define EFC_ERASED_BYTE 0xffu
#define EFC_ERASED_WORD 0xfffffffful
#define EFC_WAIT_LOOPS  4000000ul

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static bool um324xf_efc_normalize_addr(size_t addr, FAR size_t *offset)
{
  if (addr >= UM324XF_FLASH_ALIAS_BASE &&
      addr < (UM324XF_FLASH_ALIAS_BASE + UM324XF_FLASH_SIZE))
    {
      *offset = addr - UM324XF_FLASH_ALIAS_BASE;
      return true;
    }

  if (addr < UM324XF_FLASH_SIZE)
    {
      *offset = addr;
      return true;
    }

  return false;
}

static bool um324xf_efc_wait_ready(void)
{
  uint32_t timeout = EFC_WAIT_LOOPS;

  while ((getreg32(UM324XF_EFC_STATUS) & EFC_STATUS_RDYS) == 0)
    {
      if (--timeout == 0)
        {
          return false;
        }
    }

  return true;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

size_t up_progmem_neraseblocks(void)
{
  return UM324XF_EFC_NPAGES;
}

bool up_progmem_isuniform(void)
{
  return true;
}

size_t up_progmem_pagesize(size_t page)
{
  UNUSED(page);
  return UM324XF_EFC_PAGE_SIZE;
}

size_t up_progmem_erasesize(size_t block)
{
  UNUSED(block);
  return UM324XF_EFC_PAGE_SIZE;
}

ssize_t up_progmem_getpage(size_t addr)
{
  size_t offset;

  if (!um324xf_efc_normalize_addr(addr, &offset))
    {
      return -EFAULT;
    }

  return (ssize_t)(offset / UM324XF_EFC_PAGE_SIZE);
}

size_t up_progmem_getaddress(size_t page)
{
  if (page >= UM324XF_EFC_NPAGES)
    {
      return SIZE_MAX;
    }

  return UM324XF_FLASH_BASE + (page * UM324XF_EFC_PAGE_SIZE);
}

uint8_t up_progmem_erasestate(void)
{
  return EFC_ERASED_BYTE;
}

ssize_t up_progmem_ispageerased(size_t page)
{
  size_t addr;
  size_t count;
  size_t written = 0;

  if (page >= UM324XF_EFC_NPAGES)
    {
      return -EFAULT;
    }

  addr = up_progmem_getaddress(page);
  for (count = UM324XF_EFC_PAGE_SIZE; count > 0; count--, addr++)
    {
      if (getreg8(addr) != EFC_ERASED_BYTE)
        {
          written++;
        }
    }

  return (ssize_t)written;
}

ssize_t up_progmem_eraseblock(size_t block)
{
  uintptr_t page_addr;
  irqstate_t flags;
  uint32_t intstat;
  ssize_t ret = (ssize_t)UM324XF_EFC_PAGE_SIZE;

  if (block >= UM324XF_EFC_NPAGES)
    {
      return -EFAULT;
    }

  page_addr = (uintptr_t)up_progmem_getaddress(block);

  flags = enter_critical_section();

  if (!um324xf_efc_wait_ready())
    {
      leave_critical_section(flags);
      return -EIO;
    }

  putreg32(EFC_INTSTATUS_ALL, UM324XF_EFC_INTSTATUS);
  putreg32(EFC_CTRL_PERASES | EFC_CTRL_ERASEVE, UM324XF_EFC_CTRL);
  putreg32(EFC_SEC_UNLOCK_KEY, UM324XF_EFC_SEC);
  putreg32(EFC_ERASED_WORD, page_addr);

  if (!um324xf_efc_wait_ready())
    {
      ret = -EIO;
    }
  else
    {
      intstat = getreg32(UM324XF_EFC_INTSTATUS);
      if ((intstat & EFC_INTSTATUS_OPDS) == 0)
        {
          ret = -EROFS;
        }
      else if ((intstat & EFC_INTSTATUS_EVFS) != 0)
        {
          ret = -EIO;
        }
    }

  putreg32(0, UM324XF_EFC_CTRL);
  putreg32(EFC_INTSTATUS_ALL, UM324XF_EFC_INTSTATUS);

  /* ICACHE and DCACHE do not snoop EFC erase operations */

  um324xf_icache_restart();
  um324xf_dcache_restart();

  leave_critical_section(flags);

  if (ret > 0 && up_progmem_ispageerased(block) != 0)
    {
      return -EIO;
    }

  return ret;
}

ssize_t up_progmem_write(size_t addr, FAR const void *buf, size_t count)
{
  FAR const uint8_t *src = (FAR const uint8_t *)buf;
  size_t offset;
  size_t remaining;
  uintptr_t dst;
  irqstate_t flags;
  ssize_t ret = (ssize_t)count;

  if (count == 0)
    {
      return 0;
    }

  if ((addr & 3u) != 0 || (count & 3u) != 0)
    {
      return -EINVAL;
    }

  if (!um324xf_efc_normalize_addr(addr, &offset) ||
      (offset + count) > UM324XF_FLASH_SIZE)
    {
      return -EFAULT;
    }

  dst = UM324XF_FLASH_BASE + offset;

  flags = enter_critical_section();

  if (!um324xf_efc_wait_ready())
    {
      leave_critical_section(flags);
      return -EIO;
    }

  putreg32(EFC_CTRL_PROGS | EFC_CTRL_PROGVE, UM324XF_EFC_CTRL);

  for (remaining = count; remaining > 0; remaining -= 4, dst += 4, src += 4)
    {
      uint32_t word;
      uint32_t intstat;

      memcpy(&word, src, sizeof(word));

      /* EFC->SEC auto-locks after EVERY single word store */

      putreg32(EFC_INTSTATUS_ALL, UM324XF_EFC_INTSTATUS);
      putreg32(EFC_SEC_UNLOCK_KEY, UM324XF_EFC_SEC);
      putreg32(word, dst);

      if (!um324xf_efc_wait_ready())
        {
          ret = -EIO;
          break;
        }

      intstat = getreg32(UM324XF_EFC_INTSTATUS);
      if ((intstat & EFC_INTSTATUS_OPDS) == 0)
        {
          ret = -EROFS;
          break;
        }

      if ((intstat & EFC_INTSTATUS_PVFS) != 0)
        {
          ret = -EIO;
          break;
        }
    }

  putreg32(0, UM324XF_EFC_CTRL);
  putreg32(EFC_INTSTATUS_ALL, UM324XF_EFC_INTSTATUS);

  /* Refresh ICACHE and DCACHE so CPU reads back freshly programmed words */

  um324xf_icache_restart();
  um324xf_dcache_restart();

  leave_critical_section(flags);

  if (ret > 0 && memcmp((FAR const void *)(UM324XF_FLASH_BASE + offset),
                        buf, count) != 0)
    {
      return -EIO;
    }

  return ret;
}
