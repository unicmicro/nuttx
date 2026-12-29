/****************************************************************************
 * arch/arm/src/um324xf/um324xf_usbdev.c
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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <debug.h>

#include <nuttx/arch.h>
#include <nuttx/irq.h>
#include <nuttx/kmalloc.h>
#include <nuttx/usb/usb.h>
#include <nuttx/usb/usbdev.h>
#include <nuttx/usb/usbdev_trace.h>

#include "arm_internal.h"
#include "nvic.h"
#include "hardware/um324xf_rcm.h"
#include "um324xf_gpio.h"
#include "um324xf_usbdev.h"

#ifdef CONFIG_UM324XF_USBDEV

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Enabled controller interrupts: SUDAV and EPx_OUT are polled as raw status
 * on EPx_ACK wakeups because SUDAV asserts 1..2 us before EP0_ACK completes.
 */

#define UM324XF_USB_IRQ_ENABLED \
  (USB_INT_BUS_RESET | USB_INT_SUSPEND | USB_INT_RESUME | \
   USB_INT_EP_ACK(0) | USB_INT_EP_ACK(1) | USB_INT_EP_ACK(2) | \
   USB_INT_EP_ACK(3) | USB_INT_EP_ACK(4))

/* Raw flags preserved across top-of-pass INTCLR snapshot clear */

#define UM324XF_USB_IRQ_KEEP \
  (USB_INT_SUDAV | \
   USB_INT_EP_OUT(0) | USB_INT_EP_OUT(1) | USB_INT_EP_OUT(2) | \
   USB_INT_EP_OUT(3) | USB_INT_EP_OUT(4))

#ifndef GPIO_USB_DM
#  define GPIO_USB_DM (GPIO_PORTA | GPIO_PIN11 | GPIO_ANALOG | GPIO_FLOAT)
#endif
#ifndef GPIO_USB_DP
#  define GPIO_USB_DP (GPIO_PORTA | GPIO_PIN12 | GPIO_ANALOG | GPIO_FLOAT)
#endif

/****************************************************************************
 * Private Types
 ****************************************************************************/

enum um324xf_ep0state_e
{
  EP0STATE_IDLE = 0,
  EP0STATE_DATA_IN,
  EP0STATE_DATA_OUT,
  EP0STATE_SETUP_OUT,
  EP0STATE_STATUS_IN,
  EP0STATE_STATUS_OUT,
};

struct um324xf_req_s
{
  struct usbdev_req_s   req;
  FAR struct um324xf_req_s *flink;
};

struct um324xf_usbdev_s;

struct um324xf_ep_s
{
  struct usbdev_ep_s        ep;
  FAR struct um324xf_usbdev_s *dev;
  FAR struct um324xf_req_s *head;
  FAR struct um324xf_req_s *tail;
  uint8_t                   epphy;
  uint8_t                   out_toggle;
  uint8_t                   last_txbytes;
  bool                      in;
  bool                      txbusy;
  bool                      txnullpkt;
  bool                      rxarmed;
  bool                      stalled;
};

struct um324xf_usbdev_s
{
  struct usbdev_s               usbdev;
  FAR struct usbdevclass_driver_s *driver;
  struct usb_ctrlreq_s          ctrl;
  struct um324xf_ep_s           eplist[UM324XF_USB_NEP];

  uint8_t                       ep0data[UM324XF_USB_MAXPACKET];
  uint16_t                      ep0datlen;
  uint16_t                      ep0reqlen;
  uint32_t                      ep0_pending;
  uint8_t                       ep0state;
  uint8_t                       ep0_out_toggle;
  uint8_t                       epavail;
  bool                          in_handler;
  bool                          ep0_in_armed;
  bool                          ep0_local_in;
  bool                          ep0_stalled;
  bool                          selfpowered;
  bool                          suspended;
};

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

/* Endpoint operations */

static int  um324xf_ep_configure(FAR struct usbdev_ep_s *ep,
                                 FAR const struct usb_epdesc_s *desc,
                                 bool last);
static int  um324xf_ep_disable(FAR struct usbdev_ep_s *ep);
static FAR struct usbdev_req_s *um324xf_ep_allocreq(
                                 FAR struct usbdev_ep_s *ep);
static void um324xf_ep_freereq(FAR struct usbdev_ep_s *ep,
                               FAR struct usbdev_req_s *req);
static int  um324xf_ep_submit(FAR struct usbdev_ep_s *ep,
                              FAR struct usbdev_req_s *req);
static int  um324xf_ep_cancel(FAR struct usbdev_ep_s *ep,
                              FAR struct usbdev_req_s *req);
static int  um324xf_ep_stall(FAR struct usbdev_ep_s *ep, bool resume);

/* USB device controller operations */

static FAR struct usbdev_ep_s *um324xf_allocep(FAR struct usbdev_s *dev,
                                               uint8_t epno, bool in,
                                               uint8_t eptype);
static void um324xf_freeep(FAR struct usbdev_s *dev,
                           FAR struct usbdev_ep_s *ep);
static int  um324xf_getframe(FAR struct usbdev_s *dev);
static int  um324xf_wakeup(FAR struct usbdev_s *dev);
static int  um324xf_selfpowered(FAR struct usbdev_s *dev, bool selfpowered);
static int  um324xf_pullup(FAR struct usbdev_s *dev, bool enable);

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct usbdev_epops_s g_epops =
{
  .configure = um324xf_ep_configure,
  .disable   = um324xf_ep_disable,
  .allocreq  = um324xf_ep_allocreq,
  .freereq   = um324xf_ep_freereq,
  .submit    = um324xf_ep_submit,
  .cancel    = um324xf_ep_cancel,
  .stall     = um324xf_ep_stall,
};

