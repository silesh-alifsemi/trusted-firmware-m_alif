Alif Ensemble
=============

Introduction
------------

The Alif Ensemble family of fusion processors combines Arm Cortex-M55 cores,
and on some SoCs Cortex-A32 cores, with Ethos-U NPUs and on-chip MRAM. Each
Cortex-M55 real-time subsystem (RTSS) implements the Armv8.1-M Security
Extension.

The following targets are supported:

+-------------------------------+-----------------------------------------+
| Platform name                 | Core                                    |
+===============================+=========================================+
| ``alif/ensemble/e1c/rtss_he`` | Ensemble E1C, RTSS-HE (Cortex-M55)      |
+-------------------------------+-----------------------------------------+
| ``alif/ensemble/e7/rtss_he``  | Ensemble E7, RTSS-HE (Cortex-M55)       |
+-------------------------------+-----------------------------------------+
| ``alif/ensemble/e7/rtss_hp``  | Ensemble E7, RTSS-HP (Cortex-M55)       |
+-------------------------------+-----------------------------------------+
| ``alif/ensemble/e8/rtss_he``  | Ensemble E8, RTSS-HE (Cortex-M55)       |
+-------------------------------+-----------------------------------------+
| ``alif/ensemble/e8/rtss_hp``  | Ensemble E8, RTSS-HP (Cortex-M55)       |
+-------------------------------+-----------------------------------------+

The port supports isolation levels 1 and 2, and the Platform, Internal
Trusted Storage, Crypto, Protected Storage, Initial Attestation and Firmware
Update partitions. MCUboot is used as BL2 with the swap-move upgrade strategy.

The code shared by the Alif targets is in ``platform/ext/target/alif/common``.
The memory regions that differ between the SoCs are in the
``soc_memory_map.h`` header of each SoC directory.

.. warning::

   The port is for development only:

   - The images are signed with the TF-M development keys.
   - The OTP memory is emulated in MRAM and provisioned with dummy data on
     first boot. The hardware unique key, the initial attestation key, the
     hash of the MCUboot public key and the security lifecycle reported in
     attestation tokens all come from this emulation, not from the Secure
     Enclave.
   - The Crypto partition takes its entropy from a seed stored in MRAM.
   - Debug access is controlled by the Secure Enclave, the
     ``DEBUG_AUTHENTICATION`` option has no effect.
   - The services of the Secure Enclave are not used.

Memory layout
-------------

Each core uses its own region of MRAM. On the E7 and E8, the RTSS-HE core
uses the 2 MB region at 0x80000000 and the RTSS-HP core the 2 MB region at
0x80200000. On the E1C, the RTSS-HE core uses the 1944K of MRAM at 0x80000000
that are available to the applications. The regions have the same layout,
with smaller secure image slots on the E1C, see
``common/partition/flash_layout_common.h`` and the ``flash_layout.h`` of each
target:

+-----------------+-----------------+-----------------------------------+
| E7 and E8       | E1C             | Content                           |
| offset, size    | offset, size    |                                   |
+=================+=================+===================================+
| 0x000000, 128K  | 0x000000, 128K  | MCUboot (BL2)                     |
+-----------------+-----------------+-----------------------------------+
| 0x020000, 320K  | 0x020000, 256K  | Secure image primary slot         |
+-----------------+-----------------+-----------------------------------+
| 0x070000, 512K  | 0x060000, 512K  | Non-secure image primary slot     |
+-----------------+-----------------+-----------------------------------+
| 0x0F0000, 64K   | 0x0E0000, 64K   | Non-secure storage                |
+-----------------+-----------------+-----------------------------------+
| 0x100000, 320K  | 0x0F0000, 256K  | Secure image secondary slot       |
+-----------------+-----------------+-----------------------------------+
| 0x150000, 512K  | 0x130000, 512K  | Non-secure image secondary slot   |
+-----------------+-----------------+-----------------------------------+
| 0x1D0000, 64K   | 0x1B0000, 64K   | MCUboot scratch area (reserved)   |
+-----------------+-----------------+-----------------------------------+
| 0x1E0000, 64K   | 0x1C0000, 64K   | Protected Storage                 |
+-----------------+-----------------+-----------------------------------+
| 0x1F0000, 48K   | 0x1D0000, 48K   | Internal Trusted Storage          |
+-----------------+-----------------+-----------------------------------+
| 0x1FC000, 16K   | 0x1DC000, 16K   | OTP emulation and NV counters     |
+-----------------+-----------------+-----------------------------------+

The non-secure image can only access its primary slot and the non-secure
storage that follows it, so that one SAU region covers both. It is expected to
write only the storage: if it overwrites its own primary slot, MCUboot does
not boot it, as it verifies the primary slot on every boot.

With the swap-move upgrade strategy, MCUboot moves the image one sector up
during an update and keeps the swap status in the image trailer at the end of
the primary slot. So the last 13K of each primary slot, the trailer size
``BL2_TRAILER_SIZE``, are not available to the image: three sectors for the
trailer and the move, and 1K for the image TLVs. The scratch area is not used
by this strategy, it is reserved for the swap-scratch strategy.

The overwrite-only upgrade strategy is also supported, with
``-DMCUBOOT_UPGRADE_STRATEGY=OVERWRITE_ONLY``.

