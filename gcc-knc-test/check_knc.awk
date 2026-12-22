#*****************************************************************************
#** Name:        check_knc.awk
#** Description: Check KNC regression object bytes and vector register flow.
#** Limitations: Does not inspect linked libraries or arbitrary programs.
#*****************************************************************************
#** Edit History
#*****************************************************************************
#** Dec 19, 2026 <GPT> Replaced Python regression checks with an awk checker
#** Dec 19, 2026 <GPT> Fixed awk rule syntax for the host awk implementation
#** Dec 19, 2026 <GPT> Added checks for unaligned FP32 and FP64 regression
#** Dec 19, 2026 <GPT> Added byte-alignment and page-boundary checks
#** Dec 19, 2026 <GPT> Added native unpack/pack instruction encoding checks
#** Dec 19, 2026 <GPT> Require native unpack/pack in compiler-generated code
#**	Dec 19,	2026	<GPT> Require FP32 pressure spills, reloads and arithmetic
#**	Dec 19,	2026	<GPT> Check unmasked KNC fused operation encodings
#**	Dec 19,	2026	<GPT> Check automatically contracted vector operations
#**	Dec 19,	2026	<GPT> Check masked KNC unpack and pack encodings
#**	Dec 19,	2026	<GPT> Check masked FP arithmetic instruction encodings
#**	Dec 19,	2026	<GPT> Check supported vector encodings in FFTW codelets
#**	Dec 19,	2026	<GPT> Reject MMX registers in the FFTW instruction scan
#**	Dec 19,	2026	<GPT> Check KNC scalar ABI broadcast and masked stores
#**	Dec 19,	2026	<GPT> Check register-only CDAB and BADC move swizzles
#**	Dec 19,	2026	<GPT> Check all native register move swizzles
#**	Dec 19,	2026	<GPT> Check FP32 scalar ABI broadcast encoding
#**	Dec 19,	2026	<GPT> Check the KNC vector zero instruction used by FFTW
#**	Dec 19,	2026	<GPT> Check native FP32 gather probe instruction bytes
#**	Dec 19,	2026	<GPT> Check compiler-generated KNC FP32 gathers
#**	Dec 19,	2026	<GPT> Check native FP32 scatter probe instruction bytes
#**	Dec 19,	2026	<GPT> Check native FP64 scatter instruction bytes
#**	Dec 19,	2026	<GPT> Check native register XOR instruction bytes
#**	Dec 19,	2026	<GPT> Check masked register swizzle instruction bytes
#**	Dec 20,	2026	<GPT> Permit KNC unpack and pack masks k1 through k7
#**	Dec 20,	2026	<GPT> Check allocator-selected masks in masked regressions
#*****************************************************************************

function Fail(message)
{
	print "KNC check failed: " message > "/dev/stderr"
	errorCount++
}

function CheckVectorBytes(mnemonic, bytes, count, precision, validMask)
{
	precision = (mnemonic ~ /ps$/) ? "fp32" : "fp64"
	validMask = (bytes[4] == "00" || bytes[4] == "08")
	if (mnemonic ~ /^vmovap[ds]$/ && bytes[5] == "28" &&
		bytes[4] ~ /^(10|18|20|28|30|38|40|48|50|58|60|68|70|78)$/ &&
		bytes[6] ~ /^[cdef][0-9a-f]$/)
	{
		validMask = 1
	}
	if ((testMode == "harness" || testMode == "fftw") &&
		mnemonic == "vmovapd" && bytes[5] == "28" &&
		(bytes[4] == "11" || bytes[4] == "19") &&
		bytes[6] ~ /^[cdef][0-9a-f]$/)
	{
		validMask = 1
	}
	if (testMode == "fftw" && (bytes[4] == "01" || bytes[4] == "09"))
	{
		validMask = 1
	}
	if (testMode == "masked_arithmetic" &&
		(functionName == "KNC_MaskedArithmetic64" || functionName == "KNC_MaskedArithmetic32") &&
		mnemonic ~ /^v(add|sub)/)
	{
		validMask = (bytes[4] == "01" || bytes[4] == "09")
	}
	if (count < 6 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]1$/ ||
		!validMask)
	{
		Fail("unexpected vector prefix: " $0)
	}
	if ((precision == "fp32" && bytes[3] !~ /^[0-7][08]$/) ||
		(precision == "fp64" && bytes[3] !~ /^[89abcdef][19]$/))
	{
		Fail("unexpected vector precision prefix: " $0)
	}
	if ((mnemonic ~ /^vmova/ && bytes[5] != "28" && bytes[5] != "29") ||
		(mnemonic ~ /^vadd/ && bytes[5] != "58") ||
		(mnemonic ~ /^vsub/ && bytes[5] != "5c") ||
		(mnemonic ~ /^vmul/ && bytes[5] != "59"))
	{
		Fail("unexpected vector opcode: " $0)
	}
}

