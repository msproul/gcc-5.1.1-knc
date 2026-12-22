#*****************************************************************************
#** Name:        knc_gather_probe.s
#** Description: Probe KNC FP32 gather with a completion-mask loop.
#** Limitations: All addresses are element-aligned; index and output are aligned.
#*****************************************************************************
#** Edit History
#*****************************************************************************
#**	Dec 19,	2026	<GPT> Added native gather and completion-mask probe
#**	Dec 19,	2026	<GPT> Added native FP32 scatter completion-mask probe
#*****************************************************************************
	.text
	.globl KNC_GatherProbe
	.type KNC_GatherProbe, @function
KNC_GatherProbe:
	vmovaps	(%rdx), %zmm0
	mov	$65535, %eax
	kmov	%eax, %k1
	xor	%r8d, %r8d
.Lgather_retry:
	vgatherdps	(%rsi,%zmm0,4), %zmm1{%k1}
	inc	%r8d
	kmov	%k1, %eax
	test	%eax, %eax
	jne	.Lgather_retry
	vmovaps	%zmm1, (%rdi)
	mov	%r8d, %eax
	ret
	.size KNC_GatherProbe, .-KNC_GatherProbe

	.globl KNC_ScatterProbe
	.type KNC_ScatterProbe, @function
KNC_ScatterProbe:
	vmovaps	(%rsi), %zmm0
	vmovaps	(%rdx), %zmm1
	mov	$65535, %eax
	kmov	%eax, %k1
	xor	%r8d, %r8d
.Lscatter_retry:
	vscatterdps	%zmm1, (%rdi,%zmm0,4){%k1}
	inc	%r8d
	kmov	%k1, %eax
	test	%eax, %eax
	jne	.Lscatter_retry
	mov	%r8d, %eax
	ret
	.size KNC_ScatterProbe, .-KNC_ScatterProbe

	.section .note.GNU-stack,"",@progbits
