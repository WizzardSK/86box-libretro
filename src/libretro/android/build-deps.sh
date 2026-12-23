#!/bin/bash
# The core's libraries for Android, static and position independent, into a
# prefix, with the NDK in ANDROID_NDK_ROOT:
#   src/libretro/android/build-deps.sh <prefix> <abi> [api level, default 24]
set -e

PREFIX=$(mkdir -p "$1" && cd "$1" && pwd)
ABI=$2
API=${3:-24}
NPROCS=${NPROCS:-$(nproc)}
WORK=$PREFIX/build
mkdir -p "$WORK"
cd "$WORK"

clone() {
	[ -d "$2" ] || git clone -q --depth 1 --branch "$3" "$1" "$2"
}

build() {
	local src=$1
	shift
	echo "== $src"
	cmake -S "$src" -B "b/${src//\//_}" -G Ninja \
		-DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
		-DANDROID_ABI="$ABI" -DANDROID_PLATFORM="android-$API" \
		-DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_PREFIX_PATH="$PREFIX" -DCMAKE_FIND_ROOT_PATH="$PREFIX" "$@"
	cmake --build "b/${src//\//_}" --parallel "$NPROCS" --target install
}

clone https://github.com/madler/zlib zlib v1.3.1
build zlib -DZLIB_BUILD_EXAMPLES=OFF
# only the static library, under the name FindZLIB looks for
rm -f "$PREFIX"/lib/libz.so* "$PREFIX"/lib/libzlib.so*
[ -f "$PREFIX/lib/libzlibstatic.a" ] && mv "$PREFIX/lib/libzlibstatic.a" "$PREFIX/lib/libz.a"

clone https://github.com/pnggroup/libpng libpng v1.6.44
build libpng -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_TOOLS=OFF -DPNG_FRAMEWORK=OFF \
	-DZLIB_ROOT="$PREFIX"

clone https://github.com/freetype/freetype freetype VER-2-13-3
build freetype -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_BZIP2=ON \
	-DFT_DISABLE_PNG=ON -DFT_DISABLE_ZLIB=ON

clone https://github.com/libsndfile/libsndfile libsndfile 1.2.2
build libsndfile -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_TESTING=OFF \
	-DENABLE_EXTERNAL_LIBS=OFF -DENABLE_MPEG=OFF -DENABLE_CPACK=OFF -DINSTALL_MANPAGES=OFF

# iconv: bionic has it only from API level 28
echo "== libiconv"
[ -d libiconv-1.17 ] || { curl -fsSL https://ftp.gnu.org/pub/gnu/libiconv/libiconv-1.17.tar.gz | tar xz; }
case "$ABI" in
	arm64-v8a) TRIPLE=aarch64-linux-android ;;
	armeabi-v7a) TRIPLE=armv7a-linux-androideabi ;;
	x86_64) TRIPLE=x86_64-linux-android ;;
	x86) TRIPLE=i686-linux-android ;;
esac
TC=$ANDROID_NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/bin
(cd libiconv-1.17 && rm -rf b && mkdir b && cd b &&
	CC="$TC/$TRIPLE$API-clang" AR="$TC/llvm-ar" RANLIB="$TC/llvm-ranlib" CFLAGS="-O2 -fPIC" \
	../configure --host="$TRIPLE" --prefix="$PREFIX" --enable-static --disable-shared --disable-nls >/dev/null &&
	make -j"$NPROCS" >/dev/null && make install >/dev/null)