static const struct usbdev_ops_s g_devops =
{
  .allocep     = um324xf_allocep,
  .freeep      = um324xf_freeep,
  .getframe    = um324xf_getframe,
  .wakeup      = um324xf_wakeup,
  .selfpowered = um324xf_selfpowered,
  .pullup      = um324xf_pullup,
};

static struct um324xf_usbdev_s g_usbdev;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void usb_hold_delay(void)
{
  volatile int i;

  for (i = 0; i < 32; i++)
    {
      __asm__ __volatile__ ("nop");
    }
}

static inline uint8_t usb_ep_out_toggle(uint8_t epphy)
{
  return ((getreg32(UM324XF_USB_EPCSR(epphy)) &
           USB_EPCSR_OUT_TOG_WANT) != 0) ? 1u : 0u;
}

static void um324xf_modify_epcsr(uint8_t epphy, uint32_t clearbits,
                                 uint32_t setbits)
{
  uint32_t mask = (epphy == 0) ? USB_EP0CSR_ACTION_MASK :
                                 USB_EPNCSR_ACTION_MASK;
  uint32_t csr  = getreg32(UM324XF_USB_EPCSR(epphy)) & ~mask;

  csr = (csr & ~clearbits) | setbits;
  putreg32(csr, UM324XF_USB_EPCSR(epphy));
}

static void um324xf_ep0_commit(FAR struct um324xf_usbdev_s *priv)
{
  uint32_t bits = priv->ep0_pending;

  if (bits != 0)
    {
      priv->ep0_pending = 0;
      um324xf_modify_epcsr(0, 0, bits);
    }
}

static void um324xf_ep0_queue(FAR struct um324xf_usbdev_s *priv,
                              uint32_t bits)
{
  priv->ep0_pending |= bits;
  if (!priv->in_handler)
    {
      um324xf_ep0_commit(priv);
    }
}

static void um324xf_write_epmem(uint8_t epphy, FAR const uint8_t *src,
                                size_t len)
{
  FAR volatile uint8_t *dst =
    (FAR volatile uint8_t *)UM324XF_USB_EPMEM(epphy);
  size_t i;

  for (i = 0; i < len; i++)
    {
      dst[i] = src[i];
    }
}

static void um324xf_read_epmem(uint8_t epphy, FAR uint8_t *dst, size_t len)
{
  FAR const volatile uint8_t *src =
    (FAR const volatile uint8_t *)UM324XF_USB_EPMEM(epphy);
  size_t i;

  for (i = 0; i < len; i++)
    {
      dst[i] = src[i];
    }
}

static FAR struct um324xf_req_s *
um324xf_req_dequeue(FAR struct um324xf_ep_s *privep)
{
  FAR struct um324xf_req_s *ret = privep->head;

  if (ret != NULL)
    {
      privep->head = ret->flink;
      if (privep->head == NULL)
        {
          privep->tail = NULL;
        }

      ret->flink = NULL;
    }

  return ret;
}

static void um324xf_req_enqueue(FAR struct um324xf_ep_s *privep,
                                FAR struct um324xf_req_s *req)
{
  req->flink = NULL;
  if (privep->head == NULL)
    {
      privep->head = req;
      privep->tail = req;
    }
  else
    {
      privep->tail->flink = req;
      privep->tail        = req;
    }
}

static void um324xf_req_complete(FAR struct um324xf_ep_s *privep,
                                 int16_t result)
{
  FAR struct um324xf_req_s *privreq = um324xf_req_dequeue(privep);

  if (privreq != NULL)
    {
      privreq->req.result = result;
      if (privreq->req.callback != NULL)
        {
          privreq->req.callback(&privep->ep, &privreq->req);
        }
    }
}

static void um324xf_cancel_requests(FAR struct um324xf_ep_s *privep,
                                    int16_t status)
{
  privep->txbusy    = false;
  privep->txnullpkt = false;
  privep->rxarmed   = false;

  while (privep->head != NULL)
    {
      um324xf_req_complete(privep, status);
    }
}

static void um324xf_ep0_stall(FAR struct um324xf_usbdev_s *priv)
{
  if (!priv->ep0_stalled)
    {
      uint32_t bits = USB_EPCSR_SEND_STALL;

      if (priv->ep0_in_armed)
        {
          putreg32(0, UM324XF_USB_EPSENDBN(0));
        }

      priv->ep0_in_armed = false;
      priv->ep0_local_in = false;
      priv->ep0state     = EP0STATE_IDLE;
      priv->ep0_stalled  = true;
      priv->ep0_pending  = 0;

      if ((getreg32(UM324XF_USB_EPCSR(0)) & USB_EPCSR_SEND_STALL_DONE) != 0)
        {
          bits |= USB_EPCSR_SEND_STALL_DONE;
        }

      um324xf_ep0_queue(priv, bits);
    }
}

static void um324xf_ep0_start_local_in(FAR struct um324xf_usbdev_s *priv,
                                       FAR const uint8_t *data, size_t len)
{
  if (len > UM324XF_USB_MAXPACKET)
    {
      len = UM324XF_USB_MAXPACKET;
    }

  if (len > 0 && data != NULL)
    {
      um324xf_write_epmem(0, data, len);
    }

  putreg32((uint32_t)len, UM324XF_USB_EPSENDBN(0));
  priv->ep0_in_armed = true;
  priv->ep0_local_in = true;
  priv->ep0state     = (len > 0) ? EP0STATE_DATA_IN : EP0STATE_STATUS_IN;
  um324xf_ep0_queue(priv, USB_EPCSR_DATA_START);
}

