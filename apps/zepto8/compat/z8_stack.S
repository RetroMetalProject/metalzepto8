/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/* z8_on_stack (fn, top): fn () on a stack of its own (eris goes as deep as the cart's tables; Circle's stack has 128 KB) */
	.text
	.globl	z8_on_stack
z8_on_stack:
	stp	x29, x30, [sp, #-32]!
	str	x19, [sp, #16]
	mov	x29, sp
	mov	x19, sp
	mov	sp, x1
	blr	x0
	mov	sp, x19
	ldr	x19, [sp, #16]
	ldp	x29, x30, [sp], #32
	ret
