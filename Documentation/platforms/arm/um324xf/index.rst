=================
Unicmicro UM324xF
=================

.. tags:: chip:um324xf, chip:um3241f

The Unicmicro UM324xF family (``UM3241F`` / ``UM3242F``) is a 336 MHz ARM
Cortex-M4F microcontroller series featuring single-precision FPU, MPU,
512 KB zero-wait-state internal eFlash (with ICACHE/DCACHE), 192 KB internal
SRAM (160 KB contiguous general SRAM0+SRAM1 + 32 KB streaming DMA SRAM2), and
2 MB in-package (SiP) QSPI PSRAM (APS1604M).

Clock Tree
==========

* **SYSCLK / HCLK**: up to 336 MHz via ``PLL0`` from external 4..32 MHz
  crystal (``XTH``) with automatic fallback to internal 48 MHz ``RCH``
* **APB0 (PCLK0)**: 168 MHz (timer clock ``2x = 336 MHz``)
* **APB1 / APB2 (PCLK1 / PCLK2)**: 336 MHz
* **APB3 (PCLK3)**: 84 MHz (CAN0 / CAN1)
* **USB FS**: ``PLL0 / 7 = 48 MHz``

Memory Architecture & Dual-Heap Isolation
=========================================

* ``0x0000_0000 .. 0x0007_FFFF`` (512 KB): Internal eFlash (64 x 8 KB pages)
* ``0x0008_0000 .. 0x001F_FFFF`` (1.5 MB): QSPI PSRAM Code Alias via 2 KB
  ``QSPICACHE`` (optional cold-code XIP window)
* ``0x2000_0000 .. 0x2002_7FFF`` (160 KB): Contiguous zero-wait-state
  ``SRAM0 + SRAM1`` hosting ``.data``, ``.bss``, stacks, and the primary NuttX
  heap (``g_mmheap``)
* ``0x2002_8000 .. 0x2002_FFFF`` (32 KB): ``SRAM2`` streaming DMA window
  (``.sram2``, MPU non-cacheable ``RW + XN``)
* ``0x3800_0000 .. 0x381F_FFFF`` (2 MB): Memory-mapped SiP QSPI PSRAM. When
  ``CONFIG_UM324XF_PSRAM_HEAP=y``, the upper 512 KB
  (``0x3818_0000 .. 0x381F_FFFF``) is managed as an isolated secondary heap
  (``um324xf_psram_malloc()``) so thread stacks and DMA buffers always remain
  in internal zero-wait-state SRAM.

Peripheral Support
==================

The following table summarizes UM324xF peripherals supported in NuttX:

============== ======= =====================================================
Peripheral     Support Notes
============== ======= =====================================================
RCM / PLL0     Yes     336 MHz SYSCLK from external XTH with RCH fallback
GPIO / EXTI    Yes     Ports A..I with rising/falling/both-edge interrupts
QSPI PSRAM     Yes     2 MB SiP APS1604M Quad mode (84 MHz) + QSPICACHE
MPU            Yes     Locks PSRAM code window RO+XN and data/SRAM2 RW+XN
DMA0 / DMA1    Yes     Dual 8-channel Synopsys ``DW_ahb_dmac`` controllers
UART0..UART5   Yes     Fractional baud divider, interrupt-driven termios
SPI0..SPI3     Yes     Master polling/exchange with safe ``CCTL`` update
I2C0..I2C2     Yes     Interrupt state machine + 9-pulse SCL bus recovery
USB FS Device  Yes     MUSBMHDRC Full-Speed device (EP0 + bulk/interrupt)
CAN0 / CAN1    Yes     PelCAN extended mode SocketCAN (``can0`` / ``can1``)
eFlash         Yes     ``up_progmem_*`` 8 KB page erase & cache invalidation
IWDT           Yes     32 kHz independent watchdog lower-half driver
UID            Yes     128-bit factory unique ID at ``0x0400_8048``
============== ======= =====================================================

Supported Boards
================

.. toctree::
   :glob:
   :maxdepth: 1

   boards/*/*