static void um324xf_wrrequest(FAR struct um324xf_usbdev_s *priv,
                              FAR struct um324xf_ep_s *privep)
{
  FAR struct um324xf_req_s *privreq = privep->head;
  size_t bytesleft;
  size_t pktlen;

  if (privreq == NULL)
    {
      privep->txbusy = false;
      return;
    }

  bytesleft = privreq->req.len - privreq->req.xfrd;
  pktlen    = bytesleft;
  if (pktlen > privep->ep.maxpacket)
    {
      pktlen = privep->ep.maxpacket;
    }

  if (pktlen > UM324XF_USB_MAXPACKET)
    {
      pktlen = UM324XF_USB_MAXPACKET;
    }

  if (pktlen > 0)
    {
      um324xf_write_epmem(privep->epphy,
                          privreq->req.buf + privreq->req.xfrd, pktlen);
    }

  putreg32((uint32_t)pktlen, UM324XF_USB_EPSENDBN(privep->epphy));

  privep->txbusy       = true;
  privep->last_txbytes = (uint8_t)pktlen;
  privep->txnullpkt    =
    ((privreq->req.flags & USBDEV_REQFLAGS_NULLPKT) != 0) &&
    ((privreq->req.xfrd + pktlen) >= privreq->req.len) &&
    (pktlen == privep->ep.maxpacket);

  if (privep->epphy == 0)
    {
      priv->ep0_in_armed = true;
      priv->ep0_local_in = false;
      priv->ep0state     = (privreq->req.len > 0) ?
                           EP0STATE_DATA_IN : EP0STATE_STATUS_IN;

      /* Hardware sends status ZLP of SET_ADDRESS automatically: do NOT set
       * DATA_START when bRequest == USB_REQ_SETADDRESS.
       */

      if (!(pktlen == 0 &&
            priv->ctrl.type == 0x00u &&
            priv->ctrl.req == USB_REQ_SETADDRESS))
        {
          um324xf_ep0_queue(priv, USB_EPCSR_DATA_START);
        }
    }
  else
    {
      um324xf_modify_epcsr(privep->epphy, 0, USB_EPCSR_DATA_START);
    }
}

static void um324xf_arm_rx(FAR struct um324xf_ep_s *privep)
{
  uint8_t epphy = privep->epphy;

  if (privep->head == NULL || epphy == 0)
    {
      privep->rxarmed = false;
      return;
    }

  privep->out_toggle = usb_ep_out_toggle(epphy);
  privep->rxarmed    = true;

  if ((getreg32(UM324XF_USB_INTSTATRAW) & USB_INT_EP_OUT(epphy)) != 0)
    {
      /* Packet already waiting in EPMEM: pend USB IRQ to deliver cleanly */

      putreg32(1ul << ((UM324XF_IRQ_USB - UM324XF_IRQ_FIRST) & 0x1fu),
               NVIC_IRQ_PEND(UM324XF_IRQ_USB - UM324XF_IRQ_FIRST));
    }
  else
    {
      um324xf_modify_epcsr(epphy, 0, USB_EPCSR_RECEIVED_DONE);
    }
}

static void um324xf_handle_in_done(FAR struct um324xf_usbdev_s *priv,
                                   uint8_t epphy)
{
  FAR struct um324xf_ep_s *privep = &priv->eplist[epphy];
  FAR struct um324xf_req_s *privreq;

  if (epphy == 0 && priv->ep0_local_in)
    {
      bool was_data_in   = (priv->ep0state == EP0STATE_DATA_IN);

      priv->ep0_in_armed = false;
      priv->ep0_local_in = false;

      if (was_data_in)
        {
          priv->ep0state      = EP0STATE_STATUS_OUT;
          priv->ep0_out_toggle = usb_ep_out_toggle(0);
          um324xf_ep0_queue(priv, USB_EPCSR_RECEIVED_DONE);
        }
      else
        {
          priv->ep0state = EP0STATE_IDLE;
        }

      return;
    }

  privreq = privep->head;
  if (privreq == NULL)
    {
      privep->txbusy = false;
      if (epphy == 0)
        {
          priv->ep0_in_armed = false;
        }

      return;
    }

  privreq->req.xfrd += privep->last_txbytes;

  if (privreq->req.xfrd < privreq->req.len)
    {
      um324xf_wrrequest(priv, privep);
    }
  else if (privep->txnullpkt)
    {
      privep->txnullpkt    = false;
      privep->last_txbytes = 0;
      putreg32(0, UM324XF_USB_EPSENDBN(epphy));
      if (epphy == 0)
        {
          um324xf_ep0_queue(priv, USB_EPCSR_DATA_START);
        }
      else
        {
          um324xf_modify_epcsr(epphy, 0, USB_EPCSR_DATA_START);
        }
    }
  else
    {
      bool was_ep0_data = (epphy == 0 && priv->ep0state == EP0STATE_DATA_IN);

      privep->txbusy = false;
      if (epphy == 0)
        {
          priv->ep0_in_armed = false;
        }

      um324xf_req_complete(privep, OK);

      if (epphy == 0)
        {
          if (was_ep0_data)
            {
              priv->ep0state       = EP0STATE_STATUS_OUT;
              priv->ep0_out_toggle = usb_ep_out_toggle(0);
              um324xf_ep0_queue(priv, USB_EPCSR_RECEIVED_DONE);
            }
          else
            {
              priv->ep0state = EP0STATE_IDLE;
            }
        }
      else if (privep->head != NULL && !privep->txbusy)
        {
          um324xf_wrrequest(priv, privep);
        }
    }
}

