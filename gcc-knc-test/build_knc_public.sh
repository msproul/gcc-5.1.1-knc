#!/bin/bash
#*****************************************************************************
#** Name:        build_knc_public.sh
#** Description: Build the experimental KNC cross compiler.
#** Usage:       Set KNC_MPSS, then run ./build_knc_public.sh
#*****************************************************************************
#** Edit History
#*****************************************************************************
#**	Dec 20,	2026	<GPT> Added configurable public compiler build
#*****************************************************************************
set -euo pipefail

testDir="$(cd "$(dirname "$0")" && pwd)"
sourceDir="$(cd "$testDir/.." && pwd)"
buildDir="${KNC_BUILD_DIR:-$testDir/public-build}"
installDir="${KNC_INSTALL_DIR:-$testDir/public-install}"
: "${KNC_MPSS:?Set KNC_MPSS to the MPSS SDK root}"
toolsDir="$KNC_MPSS/sysroots/x86_64-mpsssdk-linux/usr/bin/k1om-mpss-linux"
sysroot="$KNC_MPSS/sysroots/k1om-mpss-linux"

if [[ ! -x "$toolsDir/k1om-mpss-linux-as" || ! -x "$toolsDir/k1om-mpss-linux-ld" || ! -d "$sysroot/usr/lib" ]]
then
	echo "MPSS assembler, linker, or sysroot usr/lib is missing." >&2
	exit 1
fi
if [[ -f "$buildDir/Makefile" ]]
then
	if ! grep -Fxq "prefix = $installDir" "$buildDir/Makefile" || ! grep -Fxq "srcdir = $sourceDir" "$buildDir/Makefile"
	then
		echo "Existing build directory has a different source or install prefix." >&2
		exit 1
	fi
elif [[ -d "$buildDir" && -n "$(ls -A "$buildDir")" ]]
then
	echo "Build directory is not empty and has no configured Makefile." >&2
	exit 1
fi

mkdir -p "$buildDir/compiler-work" "$installDir"
export TMPDIR="$buildDir/compiler-work" TMP="$buildDir/compiler-work" TEMP="$buildDir/compiler-work"
export CC="${KNC_HOST_CC:-gcc}" CXX="${KNC_HOST_CXX:-g++}"
export PATH="$toolsDir:$PATH"
cd "$buildDir"
if [[ ! -f Makefile ]]
then
	"$sourceDir/configure" \
		--build=x86_64-linux-gnu --host=x86_64-linux-gnu \
		--target=k1om-mpss-linux --prefix="$installDir" \
		--with-as="$toolsDir/k1om-mpss-linux-as" --with-ld="$toolsDir/k1om-mpss-linux-ld" \
		--with-sysroot="$sysroot" --with-local-prefix="$sysroot/usr" \
		--disable-bootstrap --disable-multilib --enable-languages=c,c++ \
		--enable-shared --enable-threads=posix --enable-c99 --enable-long-long \
		--enable-symvers=gnu --enable-libstdcxx-pch --program-prefix=k1om-mpss-linux- \
		--enable-target-optspace --enable-lto --with-system-zlib --with-linker-hash-style=gnu \
		--enable-cheaders=c_global --disable-libunwind-exceptions --disable-libssp \
		--disable-libgomp --disable-libmudflap --enable-nls --enable-__cxa_atexit \
		--disable-libitm --disable-silent-rules --disable-dependency-tracking
fi
make -j"${KNC_JOBS:-8}"
make -j"${KNC_JOBS:-8}" install
echo "Compiler installed in $installDir"
