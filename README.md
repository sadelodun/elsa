# ELSA — Embedded Linux Systems Academy

A hands-on Embedded Linux learning and engineering project built around
a BeagleBone Black Rev C and mainline Linux.

## Focus

- Linux kernel bring-up
- ARM/AM335x platform
- U-Boot and kernel boot
- Device Tree
- GPIO and kernel subsystems
- Linux kernel modules
- Character-device drivers
- Interrupts and event-driven I/O
- Buildroot
- Embedded Linux userspace integration
- Kernel debugging and validation
- Physical hardware testing

## Hardware

- BeagleBone Black Rev C
- TI AM335x
- ARMv7 Cortex-A8
- 4 GB eMMC
- SD-card based experimental system

## Repository structure

- `kernel/` — curated Linux kernel work developed during ELSA
- `buildroot/` — Buildroot configuration and integration material
- `patches/` — exported patches representing significant changes
- `docs/` — engineering notes and milestone documentation
- `hardware/` — hardware-specific documentation
- `scripts/` — reproducibility and synchronization scripts

The upstream Linux and Buildroot source trees are maintained separately
in the ELSA development workspace.