function CheckMaskMove(bytes, count, valid)
{
	valid = 0
	if (count >= 4 && bytes[1] == "c5" && bytes[2] ~ /^(78|f8)$/ &&
		bytes[3] ~ /^(90|92|93)$/)
	{
		valid = 1
	}
	if (count >= 5 && bytes[1] == "c4" && bytes[2] ~ /^[02468ace]1$/ &&
		bytes[3] == "78" && bytes[4] ~ /^(90|92|93)$/)
	{
		valid = 1
	}
	if (!valid)
	{
		Fail("unexpected mask-move encoding: " $0)
	}
}

function CheckFMABytes(mnemonic, bytes, count, opcode, prefix)
{
	opcode = (mnemonic ~ /^vfmadd/) ? "b8" : ((mnemonic ~ /^vfmsub/) ? "ba" : ((mnemonic ~ /^vfnmadd/) ? "bc" : "be"))
	prefix = (mnemonic ~ /pd$/) ? "^[89abcdef][19]$" : "^[0-7][19]$"
	if (count < 6 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]2$/ ||
		bytes[3] !~ prefix || (bytes[4] != "00" && bytes[4] != "08") ||
		bytes[5] != opcode)
	{
		Fail("unexpected KNC fused instruction encoding: " $0)
	}
}

function CheckUnpackBytes(mnemonic, bytes, count, prefix, validMask)
{
	validMask = (bytes[4] == "00" || bytes[4] == "08")
	if (testMode == "fftw" && bytes[4] ~ /^0[1-79a-f]$/)
	{
		validMask = 1
	}
	if (testMode == "masked_memory")
	{
		validMask = (bytes[4] ~ /^0[1-79a-f]$/)
	}
	if (mnemonic ~ /pd$/)
	{
		prefix = (mnemonic ~ /^vpack/) ? "^[89abcdef][19]$" : "^[89abcdef][08]$"
	}
	else
	{
		prefix = (mnemonic ~ /^vpack/) ? "^[0-7][19]$" : "^[0-7][08]$"
	}
	if (count < 6 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]2$/ ||
		bytes[3] !~ prefix || !validMask ||
		(mnemonic ~ /^(vloadunpackl|vpackstorel)/ && bytes[5] != "d1") ||
		(mnemonic ~ /^(vloadunpackh|vpackstoreh)/ && bytes[5] != "d5"))
	{
		Fail("unexpected KNC unpack/pack encoding: " $0)
	}
}

function CheckFFTWScalarABI(mnemonic, bytes, count)
{
	if (count < 6 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]2$/ ||
		(mnemonic == "vbroadcastss" ? bytes[3] != "79" : bytes[3] != "f9") ||
		bytes[6] !~ /^[0-9ab][0-9a-f]$/ ||
		(mnemonic == "vbroadcastsd" && (bytes[4] != "08" || bytes[5] != "19")) ||
		(mnemonic == "vbroadcastss" && (bytes[4] != "08" || bytes[5] != "18")) ||
		(mnemonic == "vpackstorelq" && (bytes[4] != "09" || bytes[5] != "d0")))
	{
		Fail("unexpected KNC scalar ABI encoding: " $0)
	}
}

