#!/usr/bin/env bash
set -euo pipefail

# Build a pinned, non-GPL FFmpeg with the OpenH264 encoder enabled.
# Ubuntu's distro FFmpeg build is not assumed to expose libopenh264.
FFMPEG_VERSION="6.1.1"
ROOT="${RUNNER_TEMP:-$HOME}"
WORK="$ROOT/vz-ffmpeg-openh264"
PREFIX="$ROOT/ffmpeg-openh264"

sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential pkg-config yasm nasm curl xz-utils \
  libopenh264-dev libfreetype6-dev libfontconfig1-dev \
  libfribidi-dev libharfbuzz-dev

rm -rf "$WORK"
mkdir -p "$WORK"
curl --fail --location --retry 3 \
  "https://ffmpeg.org/releases/ffmpeg-${FFMPEG_VERSION}.tar.xz" \
  --output "$WORK/ffmpeg.tar.xz"
tar -xJf "$WORK/ffmpeg.tar.xz" -C "$WORK"
cd "$WORK/ffmpeg-${FFMPEG_VERSION}"

./configure \
  --prefix="$PREFIX" \
  --enable-static \
  --disable-shared \
  --disable-debug \
  --disable-doc \
  --disable-ffplay \
  --disable-gpl \
  --disable-nonfree \
  --enable-libopenh264 \
  --enable-libfreetype \
  --enable-libfontconfig \
  --enable-libfribidi \
  --enable-libharfbuzz

make -j2
make install

"$PREFIX/bin/ffmpeg" -hide_banner -encoders | grep -q "libopenh264"
"$PREFIX/bin/ffmpeg" -hide_banner -filters | grep -q "drawtext"
"$PREFIX/bin/ffprobe" -version >/dev/null

if [[ -n "${GITHUB_PATH:-}" ]]; then
  echo "$PREFIX/bin" >> "$GITHUB_PATH"
else
  echo "FFmpeg with OpenH264 installed at: $PREFIX/bin"
fi
