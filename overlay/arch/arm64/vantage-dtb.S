/* SPDX-License-Identifier: GPL-2.0 */
/*
 * The Motorola Signature device tree, embedded in the kernel for the
 * fdt-handoff boot path (see CONFIG_ARM64_FDT_HANDOFF).
 */
	.section .dtb.init.rodata,"a"
	.balign 32
	.incbin "arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb"
	.balign 32