function CheckGatherBytes(bytes, count, text, indexRegister, outputRegister)
{
	if (count < 7 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]2$/ ||
		bytes[3] != "79" || (bytes[4] != "01" && bytes[4] != "09") ||
		bytes[5] != "92" || bytes[6] !~ /^[0-9ab][4c]$/ ||
		bytes[7] !~ /^[89abcdef][0-9a-f]$/)
	{
		Fail("unexpected KNC gather encoding: " $0)
	}
	text = operands
	indexRegister = ""
	outputRegister = ""
	if (match(text, /%zmm[0-9]+/))
	{
		indexRegister = substr(text, RSTART, RLENGTH)
		text = substr(text, RSTART + RLENGTH)
		if (match(text, /%zmm[0-9]+/))
		{
			outputRegister = substr(text, RSTART, RLENGTH)
		}
	}
	if (indexRegister == "" || outputRegister == "" || indexRegister == outputRegister)
	{
		Fail("KNC gather index and destination must be distinct ZMM registers: " $0)
	}
}

BEGIN {
	if (testMode != "fp64" && testMode != "fp32" && testMode != "pressure" && testMode != "unaligned" && testMode != "bounds" && testMode != "native" && testMode != "harness" && testMode != "fma" && testMode != "auto_fma" && testMode != "masked_memory" && testMode != "masked_arithmetic" && testMode != "fftw" && testMode != "gather")
	{
		Fail("unknown test mode " testMode)
	}
	suffix = (testMode == "fp32") ? "ps" : "pd"
}

/^[[:space:]]*[0-9a-fA-F]+[[:space:]]+<[^>]+>:/ {
	functionName = $0
	sub(/^.*</, "", functionName)
	sub(/>:.*/, "", functionName)
	seen[functionName] = 1
	next
}