static void um324xf_handle_ep_out(FAR struct um324xf_usbdev_s *priv,
                                  uint8_t epphy, size_t count)
{
  FAR struct um324xf_ep_s *privep = &priv->eplist[epphy];
  FAR struct um324xf_req_s *privreq = privep->head;
  size_t space;
  size_t copylen;

  if (privreq == NULL)
    {
      privep->rxarmed = false;
      return;
    }

  space   = privreq->req.len - privreq->req.xfrd;
  copylen = (count < space) ? count : space;

  if (copylen > 0)
    {
      um324xf_read_epmem(epphy, privreq->req.buf + privreq->req.xfrd,
                         copylen);
      privreq->req.xfrd += copylen;
    }

  putreg32(USB_INT_EP_OUT(epphy), UM324XF_USB_INTCLR);

  if (count < privep->ep.maxpacket || privreq->req.xfrd >= privreq->req.len)
    {
      privep->rxarmed = false;
      um324xf_req_complete(privep, OK);

      if (privep->head != NULL && !privep->rxarmed)
        {
          um324xf_arm_rx(privep);
        }
    }
  else
    {
      privep->out_toggle = usb_ep_out_toggle(epphy);
      um324xf_modify_epcsr(epphy, 0, USB_EPCSR_RECEIVED_DONE);
    }
}

