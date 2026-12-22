#!/bin/bash
#*****************************************************************************
#** Name:        test_knc_public.sh
#** Description: Check KNC regressions and run them on a Xeon Phi.
#** Usage:       Set KNC_MPSS and KNC_REMOTE, then run ./test_knc_public.sh
#*****************************************************************************
#** Edit History
#*****************************************************************************
#**	Dec 20,	2026	<GPT> Added configurable public hardware regression
#*****************************************************************************
set -euo pipefail

testDir="$(cd "$(dirname "$0")" && pwd)"
: "${KNC_MPSS:?Set KNC_MPSS to the MPSS SDK root}"
: "${KNC_REMOTE:?Set KNC_REMOTE to the Xeon Phi login, for example user@host}"
compiler="${KNC_COMPILER:-$testDir/public-install/bin/k1om-mpss-linux-gcc}"
toolsDir="$KNC_MPSS/sysroots/x86_64-mpsssdk-linux/usr/bin/k1om-mpss-linux"
objdump="$toolsDir/k1om-mpss-linux-objdump"
stamp="$(date +%Y%m%d_%H%M%S)_$$"
results="$testDir/public-test-$stamp"

if [[ ! "$KNC_REMOTE" =~ ^[a-zA-Z0-9._-]+@[a-zA-Z0-9.:-]+$ ]]
then
	echo "KNC_REMOTE must be a user@host login." >&2
	exit 1
fi
if [[ ! -x "$compiler" || ! -x "$objdump" ]]
then
	echo "Compiler or KNC objdump is missing." >&2
	exit 1
fi
mkdir -p "$results/temp"
export TMPDIR="$results/temp" TMP="$results/temp" TEMP="$results/temp"
export PATH="$toolsDir:$PATH"
echo "Results: $results"
echo "1. Compiling and checking regression objects..."
for mode in fp64 fp32 pressure unaligned bounds intrinsic64 intrinsic32 intrinsic_unaligned fma masked_memory scatter shuffle alias abi
do
	case "$mode" in
		fp64) name=knc_fp64_regress; check=fp64 ;;
		fp32) name=knc_fp32_regress; check=fp32 ;;
		pressure) name=knc_spill_test; check=pressure ;;
		unaligned) name=knc_unaligned_test; check=unaligned ;;
		bounds) name=knc_bounds_test; check=bounds ;;
		intrinsic64) name=knc_intrinsic64; check=fp64 ;;
		intrinsic32) name=knc_intrinsic32; check=fp32 ;;
		intrinsic_unaligned) name=knc_intrinsic_unaligned; check=bounds ;;
		fma) name=knc_fma_test; check=fma ;;
		masked_memory) name=knc_masked_memory; check=masked_memory ;;
		scatter) name=knc_scatter_test; check=harness ;;
		shuffle) name=knc_shuffle_test; check=fftw ;;
		alias) name=knc_mask_alias; check=fftw ;;
		abi) name=knc_abi_test; check=harness ;;
	esac
	echo "   $mode"
	"$compiler" -O2 -mknc -ffp-contract=off -fno-inline -fno-tree-vectorize -fno-ipa-cp \
		-c "$testDir/$name.c" -o "$results/$mode.o"
	"$objdump" -dr --insn-width=16 "$results/$mode.o" > "$results/$mode.dis"
	awk -v testMode="$check" -f "$testDir/check_knc.awk" "$results/$mode.dis" > "$results/$mode.check"
	if [[ "$mode" == abi ]]
	then
		"$compiler" -O2 -mknc -ffp-contract=off -fno-inline -fno-tree-vectorize -fno-ipa-cp \
			-c "$testDir/knc_abi_callee.c" -o "$results/abi_callee.o"
		"$objdump" -dr --insn-width=16 "$results/abi_callee.o" > "$results/abi_callee.dis"
		awk -v testMode=harness -f "$testDir/check_knc.awk" "$results/abi_callee.dis" > "$results/abi_callee.check"
		"$compiler" -mknc "$results/$mode.o" "$results/abi_callee.o" -o "$results/$mode"
	else
		"$compiler" -mknc "$results/$mode.o" -o "$results/$mode"
	fi
done
if [[ -n "${KNC_FFTW_BENCH:-}" ]]
then
	"$objdump" -dr --insn-width=16 "$KNC_FFTW_BENCH" > "$results/fftw.dis"
	awk -v testMode=fftw -f "$testDir/check_knc.awk" "$results/fftw.dis" > "$results/fftw.check"
fi

echo "2. Copying checked programs to $KNC_REMOTE..."
for mode in fp64 fp32 pressure unaligned bounds intrinsic64 intrinsic32 intrinsic_unaligned fma masked_memory scatter shuffle alias abi
do
	scp "$results/$mode" "$KNC_REMOTE:knc_public_${mode}_$stamp"
done
if [[ -n "${KNC_FFTW_BENCH:-}" ]]
then
	scp "$KNC_FFTW_BENCH" "$KNC_REMOTE:knc_public_fftw_$stamp"
fi
echo "3. Running numerical regressions on the Xeon Phi..."
ssh -t "$KNC_REMOTE" "
	set -e
	for mode in fp64 fp32 pressure unaligned bounds intrinsic64 intrinsic32 intrinsic_unaligned fma masked_memory scatter shuffle alias abi
	do
		echo Compiler test: \$mode
		./knc_public_\${mode}_$stamp
	done
" 2>&1 | tee "$results/hardware.log"
if [[ -n "${KNC_FFTW_BENCH:-}" ]]
then
	ssh -t "$KNC_REMOTE" "./knc_public_fftw_$stamp -oestimate --verify-rounds=1 -v1 --verify 1024 --verify 4096 --verify 65536 --verify 256x256 --verify 512x512" 2>&1 | tee "$results/fftw-hardware.log"
fi
echo "Finished. Results: $results"
