#*****************************************************************************
#** Name:        knc_unpack_probe.s
#** Description: Probe KNC native unaligned FP64 and FP32 load/store pairs.
#** Limitations: Addresses must be aligned to the size of one element.
#*****************************************************************************
#** Edit History
#*****************************************************************************
#** Dec 19, 2026 <GPT> Added native KNC unpack and pack instruction probe
#*****************************************************************************
	.text
	.globl KNC_UnalignedFP64
	.type KNC_UnalignedFP64, @function
KNC_UnalignedFP64:
	vloadunpacklpd	(%rsi), %zmm0
	vloadunpackhpd	64(%rsi), %zmm0
	vloadunpacklpd	(%rdx), %zmm1
	vloadunpackhpd	64(%rdx), %zmm1
	vaddpd	%zmm1, %zmm0, %zmm0
	vpackstorelpd	%zmm0, (%rdi)
	vpackstorehpd	%zmm0, 64(%rdi)
	ret
	.size KNC_UnalignedFP64, .-KNC_UnalignedFP64

	.globl KNC_UnalignedFP32
	.type KNC_UnalignedFP32, @function
KNC_UnalignedFP32:
	vloadunpacklps	(%rsi), %zmm0
	vloadunpackhps	64(%rsi), %zmm0
	vloadunpacklps	(%rdx), %zmm1
	vloadunpackhps	64(%rdx), %zmm1
	vaddps	%zmm1, %zmm0, %zmm0
	vpackstorelps	%zmm0, (%rdi)
	vpackstorehps	%zmm0, 64(%rdi)
	ret
	.size KNC_UnalignedFP32, .-KNC_UnalignedFP32

	.section .note.GNU-stack,"",@progbits
