Alif Balletto
=============

Introduction
------------

The Alif Balletto family of wireless microcontrollers combines a Cortex-M55
core, Bluetooth Low Energy and 802.15.4 radios, an Ethos-U NPU on some parts
and on-chip MRAM. The Cortex-M55 real-time subsystem (RTSS-HE) implements the
Armv8.1-M Security Extension.

The following target is supported:

+-------------------------------+-----------------------------------------+
| Platform name                 | Core                                    |
+===============================+=========================================+
| ``alif/balletto/b1/rtss_he``  | Balletto B1, RTSS-HE (Cortex-M55)       |
+-------------------------------+-----------------------------------------+

It supports the B1 parts with 1824K of MRAM available to the applications and
1.5M of DTCM: AB1C1F4M51820 and AB1C1F1M41820.

The Balletto port shares its code with the Ensemble port, in
``platform/ext/target/alif/common``. It supports the same partitions and
isolation levels, uses MCUboot in the same way, and is built, programmed and
updated in the same way: see :doc:`the Ensemble documentation
</platform/alif/ensemble/readme>`, including its warning about the security
of the port. The rest of this document lists the differences.

The services of the Secure Enclave are not used, so the radios, which need
them, are not available.

Memory layout
-------------

The RTSS-HE core uses the MRAM available to the applications, at
0x80000000:

+-------------+-------+-------------------------------------------+
| Offset      | Size  | Content                                   |
+=============+=======+===========================================+
| 0x000000    | 128K  | MCUboot (BL2)                             |
+-------------+-------+-------------------------------------------+
| 0x020000    | 256K  | Secure image primary slot                 |
+-------------+-------+-------------------------------------------+
| 0x060000    | 448K  | Non-secure image primary slot             |
+-------------+-------+-------------------------------------------+
| 0x0D0000    | 64K   | Non-secure storage                        |
+-------------+-------+-------------------------------------------+
| 0x0E0000    | 256K  | Secure image secondary slot               |
+-------------+-------+-------------------------------------------+
| 0x120000    | 448K  | Non-secure image secondary slot           |
+-------------+-------+-------------------------------------------+
| 0x190000    | 64K   | MCUboot scratch area (reserved)           |
+-------------+-------+-------------------------------------------+
| 0x1A0000    | 64K   | Protected Storage                         |
+-------------+-------+-------------------------------------------+
| 0x1B0000    | 48K   | Internal Trusted Storage                  |
+-------------+-------+-------------------------------------------+
| 0x1BC000    | 16K   | OTP emulation and NV counters             |
+-------------+-------+-------------------------------------------+

So the images are programmed at the same offsets as on the Ensemble E1C:
``bl2.bin`` at 0x000000, the secure image at 0x020000 and the non-secure image
at 0x060000. The OTP emulation area, to write with zeros to provision the core
again, is at offset 0x1BC000.

The first 128K of the DTCM at 0x20000000 hold the secure data, the size of a
block of the DTCM gate unit, the rest of the DTCM is non-secure. The secure
data covers the start of the DTCM that the BLE host and LC3 codec in ROM use.

Console
-------

TF-M and the non-secure image share the console UART of the B1 DevKit, UART2
with RX on P5_2 and TX on P5_3, at 115200 baud 8N1. The driver assumes the
default clock configuration of the Secure Enclave, with a UART clock of
40 MHz.

Building TF-M
-------------

Use ``-DTFM_PLATFORM=alif/balletto/b1/rtss_he``.

--------------

*Copyright (c) 2026 Analog Devices, Inc.*

*SPDX-License-Identifier: BSD-3-Clause*