The start of the DTCM at 0x20000000 holds the secure data and the rest of
the DTCM is non-secure. The DTCM gate unit sets the security of the DTCM by
blocks, so the secure data area is 64K on the E7 and E8, and 128K on the E1C.

MRAM is written 16 bytes at a time and has no erase operation. The flash
driver emulates 4K sectors and erases them by writing zeros, so the erased
value is 0x00. The writable MRAM areas are mapped as Device memory by the MPU
so that the writes reach the MRAM controller unmerged.

The vector tables need a 2K alignment, so the image header is 0x800 bytes.

Isolation
---------

The SAU and the TCM gate units separate the secure and non-secure states.
The ITCM is secure, and the DTCM gate unit makes the DTCM after the secure
data non-secure.

At isolation level 1, all the secure partitions run privileged.

At isolation level 2, selected with ``-DTFM_ISOLATION_LEVEL=2``, the
Application RoT partitions, such as Protected Storage, run unprivileged. The
secure MPU gives them access to their code and data, and to the peripherals
that they declare as named MMIO assets. The other partitions and the SPM run
privileged. Level 2 uses the IPC model of the SPM, which gives each partition
its own stack, so it needs more secure RAM than level 1: the 64K secure data
area of the E7 and E8 holds all the partitions above, but not the
partitions of the tf-m-tests regression tests.

Console
-------

TF-M and the non-secure image share the console UART of the DevKits, at
115200 baud 8N1:

- E7 and E8 RTSS-HE: UART2, RX on P1_0 and TX on P1_1
- E7 and E8 RTSS-HP: UART4, RX on P12_1 and TX on P12_2
- E1C RTSS-HE: UART2, RX on P5_2 and TX on P5_3

The non-secure image can access this UART, so it can read and disturb the
secure log output. The driver assumes the default clock configuration of the
Secure Enclave, with a UART clock of 100 MHz on the E7 and E8 and of 40 MHz on
the E1C.

Building TF-M
-------------

Follow the :doc:`Building instructions </building/tfm_build_instruction>`
with, for the RTSS-HE core:

.. code-block:: bash

    cmake -S <TF-M base folder> -B build_spe \
          -DTFM_PLATFORM=alif/ensemble/e8/rtss_he \
          -DTFM_PARTITION_PLATFORM=ON \
          -DTFM_PARTITION_INTERNAL_TRUSTED_STORAGE=ON \
          -DTFM_PARTITION_CRYPTO=ON \
          -DTFM_PARTITION_PROTECTED_STORAGE=ON \
          -DTFM_PARTITION_INITIAL_ATTESTATION=ON
    cmake --build build_spe -- install

Only the GNU toolchain has been tested.

The TF-M build also exports the files needed to build a non-secure
application, such as the regression tests of tf-m-tests:

.. code-block:: bash

    cmake -S <tf-m-tests>/tests_reg/spe -B build_spe \
          -DCONFIG_TFM_SOURCE_PATH=<TF-M base folder> \
          -DTFM_PLATFORM=alif/ensemble/e8/rtss_he \
          -DTEST_S=ON -DTEST_NS=ON
    cmake --build build_spe -- install

    cmake -S <tf-m-tests>/tests_reg -B build_test \
          -DCONFIG_SPE_PATH=<absolute path to build_spe>/api_ns \
          -DTFM_TOOLCHAIN_FILE=<absolute path to build_spe>/api_ns/cmake/toolchain_ns_GNUARM.cmake
    cmake --build build_test

``build_test/tfm_s_ns_signed.bin`` holds the signed secure and non-secure
images, one after the other, and is programmed at offset 0x020000.

Programming
-----------

Program the images with the Alif Security Toolkit in the MRAM region of the
core, with MCUboot as the boot image of the core:

- ``bl2.bin`` at offset 0x000000 (0x80000000 on RTSS-HE, 0x80200000 on RTSS-HP)
- the signed secure image at offset 0x020000
- the signed non-secure image at offset 0x070000 (0x060000 on the E1C)

MCUboot provisions its public key, and TF-M the OTP data, on first boot only.
To provision the core again, for example after changing the signing keys,
write zeros to its 16K OTP emulation area at offset 0x1FC000 (0x1DC000 on the
E1C).

Firmware update
---------------

The non-secure image cannot write the secondary slots. It updates the
images through the Firmware Update partition, enabled with
``-DTFM_PARTITION_FIRMWARE_UPDATE=ON -DMCUBOOT_DATA_SHARING=ON``, and the PSA
Firmware Update API: component 0 is the secure image and component 1 the
non-secure image. The partition writes the signed image, as produced by the
build, to the secondary slot and marks it for a test swap. After the reboot,
the new image is running and must be accepted with ``psa_fwu_accept()``,
otherwise MCUboot swaps the previous image back on the next boot.

An update image can also be programmed in the secondary slot of its image
with the Alif Security Toolkit. It must then be signed with ``--align 16 --pad
--erased-val 0``, and with ``--confirm`` to make the update permanent without
accepting it.

--------------

*Copyright (c) 2026 Analog Devices, Inc.*

*SPDX-License-Identifier: BSD-3-Clause*