/^[[:space:]]*[0-9a-fA-F]+:[[:space:]]/ && index($0, "\t") {
	fieldCount = split($0, fields, "\t")
	if (fieldCount < 3)
	{
		next
	}
	byteText = tolower(fields[2])
	gsub(/^[[:space:]]+|[[:space:]]+$/, "", byteText)
	byteCount = split(byteText, bytes, /[[:space:]]+/)
	if (bytes[1] !~ /^[0-9a-f][0-9a-f]$/)
	{
		next
	}
	assembly = tolower(fields[3])
	sub(/^[[:space:]]+/, "", assembly)
	split(assembly, words, /[[:space:]]+/)
	mnemonic = words[1]
	operands = substr(assembly, length(mnemonic) + 1)
	sub(/^[[:space:]]+/, "", operands)

	if (bytes[1] == "c4" || bytes[1] == "c5")
	{
		if (mnemonic != "kmov" && mnemonic != "kmovw")
		{
			Fail("unexpected VEX instruction: " $0)
		}
		else
		{
			CheckMaskMove(bytes, byteCount)
		}
	}
	if (operands ~ /%[xy]mm/)
	{
		Fail("narrow vector register: " $0)
	}
	if (testMode == "fftw" && operands ~ /%mm[0-7]/)
	{
		Fail("MMX register in FFTW executable: " $0)
	}
	if (mnemonic ~ /^v/ && mnemonic !~ /^(vmovap[ds]|vaddp[ds]|vsubp[ds]|vmulp[ds]|vpackstorelp[ds]|vbroadcasts[ds])$/ &&
		!((testMode == "native" || testMode == "unaligned" || testMode == "masked_memory" || testMode == "fftw") && mnemonic ~ /^(vloadunpack[lh]p[ds]|vpackstore[lh]p[ds])$/) &&
		!(testMode == "fftw" && mnemonic == "vpackstorelq") &&
		!((testMode == "harness" || testMode == "fftw") && mnemonic == "vpxorq") &&
		!(testMode == "gather" && mnemonic == "vgatherdps") &&
		!(testMode == "gather" && mnemonic == "vscatterdps") &&
		!((testMode == "harness" || testMode == "fftw") && mnemonic == "vgatherdps") &&
		!((testMode == "harness" || testMode == "fftw") && mnemonic == "vscatterdpd") &&
		!((testMode == "fma" || testMode == "auto_fma" || testMode == "fftw") && mnemonic ~ /^vf(madd|msub|nmadd|nmsub)231p[ds]$/))
	{
		Fail("unexpected vector instruction: " $0)
	}
	if (mnemonic ~ /^(vmovap[ds]|vaddp[ds]|vsubp[ds]|vmulp[ds])$/)
	{
		CheckVectorBytes(mnemonic, bytes, byteCount)
	}
	if ((testMode == "harness" || testMode == "fftw") && mnemonic == "vgatherdps")
	{
		CheckGatherBytes(bytes, byteCount)
	}
	if ((testMode == "harness" || testMode == "fftw") && mnemonic == "vscatterdpd")
	{
		if (byteCount < 7 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]2$/ ||
			bytes[3] != "f9" || (bytes[4] != "01" && bytes[4] != "09") ||
			bytes[5] != "a2" || bytes[6] !~ /^[0-9ab][4c]$/ ||
			bytes[7] !~ /^[cdef][0-9a-f]$/)
		{
			Fail("unexpected KNC FP64 scatter encoding: " $0)
		}
	}
	if ((testMode == "harness" || testMode == "fftw") && mnemonic == "vpxorq" &&
		(byteCount != 6 || bytes[1] != "62" || bytes[2] !~ /^[0-9a-f]1$/ ||
		 bytes[3] !~ /^[89abcdef][159d]$/ ||
		 (bytes[4] != "00" && bytes[4] != "08") || bytes[5] != "ef" ||
		 bytes[6] !~ /^[cdef][0-9a-f]$/))
	{
		Fail("unexpected KNC register XOR encoding: " $0)
	}
	if (testMode == "gather")
	{
		if (mnemonic == "vgatherdps")
		{
			if (byteCount != 7 || bytes[1] != "62" || bytes[2] != "f2" ||
				bytes[3] != "79" || (bytes[4] != "01" && bytes[4] != "09") ||
				bytes[5] != "92" || bytes[6] != "0c" || bytes[7] != "86")
			{
				Fail("unexpected KNC FP32 gather encoding: " $0)
			}
			gatherCount++
		}
		if (mnemonic == "vscatterdps")
		{
			if (byteCount != 7 || bytes[1] != "62" || bytes[2] != "f2" ||
				bytes[3] != "79" || (bytes[4] != "01" && bytes[4] != "09") ||
				bytes[5] != "a2" || bytes[6] != "0c" || bytes[7] != "87")
			{
				Fail("unexpected KNC FP32 scatter encoding: " $0)
			}
			scatterCount++
		}
		if (mnemonic == "kmov" || mnemonic == "kmovw")
		{
			maskMoveCount++
		}
		next
	}
	if ((testMode == "fma" || testMode == "auto_fma" || testMode == "fftw") && mnemonic ~ /^vf(madd|msub|nmadd|nmsub)231p[ds]$/)
	{
		CheckFMABytes(mnemonic, bytes, byteCount)
		instructionCount[functionName, mnemonic]++
	}
	if (testMode == "fftw")
	{
		if (mnemonic == "vbroadcastsd" || mnemonic == "vbroadcastss" || mnemonic == "vpackstorelq")
		{
			CheckFFTWScalarABI(mnemonic, bytes, byteCount)
		}
		if (mnemonic ~ /^(vloadunpack[lh]p[ds]|vpackstore[lh]p[ds])$/)
		{
			CheckUnpackBytes(mnemonic, bytes, byteCount)
		}
		if (mnemonic ~ /^(vmovap[ds]|vaddp[ds]|vsubp[ds]|vmulp[ds]|vloadunpack[lh]p[ds]|vpackstore[lh]p[ds]|vf(madd|msub|nmadd|nmsub)231p[ds])$/)
		{
			fftwVectorCount++
		}
		next
	}
	if (testMode == "fma" || testMode == "auto_fma")
	{
		next
	}
	if (testMode == "masked_memory")
	{
		if ((functionName == "KNC_MaskedLoad64" || functionName == "KNC_MaskedLoad32" ||
			functionName == "KNC_MaskedStore64" || functionName == "KNC_MaskedStore32") &&
			mnemonic ~ /^(vloadunpack[lh]p[ds]|vpackstore[lh]p[ds])$/)
		{
			CheckUnpackBytes(mnemonic, bytes, byteCount)
			instructionCount[functionName, mnemonic]++
		}
		next
	}
	if (testMode == "masked_arithmetic")
	{
		if (mnemonic ~ /^v(add|sub)p[ds]$/)
		{
			instructionCount[functionName, mnemonic]++
		}
		next
	}
	if (testMode == "native" || testMode == "unaligned")
	{
		if (mnemonic ~ /^(vloadunpack[lh]p[ds]|vpackstore[lh]p[ds])$/)
		{
			CheckUnpackBytes(mnemonic, bytes, byteCount)
			instructionCount[functionName, mnemonic]++
		}
		if (mnemonic == "vaddpd" || mnemonic == "vaddps")
		{
			instructionCount[functionName, mnemonic]++
		}
		if (testMode == "native")
		{
			next
		}
	}
	if (testMode == "harness")
	{
		next
	}
	if (testMode == "unaligned" || testMode == "bounds")
	{
		if ((functionName == "KNC_UnalignedFP64" || functionName == "KNC_ByteFP64") && mnemonic == "vaddpd")
		{
			unalignedFP64 = 1
		}
		if ((functionName == "KNC_UnalignedFP32" || functionName == "KNC_ByteFP32") && mnemonic == "vaddps")
		{
			unalignedFP32 = 1
		}
		next
	}

	registerCount = 0
	registerText = operands
	while (match(registerText, /%zmm[0-9]+/))
	{
		registerCount++
		registers[registerCount] = substr(registerText, RSTART, RLENGTH)
		registerText = substr(registerText, RSTART + RLENGTH)
	}
	operandCount = split(operands, parts, ",")

	if (testMode == "pressure" && functionName == "KNC_PressureChain")
	{
		if (mnemonic ~ /^and/ && operands ~ /%rsp/ && operands ~ /(ffffffc0|\$-0x40)/)
		{
			stackAdjustment = 1
		}
		if (mnemonic == "vmovapd" && operands ~ /%r(sp|bp)/ && operandCount == 2)
		{
			if (parts[1] ~ /%zmm/ && parts[2] ~ /\(/)
			{
				spillStores++
			}
			if (parts[1] ~ /\(/ && parts[2] ~ /%zmm/)
			{
				spillLoads++
			}
		}
	}
	if (testMode == "pressure" && functionName == "KNC_RegisterMove" &&
		mnemonic == "vmovapd" && registerCount == 2 && operands !~ /\(/)
	{
		registerMoves++
	}
	if (testMode == "pressure" && functionName == "KNC_PressureFP32")
	{
		if (mnemonic ~ /^and/ && operands ~ /%rsp/ && operands ~ /(ffffffc0|\$-0x40)/)
		{
			floatStackAdjustment = 1
		}
		if (mnemonic == "vmovaps" && operands ~ /%r(sp|bp)/ && operandCount == 2)
		{
			if (parts[1] ~ /%zmm/ && parts[2] ~ /\(/)
			{
				floatSpillStores++
			}
			if (parts[1] ~ /\(/ && parts[2] ~ /%zmm/)
			{
				floatSpillLoads++
			}
		}
		if (mnemonic == "vaddps" || mnemonic == "vsubps" || mnemonic == "vmulps")
		{
			floatArithmetic[mnemonic]++
		}
	}
	if (testMode == "pressure")
	{
		next
	}
	if (functionName == "KNC_ScalarChain")
	{
		if (mnemonic !~ /^(mov|movl|movq|movabs|movabsq|lea|leaq|push|pushq|pop|popq|ret|retq|nop|nopl|nopw|xchg|xchgq|add|addq|sub|subq|and|andq|xor|xorl|or|orq|cmp|cmpq|cmpl|test|testq|testl|leave|leaveq|fld|fldl|flds|fst|fstl|fstp|fstpl|fstps|fadd|faddl|faddp|fsub|fsubl|fsubp|fsubrp|fmul|fmull|fmulp|fxch|fwait|fnop|vpackstorelp[ds]|vbroadcasts[ds]|kmov|kmovw)$/)
		{
			Fail("unexpected scalar instruction: " $0)
		}
		if (mnemonic ~ /^f(add|sub|mul)/)
		{
			scalarArithmetic = 1
		}
	}
	if (functionName != "KNC_VectorChain")
	{
		next
	}
	if (operands ~ /%r(sp|bp)/)
	{
		Fail("vector kernel uses the stack: " $0)
	}
	if (mnemonic == "vmova" suffix && operandCount == 2)
	{
		if (parts[1] ~ /\(/ && registerCount == 1)
		{
			registerValue[registers[1]] = "load"
			loads++
		}
		else if (parts[2] ~ /\(/ && registerCount == 1)
		{
			if (registerValue[registers[1]] != "mul")
			{
				Fail("store does not consume vector multiplication")
			}
			stores++
		}
		else if (registerCount == 2)
		{
			registerValue[registers[2]] = registerValue[registers[1]]
		}
		else
		{
			Fail("unexpected move operands: " $0)
		}
	}
	else if (mnemonic == "vadd" suffix || mnemonic == "vsub" suffix || mnemonic == "vmul" suffix)
	{
		if (registerCount != 3)
		{
			Fail("arithmetic must use three vector registers: " $0)
		}
		else if (mnemonic == "vadd" suffix)
		{
			if (registerValue[registers[1]] != "load" || registerValue[registers[2]] != "load")
			{
				Fail("addition does not consume two loaded vectors")
			}
			registerValue[registers[3]] = "add"
			adds++
		}
		else if (mnemonic == "vsub" suffix)
		{
			if (registerValue[registers[1]] != "add" && registerValue[registers[2]] != "add")
			{
				Fail("subtraction does not consume the vector sum")
			}
			registerValue[registers[3]] = "sub"
			subtracts++
		}
		else
		{
			if (registerValue[registers[1]] != "sub" && registerValue[registers[2]] != "sub")
			{
				Fail("multiplication does not consume the vector difference")
			}
			registerValue[registers[3]] = "mul"
			multiplies++
		}
	}
	else if (mnemonic !~ /^(mov|movl|movq|movabs|movabsq|lea|leaq|push|pushq|pop|popq|ret|retq|nop|nopl|nopw|xchg|xchgq|add|addq|sub|subq|and|andq|xor|xorl|or|orq|cmp|cmpq|cmpl|test|testq|testl|leave|leaveq)$/)
	{
		Fail("unexpected vector-kernel instruction: " $0)
	}
}

END {
	if (testMode == "gather")
	{
		if (!seen["KNC_GatherProbe"] || !seen["KNC_ScatterProbe"] ||
			gatherCount != 1 || scatterCount != 1 || maskMoveCount != 4)
		{
			Fail("missing gather, scatter, or completion-mask instructions")
		}
	}
	else if (testMode == "fftw")
	{
		if (!fftwVectorCount)
		{
			Fail("no checked vector instructions in FFTW object")
		}
	}
	else if (testMode == "masked_arithmetic")
	{
		if (!instructionCount["KNC_MaskedArithmetic64", "vaddpd"] ||
			instructionCount["KNC_MaskedArithmetic64", "vsubpd"] < 2 ||
			!instructionCount["KNC_MaskedArithmetic32", "vaddps"] ||
			instructionCount["KNC_MaskedArithmetic32", "vsubps"] < 2)
		{
			Fail("missing FP64 or FP32 masked arithmetic operations")
		}
	}
	else if (testMode == "masked_memory")
	{
		if (!instructionCount["KNC_MaskedLoad64", "vloadunpacklpd"] ||
			!instructionCount["KNC_MaskedLoad32", "vloadunpacklps"] ||
			!instructionCount["KNC_MaskedStore64", "vpackstorelpd"] ||
			!instructionCount["KNC_MaskedStore32", "vpackstorelps"])
		{
			Fail("missing FP64 or FP32 masked unpack/pack operations")
		}
	}
	else if (testMode == "auto_fma")
	{
		if (!seen["KNC_AutoFMA64"] || !seen["KNC_AutoFMA32"] ||
			!instructionCount["KNC_AutoFMA64", "vfmadd231pd"] ||
			!instructionCount["KNC_AutoFMA32", "vfmadd231ps"])
		{
			Fail("missing automatically contracted FP64 or FP32 operation")
		}
	}
	else if (testMode == "fma")
	{
		if (!seen["KNC_FMA64"] || !seen["KNC_FMA32"] ||
			!instructionCount["KNC_FMA64", "vfmadd231pd"] ||
			!instructionCount["KNC_FMA64", "vfmsub231pd"] ||
			!instructionCount["KNC_FMA64", "vfnmadd231pd"] ||
			!instructionCount["KNC_FMA32", "vfmadd231ps"] ||
			!instructionCount["KNC_FMA32", "vfmsub231ps"] ||
			!instructionCount["KNC_FMA32", "vfnmadd231ps"])
		{
			Fail("missing required FP64 or FP32 fused operations")
		}
	}
	else if (testMode == "native")
	{
		if (!seen["KNC_UnalignedFP64"] || !seen["KNC_UnalignedFP32"] ||
			instructionCount["KNC_UnalignedFP64", "vloadunpacklpd"] != 2 ||
			instructionCount["KNC_UnalignedFP64", "vloadunpackhpd"] != 2 ||
			instructionCount["KNC_UnalignedFP64", "vpackstorelpd"] != 1 ||
			instructionCount["KNC_UnalignedFP64", "vpackstorehpd"] != 1 ||
			instructionCount["KNC_UnalignedFP64", "vaddpd"] != 1 ||
			instructionCount["KNC_UnalignedFP32", "vloadunpacklps"] != 2 ||
			instructionCount["KNC_UnalignedFP32", "vloadunpackhps"] != 2 ||
			instructionCount["KNC_UnalignedFP32", "vpackstorelps"] != 1 ||
			instructionCount["KNC_UnalignedFP32", "vpackstorehps"] != 1 ||
			instructionCount["KNC_UnalignedFP32", "vaddps"] != 1)
		{
			Fail("missing native unpack/pack probe instructions")
		}
	}
	else if (testMode == "harness")
	{
		# The harness calls the checked assembly functions; it defines neither.
	}
	else if (testMode == "bounds")
	{
		if (!seen["KNC_ByteFP64"] || !seen["KNC_ByteFP32"] ||
			!unalignedFP64 || !unalignedFP32)
		{
			Fail("missing byte-misaligned FP64 or FP32 vector addition")
		}
	}
	else if (testMode == "unaligned")
	{
		if (!seen["KNC_UnalignedFP64"] || !seen["KNC_UnalignedFP32"] ||
			!unalignedFP64 || !unalignedFP32 ||
			instructionCount["KNC_UnalignedFP64", "vloadunpacklpd"] != 2 ||
			instructionCount["KNC_UnalignedFP64", "vloadunpackhpd"] != 2 ||
			instructionCount["KNC_UnalignedFP64", "vpackstorelpd"] != 1 ||
			instructionCount["KNC_UnalignedFP64", "vpackstorehpd"] != 1 ||
			instructionCount["KNC_UnalignedFP32", "vloadunpacklps"] != 2 ||
			instructionCount["KNC_UnalignedFP32", "vloadunpackhps"] != 2 ||
			instructionCount["KNC_UnalignedFP32", "vpackstorelps"] != 1 ||
			instructionCount["KNC_UnalignedFP32", "vpackstorehps"] != 1)
		{
			Fail("missing compiler-generated unaligned unpack/pack or arithmetic")
		}
	}
	else if (testMode == "pressure")
	{
		if (!seen["KNC_PressureChain"] || !seen["KNC_RegisterMove"] || !seen["KNC_StackAlignment"] ||
			spillStores < 3 || spillLoads < 3 || registerMoves < 1 || !stackAdjustment)
		{
			Fail("missing required spill, reload, register move, or stack alignment")
		}
		if (!seen["KNC_PressureFP32"] || floatSpillStores < 3 || floatSpillLoads < 3 ||
			!floatStackAdjustment || !floatArithmetic["vaddps"] ||
			!floatArithmetic["vsubps"] || !floatArithmetic["vmulps"])
		{
			Fail("missing FP32 spills, reloads, stack alignment, or arithmetic")
		}
	}
	else if (!seen["KNC_VectorChain"] || !seen["KNC_ScalarChain"] || !scalarArithmetic ||
		loads < 3 || adds < 1 || subtracts < 1 || multiplies < 1 || stores < 1)
	{
		Fail("missing required vector chain or scalar arithmetic")
	}
	if (errorCount != 0)
	{
		exit 1
	}
	print "KNC " testMode " encoding checks passed."
	if (testMode == "fftw")
	{
		print "Scope: supplied object or executable; dynamic libraries are not inspected."
	}
	else
	{
		print "Scope: regression object; library code is not inspected."
	}
}