static void um324xf_dispatch_setup(FAR struct um324xf_usbdev_s *priv)
{
  uint16_t value  = GETUINT16(priv->ctrl.value);
  uint16_t index  = GETUINT16(priv->ctrl.index);
  uint16_t len    = GETUINT16(priv->ctrl.len);
  int ret         = -EOPNOTSUPP;

  /* Hardware quirk guard: bRequest == 5 is ALWAYS decoded by SIE as
   * SET_ADDRESS regardless of bmRequestType! Stall any non-standard req 5.
   */

  if (priv->ctrl.req == USB_REQ_SETADDRESS && priv->ctrl.type != 0x00u)
    {
      um324xf_ep0_stall(priv);
      return;
    }

  if ((priv->ctrl.type & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_STANDARD)
    {
      switch (priv->ctrl.req)
        {
          case USB_REQ_GETSTATUS:
            {
              uint8_t status[2] =
                {
                  0, 0
                };

              switch (priv->ctrl.type & USB_REQ_RECIPIENT_MASK)
                {
                  case USB_REQ_RECIPIENT_DEVICE:
                    if (priv->selfpowered)
                      {
                        status[0] |= (1u << USB_FEATURE_SELFPOWERED);
                      }

                    um324xf_ep0_start_local_in(priv, status, 2);
                    return;

                  case USB_REQ_RECIPIENT_INTERFACE:
                    um324xf_ep0_start_local_in(priv, status, 2);
                    return;

                  case USB_REQ_RECIPIENT_ENDPOINT:
                    {
                      uint8_t epphy = USB_EPNO(index);

                      if (epphy < UM324XF_USB_NEP)
                        {
                          if (priv->eplist[epphy].stalled)
                            {
                              status[0] = 1u;
                            }

                          um324xf_ep0_start_local_in(priv, status, 2);
                          return;
                        }
                    }
                    break;

                  default:
                    break;
                }
            }
            break;

          case USB_REQ_CLEARFEATURE:
          case USB_REQ_SETFEATURE:
            if ((priv->ctrl.type & USB_REQ_RECIPIENT_MASK) ==
                USB_REQ_RECIPIENT_ENDPOINT &&
                value == USB_FEATURE_ENDPOINTHALT && len == 0)
              {
                uint8_t epphy = USB_EPNO(index);

                if (epphy >= 1 && epphy < UM324XF_USB_NEP)
                  {
                    um324xf_ep_stall(&priv->eplist[epphy].ep,
                                     priv->ctrl.req == USB_REQ_CLEARFEATURE);
                    um324xf_ep0_start_local_in(priv, NULL, 0);
                    return;
                  }
              }
            break;

          case USB_REQ_SETADDRESS:
            if (priv->ctrl.type == 0x00u && len == 0)
              {
                /* Hardware sends status ZLP and updates USB_ADDR itself */

                putreg32(0, UM324XF_USB_EPSENDBN(0));
                priv->ep0state = EP0STATE_IDLE;
                return;
              }
            break;

          default:
            break;
        }
    }

  /* Forward class/vendor or remaining standard requests to class driver */

  if (priv->driver != NULL)
    {
      if ((priv->ctrl.type & USB_REQ_DIR_IN) == 0 && len > 0)
        {
          ret = CLASS_SETUP(priv->driver, &priv->usbdev, &priv->ctrl,
                            priv->ep0data, priv->ep0datlen);
        }
      else
        {
          ret = CLASS_SETUP(priv->driver, &priv->usbdev, &priv->ctrl,
                            NULL, 0);
        }
    }

  if (ret < 0)
    {
      um324xf_ep0_stall(priv);
    }
}

static void um324xf_handle_setup(FAR struct um324xf_usbdev_s *priv)
{
  uint32_t w0;
  uint32_t w1;
  uint16_t len;

  /* Neutralize any aborted previous control transfer on EP0 */

  if (priv->ep0_in_armed)
    {
      putreg32(0, UM324XF_USB_EPSENDBN(0));
    }

  um324xf_cancel_requests(&priv->eplist[0], -EPROTO);

  priv->ep0_in_armed = false;
  priv->ep0_local_in = false;
  priv->ep0_stalled  = false;
  priv->ep0_pending  = 0;
  priv->ep0datlen    = 0;

  w0 = getreg32(UM324XF_USB_SETUP03DATA);
  w1 = getreg32(UM324XF_USB_SETUP47DATA);
  memcpy(&priv->ctrl, &w0, 4);
  memcpy(((FAR uint8_t *)&priv->ctrl) + 4, &w1, 4);

  len = GETUINT16(priv->ctrl.len);

  if ((priv->ctrl.type & USB_REQ_DIR_IN) == 0 && len > 0)
    {
      /* Control OUT with data stage: collect OUT packet(s) before calling
       * CLASS_SETUP. SETUP leaves expected OUT toggle at DATA1; do NOT write
       * RECEIVED_DONE here (controller accepts data stage automatically).
       */

      if (len > sizeof(priv->ep0data))
        {
          um324xf_ep0_stall(priv);
          return;
        }

      priv->ep0state       = EP0STATE_DATA_OUT;
      priv->ep0reqlen      = len;
      priv->ep0datlen      = 0;
      priv->ep0_out_toggle = 1u;
      return;
    }

  um324xf_dispatch_setup(priv);
}

static void um324xf_handle_bus_reset(FAR struct um324xf_usbdev_s *priv)
{
  int epphy;

  if (priv->driver != NULL)
    {
      CLASS_DISCONNECT(priv->driver, &priv->usbdev);
    }

  priv->ep0_in_armed = false;
  priv->ep0_local_in = false;
  priv->ep0_stalled  = false;
  priv->ep0_pending  = 0;
  priv->ep0state     = EP0STATE_IDLE;
  priv->suspended    = false;
  priv->usbdev.speed = USB_SPEED_FULL;

  for (epphy = 0; epphy < UM324XF_USB_NEP; epphy++)
    {
      um324xf_cancel_requests(&priv->eplist[epphy], -ESHUTDOWN);
      priv->eplist[epphy].stalled = false;

      /* Keep EPx_EN = 1 on every endpoint so un-armed pipes reply NAK */

      putreg32(USB_EPCSR_EN | USB_EPCSR_FIFOCLR |
               USB_EPCSR_SEND_STALL_DONE, UM324XF_USB_EPCSR(epphy));
      putreg32(0, UM324XF_USB_EPSENDBN(epphy));
    }

  modifyreg32(UM324XF_USB_WORKINGMODE, USB_WORKINGMODE_REMOTE_WKUP, 0);
  putreg32(USB_INT_ALL, UM324XF_USB_INTCLR);
}

static int um324xf_usb_interrupt(int irq, FAR void *context, FAR void *arg)
{
  FAR struct um324xf_usbdev_s *priv = (FAR struct um324xf_usbdev_s *)arg;
  bool work;

  UNUSED(irq);
  UNUSED(context);

  priv->in_handler = true;

  do
    {
      uint32_t istr = getreg32(UM324XF_USB_INTSTATRAW);
      uint8_t epphy;

      putreg32(istr & ~UM324XF_USB_IRQ_KEEP, UM324XF_USB_INTCLR);
      work = false;

      if ((istr & USB_INT_BUS_RESET) != 0)
        {
          um324xf_handle_bus_reset(priv);
          work = true;
        }
      else
        {
          if ((istr & USB_INT_SUSPEND) != 0)
            {
              priv->suspended = true;
              if (priv->driver != NULL)
                {
                  CLASS_SUSPEND(priv->driver, &priv->usbdev);
                }

              um324xf_usbsuspend(&priv->usbdev, false);
            }

          if ((istr & USB_INT_RESUME) != 0)
            {
              modifyreg32(UM324XF_USB_WORKINGMODE,
                          USB_WORKINGMODE_REMOTE_WKUP, 0);
              priv->suspended = false;
              if (priv->driver != NULL)
                {
                  CLASS_RESUME(priv->driver, &priv->usbdev);
                }

              um324xf_usbsuspend(&priv->usbdev, true);
            }

          for (epphy = 0; epphy < UM324XF_USB_NEP; epphy++)
            {
              uint32_t ack = istr & USB_INT_EP_ACK(epphy);

              /* 1. EP0 SETUP packet (served once SUDAV + EP0_ACK coincide) */

              if (epphy == 0 &&
                  (istr & USB_INT_SUDAV) != 0 &&
                  ack != 0)
                {
                  putreg32(USB_INT_SUDAV, UM324XF_USB_INTCLR);
                  um324xf_handle_setup(priv);
                  ack  = 0;
                  work = true;
                }

              /* 2. Completed IN packet acknowledged by host */

              if (ack != 0 &&
                  ((epphy == 0 && priv->ep0_in_armed) ||
                   (epphy > 0 && priv->eplist[epphy].txbusy)) &&
                  (getreg32(UM324XF_USB_EPCSR(epphy)) &
                   USB_EPCSR_RECEIVED_ACK) != 0)
                {
                  um324xf_handle_in_done(priv, epphy);
                  ack  = 0;
                  work = true;
                }

              /* 3. Received OUT data packet or zero-length OUT packet */

              if (epphy == 0)
                {
                  if (priv->ep0state == EP0STATE_DATA_OUT &&
                      (getreg32(UM324XF_USB_INTSTATRAW) &
                       USB_INT_EP_OUT(0)) != 0 &&
                      usb_ep_out_toggle(0) != priv->ep0_out_toggle)
                    {
                      size_t cnt = getreg32(UM324XF_USB_EPCSR(0)) &
                                   USB_EPCSR_RX_COUNT_MASK;
                      size_t rem = priv->ep0reqlen - priv->ep0datlen;
                      size_t cpy = (cnt < rem) ? cnt : rem;

                      if (cpy > 0)
                        {
                          um324xf_read_epmem(0,
                                             priv->ep0data + priv->ep0datlen,
                                             cpy);
                          priv->ep0datlen += (uint16_t)cpy;
                        }

                      putreg32(USB_INT_EP_OUT(0), UM324XF_USB_INTCLR);
                      um324xf_ep0_queue(priv, USB_EPCSR_RECEIVED_DONE);

                      if (cnt < UM324XF_USB_MAXPACKET ||
                          priv->ep0datlen >= priv->ep0reqlen)
                        {
                          priv->ep0state = EP0STATE_SETUP_OUT;
                          um324xf_dispatch_setup(priv);
                        }
                      else
                        {
                          priv->ep0_out_toggle = usb_ep_out_toggle(0);
                        }

                      work = true;
                    }
                  else if (priv->ep0state == EP0STATE_STATUS_OUT &&
                           ack != 0 &&
                           usb_ep_out_toggle(0) != priv->ep0_out_toggle)
                    {
                      priv->ep0state = EP0STATE_IDLE;
                      work = true;
                    }
                }
              else if (priv->eplist[epphy].rxarmed)
                {
                  if ((getreg32(UM324XF_USB_INTSTATRAW) &
                       USB_INT_EP_OUT(epphy)) != 0)
                    {
                      size_t cnt = getreg32(UM324XF_USB_EPCSR(epphy)) &
                                   USB_EPCSR_RX_COUNT_MASK;

                      um324xf_handle_ep_out(priv, epphy, cnt);
                      work = true;
                    }
                  else if (ack != 0 &&
                           usb_ep_out_toggle(epphy) !=
                           priv->eplist[epphy].out_toggle)
                    {
                      um324xf_handle_ep_out(priv, epphy, 0);
                      work = true;
                    }
                }
            }
        }

      um324xf_ep0_commit(priv);
    }
  while (work);

  priv->in_handler = false;
  return OK;
}

/****************************************************************************
 * Endpoint Methods
 ****************************************************************************/

static int um324xf_ep_configure(FAR struct usbdev_ep_s *ep,
                                FAR const struct usb_epdesc_s *desc,
                                bool last)
{
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  uint16_t maxpacket;
  irqstate_t flags;

  UNUSED(last);

  if (ep == NULL || desc == NULL)
    {
      return -EINVAL;
    }

  maxpacket = GETUINT16(desc->mxpacketsize);
  if (maxpacket > UM324XF_USB_MAXPACKET)
    {
      maxpacket = UM324XF_USB_MAXPACKET;
    }

  flags = enter_critical_section();

  privep->ep.eplog     = desc->addr;
  privep->ep.maxpacket = maxpacket;
  privep->in           = USB_ISEPIN(desc->addr);
  privep->txbusy       = false;
  privep->txnullpkt    = false;
  privep->rxarmed      = false;
  privep->stalled      = false;

  if (privep->epphy > 0 && privep->epphy < UM324XF_USB_NEP)
    {
      uint32_t bus_ep = USB_EPNO(desc->addr);
      uint32_t shift  = (privep->epphy - 1u) * 4u;

      modifyreg32(UM324XF_USB_EPADDR, 0xful << shift,
                  (bus_ep & 0xfu) << shift);
      um324xf_modify_epcsr(privep->epphy, USB_EPCSR_SEND_STALL,
                           USB_EPCSR_EN | USB_EPCSR_SEND_STALL_DONE);
      putreg32(USB_INT_EP_OUT(privep->epphy) |
               USB_INT_EP_ACK(privep->epphy), UM324XF_USB_INTCLR);
    }

  leave_critical_section(flags);
  return OK;
}

static int um324xf_ep_disable(FAR struct usbdev_ep_s *ep)
{
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  irqstate_t flags;

  if (privep == NULL)
    {
      return -EINVAL;
    }

  flags = enter_critical_section();

  um324xf_cancel_requests(privep, -ESHUTDOWN);
  privep->stalled = false;

  /* Never clear EPCSR.EN: leave enabled so host tokens receive NAK */

  putreg32(0, UM324XF_USB_EPSENDBN(privep->epphy));
  um324xf_modify_epcsr(privep->epphy, USB_EPCSR_SEND_STALL,
                       USB_EPCSR_EN | USB_EPCSR_SEND_STALL_DONE);

  leave_critical_section(flags);
  return OK;
}

static FAR struct usbdev_req_s *
um324xf_ep_allocreq(FAR struct usbdev_ep_s *ep)
{
  FAR struct um324xf_req_s *privreq;

  UNUSED(ep);

  privreq = kmm_zalloc(sizeof(struct um324xf_req_s));
  return (privreq != NULL) ? &privreq->req : NULL;
}

static void um324xf_ep_freereq(FAR struct usbdev_ep_s *ep,
                               FAR struct usbdev_req_s *req)
{
  UNUSED(ep);

  if (req != NULL)
    {
      kmm_free(req);
    }
}

static int um324xf_ep_submit(FAR struct usbdev_ep_s *ep,
                             FAR struct usbdev_req_s *req)
{
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  FAR struct um324xf_req_s *privreq = (FAR struct um324xf_req_s *)req;
  FAR struct um324xf_usbdev_s *priv;
  irqstate_t flags;

  if (ep == NULL || req == NULL || req->callback == NULL)
    {
      return -EINVAL;
    }

  priv        = privep->dev;
  req->result = -EINPROGRESS;
  req->xfrd   = 0;

  flags = enter_critical_section();

  if (privep->stalled && privep->epphy != 0)
    {
      leave_critical_section(flags);
      return -EBUSY;
    }

  um324xf_req_enqueue(privep, privreq);

  if (privep->epphy == 0 || privep->in)
    {
      if (!privep->txbusy)
        {
          um324xf_wrrequest(priv, privep);
        }
    }
  else
    {
      if (!privep->rxarmed)
        {
          um324xf_arm_rx(privep);
        }
    }

  leave_critical_section(flags);
  return OK;
}

static int um324xf_ep_cancel(FAR struct usbdev_ep_s *ep,
                             FAR struct usbdev_req_s *req)
{
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  FAR struct um324xf_req_s *curr;
  FAR struct um324xf_req_s *prev = NULL;
  irqstate_t flags;

  if (ep == NULL || req == NULL)
    {
      return -EINVAL;
    }

  flags = enter_critical_section();

  for (curr = privep->head; curr != NULL; prev = curr, curr = curr->flink)
    {
      if (&curr->req == req)
        {
          if (prev == NULL)
            {
              privep->head      = curr->flink;
              privep->txbusy    = false;
              privep->txnullpkt = false;
              privep->rxarmed   = false;
              putreg32(0, UM324XF_USB_EPSENDBN(privep->epphy));
            }
          else
            {
              prev->flink = curr->flink;
            }

          if (curr == privep->tail)
            {
              privep->tail = prev;
            }

          curr->flink = NULL;
          req->result = -ESHUTDOWN;
          req->callback(&privep->ep, req);
          break;
        }
    }

  leave_critical_section(flags);
  return OK;
}

static int um324xf_ep_stall(FAR struct usbdev_ep_s *ep, bool resume)
{
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  FAR struct um324xf_usbdev_s *priv;
  irqstate_t flags;

  if (privep == NULL)
    {
      return -EINVAL;
    }

  priv  = privep->dev;
  flags = enter_critical_section();

  if (privep->epphy == 0)
    {
      if (!resume)
        {
          um324xf_ep0_stall(priv);
        }
    }
  else if (resume)
    {
      privep->stalled = false;
      if (privep->in)
        {
          privep->txbusy = false;
          putreg32(0, UM324XF_USB_EPSENDBN(privep->epphy));
          um324xf_modify_epcsr(privep->epphy,
                               USB_EPCSR_SEND_STALL | USB_EPCSR_IN_TOG_VAL,
                               USB_EPCSR_SEND_STALL_DONE |
                               USB_EPCSR_IN_TOG_EN);
        }
      else
        {
          privep->rxarmed = false;
          um324xf_modify_epcsr(privep->epphy,
                               USB_EPCSR_SEND_STALL | USB_EPCSR_OUT_TOG_VAL,
                               USB_EPCSR_SEND_STALL_DONE |
                               USB_EPCSR_OUT_TOG_EN);
        }
    }
  else
    {
      privep->stalled = true;
      um324xf_modify_epcsr(privep->epphy, 0,
                           USB_EPCSR_SEND_STALL | USB_EPCSR_SEND_STALL_DONE);
    }

  leave_critical_section(flags);
  return OK;
}

/****************************************************************************
 * Device Controller Methods
 ****************************************************************************/

static FAR struct usbdev_ep_s *um324xf_allocep(FAR struct usbdev_s *dev,
                                               uint8_t epno, bool in,
                                               uint8_t eptype)
{
  FAR struct um324xf_usbdev_s *priv = (FAR struct um324xf_usbdev_s *)dev;
  uint8_t epphy = USB_EPNO(epno);
  irqstate_t flags;

  UNUSED(eptype);

  flags = enter_critical_section();

  /* Each physical EP1..EP4 has ONE shared 64-byte packet buffer for IN+OUT,
   * so never assign the same physical endpoint twice concurrently.
   */

  if (epphy < 1 || epphy >= UM324XF_USB_NEP ||
      (priv->epavail & (1u << epphy)) == 0)
    {
      uint8_t cand;

      epphy = 0;
      for (cand = 1; cand < UM324XF_USB_NEP; cand++)
        {
          if ((priv->epavail & (1u << cand)) != 0)
            {
              epphy = cand;
              break;
            }
        }
    }

  if (epphy == 0)
    {
      leave_critical_section(flags);
      return NULL;
    }

  priv->epavail &= ~(1u << epphy);
  priv->eplist[epphy].in           = in;
  priv->eplist[epphy].ep.eplog     = (in ? USB_DIR_IN : USB_DIR_OUT) | epphy;
  priv->eplist[epphy].ep.maxpacket = UM324XF_USB_MAXPACKET;

  leave_critical_section(flags);
  return &priv->eplist[epphy].ep;
}

static void um324xf_freeep(FAR struct usbdev_s *dev,
                           FAR struct usbdev_ep_s *ep)
{
  FAR struct um324xf_usbdev_s *priv = (FAR struct um324xf_usbdev_s *)dev;
  FAR struct um324xf_ep_s *privep = (FAR struct um324xf_ep_s *)ep;
  irqstate_t flags;

  if (priv != NULL && privep != NULL &&
      privep->epphy >= 1 && privep->epphy < UM324XF_USB_NEP)
    {
      flags = enter_critical_section();
      um324xf_ep_disable(ep);
      priv->epavail |= (1u << privep->epphy);
      leave_critical_section(flags);
    }
}

static int um324xf_getframe(FAR struct usbdev_s *dev)
{
  UNUSED(dev);
  return (int)(getreg32(UM324XF_USB_FRAMENUM) & 0x7ffu);
}

static int um324xf_wakeup(FAR struct usbdev_s *dev)
{
  FAR struct um324xf_usbdev_s *priv = (FAR struct um324xf_usbdev_s *)dev;

  if (!priv->suspended)
    {
      return -EPERM;
    }

  modifyreg32(UM324XF_USB_WORKINGMODE, USB_WORKINGMODE_SUSPEND,
              USB_WORKINGMODE_REMOTE_WKUP);
  up_mdelay(5);
  modifyreg32(UM324XF_USB_WORKINGMODE, USB_WORKINGMODE_REMOTE_WKUP, 0);
  return OK;
}

static int um324xf_selfpowered(FAR struct usbdev_s *dev, bool selfpowered)
{
  FAR struct um324xf_usbdev_s *priv = (FAR struct um324xf_usbdev_s *)dev;

  priv->selfpowered = selfpowered;
  return OK;
}

static int um324xf_pullup(FAR struct usbdev_s *dev, bool enable)
{
  UNUSED(dev);

  if (enable)
    {
      putreg32(USB_INT_ALL, UM324XF_USB_INTCLR);
      modifyreg32(UM324XF_USB_WORKINGMODE, 0, USB_WORKINGMODE_CONNECT);
    }
  else
    {
      modifyreg32(UM324XF_USB_WORKINGMODE, USB_WORKINGMODE_CONNECT, 0);
    }

  return OK;
}

static void um324xf_usb_hw_reset(void)
{
  int epphy;

  /* Ensure PA11 / PA12 are in Analog mode (no digital buffer or pull) */

  um324xf_configgpio(GPIO_USB_DM);
  um324xf_configgpio(GPIO_USB_DP);

  /* Pulse AHB0 USB reset around clock enable */

  putreg32(RCM_RCMPR_UNLOCK_KEY, UM324XF_RCM_RCMPR);
  modifyreg32(UM324XF_RCM_AHB0RSTR, 0, RCM_AHB0_USB);
  usb_hold_delay();
  modifyreg32(UM324XF_RCM_AHB0CKENR, 0, RCM_AHB0_USB);
  (void)getreg32(UM324XF_RCM_AHB0CKENR);
  usb_hold_delay();
  modifyreg32(UM324XF_RCM_AHB0RSTR, RCM_AHB0_USB, 0);
  usb_hold_delay();

  /* Pulse internal 48 MHz controller reset (not self-clearing) */

  putreg32(USB_WORKINGMODE_FORCE_RST, UM324XF_USB_WORKINGMODE);
  usb_hold_delay();
  putreg32(0, UM324XF_USB_WORKINGMODE);
  usb_hold_delay();

  /* Configure Full-Speed + auto bus-reset + missing-EOP recovery, pull-up
   * disconnected until usbdev_register() completes binding.
   */

  putreg32(USB_WORKINGMODE_FULLSPEED | USB_WORKINGMODE_BUS_AUTORST |
           USB_WORKINGMODE_TOK_NOEOP | USB_WORKINGMODE_DAT_NOEOP,
           UM324XF_USB_WORKINGMODE);

  putreg32(0, UM324XF_USB_ADDR);
  putreg32(0x00004321ul, UM324XF_USB_EPADDR);
  putreg32(0x000000fful, UM324XF_USB_STATUSDETCNT);

  for (epphy = 0; epphy < UM324XF_USB_NEP; epphy++)
    {
      putreg32(USB_EPCSR_EN | USB_EPCSR_FIFOCLR |
               USB_EPCSR_SEND_STALL_DONE, UM324XF_USB_EPCSR(epphy));
      putreg32(0, UM324XF_USB_EPSENDBN(epphy));
    }

  putreg32(0, UM324XF_USB_INTEN);
  putreg32(USB_INT_ALL, UM324XF_USB_INTCLR);
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: um324xf_usbsuspend
 ****************************************************************************/

void weak_function um324xf_usbsuspend(FAR struct usbdev_s *dev, bool resume)
{
  UNUSED(dev);
  UNUSED(resume);
}

/****************************************************************************
 * Name: arm_usbinitialize
 ****************************************************************************/

void arm_usbinitialize(void)
{
  FAR struct um324xf_usbdev_s *priv = &g_usbdev;
  int i;

  memset(priv, 0, sizeof(struct um324xf_usbdev_s));

  priv->usbdev.ops   = &g_devops;
  priv->usbdev.ep0   = &priv->eplist[0].ep;
  priv->usbdev.speed = USB_SPEED_FULL;
  priv->epavail      = 0x1eu; /* Physical EP1..EP4 available */
  priv->selfpowered  = true;

  for (i = 0; i < UM324XF_USB_NEP; i++)
    {
      priv->eplist[i].ep.ops       = &g_epops;
      priv->eplist[i].ep.maxpacket = UM324XF_USB_MAXPACKET;
      priv->eplist[i].ep.eplog     = (uint8_t)i;
      priv->eplist[i].dev          = priv;
      priv->eplist[i].epphy        = (uint8_t)i;
    }

  um324xf_usb_hw_reset();
  irq_attach(UM324XF_IRQ_USB, um324xf_usb_interrupt, priv);
}

/****************************************************************************
 * Name: arm_usbuninitialize
 ****************************************************************************/

void arm_usbuninitialize(void)
{
  FAR struct um324xf_usbdev_s *priv = &g_usbdev;

  if (priv->driver != NULL)
    {
      usbdev_unregister(priv->driver);
    }

  up_disable_irq(UM324XF_IRQ_USB);
  um324xf_pullup(&priv->usbdev, false);
  putreg32(0, UM324XF_USB_INTEN);
  irq_detach(UM324XF_IRQ_USB);
}

/****************************************************************************
 * Name: usbdev_register
 ****************************************************************************/

int usbdev_register(FAR struct usbdevclass_driver_s *driver)
{
  FAR struct um324xf_usbdev_s *priv = &g_usbdev;
  int ret;

  if (driver == NULL || driver->ops->bind == NULL ||
      driver->ops->unbind == NULL || driver->ops->setup == NULL)
    {
      return -EINVAL;
    }

  if (priv->driver != NULL)
    {
      return -EBUSY;
    }

  priv->driver = driver;

  ret = CLASS_BIND(driver, &priv->usbdev);
  if (ret != OK)
    {
      priv->driver = NULL;
      return ret;
    }

  putreg32(USB_INT_ALL, UM324XF_USB_INTCLR);
  putreg32(UM324XF_USB_IRQ_ENABLED, UM324XF_USB_INTEN);
  up_enable_irq(UM324XF_IRQ_USB);

  um324xf_pullup(&priv->usbdev, true);
  return OK;
}

/****************************************************************************
 * Name: usbdev_unregister
 ****************************************************************************/

int usbdev_unregister(FAR struct usbdevclass_driver_s *driver)
{
  FAR struct um324xf_usbdev_s *priv = &g_usbdev;
  irqstate_t flags;

  if (driver != priv->driver || driver == NULL)
    {
      return -EINVAL;
    }

  flags = enter_critical_section();

  up_disable_irq(UM324XF_IRQ_USB);
  putreg32(0, UM324XF_USB_INTEN);
  um324xf_pullup(&priv->usbdev, false);

  CLASS_DISCONNECT(driver, &priv->usbdev);
  CLASS_UNBIND(driver, &priv->usbdev);

  priv->driver = NULL;
  leave_critical_section(flags);
  return OK;
}

#endif /* CONFIG_UM324XF_USBDEV */
