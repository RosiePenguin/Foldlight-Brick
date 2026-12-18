#!/usr/bin/env bash
set -Eeuo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_root"

zig_command="${ZIG:-$(command -v zig || command -v zig.exe || true)}"
if [[ -z "$zig_command" ]]; then
    echo "找不到 zig。请安装 Zig 0.13 或更高版本，并确保 zig 在 PATH 中，或设置 ZIG=/path/to/zig。" >&2
    exit 1
fi
for command_name in curl dpkg-deb sha256sum; do
    if ! command -v "$command_name" >/dev/null 2>&1; then
        echo "找不到 $command_name，请先安装它。" >&2
        exit 1
    fi
done

cache_dir="${FOLDLIGHT_CACHE:-$project_root/local/brick-build}"
arm_package="$cache_dir/libsdl2-arm64.deb"
arm_root="$cache_dir/arm-root"
package_url="https://deb.debian.org/debian/pool/main/libs/libsdl2/libsdl2-2.0-0_2.0.14+dfsg2-3+deb11u1_arm64.deb"
package_sha256="8a8b0ef43a4d7825a23ea817e7dd656dde7fe3fe58e87d20c7fdfd4fc72f373c"
link_library="$arm_root/usr/lib/aarch64-linux-gnu/libSDL2-2.0.so.0.14.0"
output_dir="$project_root/dist/Brick/Apps/Foldlight"

mkdir -p "$cache_dir"
if [[ ! -f "$arm_package" ]] || [[ "$(sha256sum "$arm_package" | awk '{print $1}')" != "$package_sha256" ]]; then
    curl --fail --location --retry 2 --output "$arm_package" "$package_url"
fi
if [[ "$(sha256sum "$arm_package" | awk '{print $1}')" != "$package_sha256" ]]; then
    echo "SDL2 ARM64 软件包校验失败。" >&2
    exit 1
fi
if [[ ! -f "$link_library" ]]; then
    rm -rf "$arm_root"
    mkdir -p "$arm_root"
    dpkg-deb --extract "$arm_package" "$arm_root"
fi
if [[ ! -f "$link_library" ]]; then
    echo "SDL2 ARM64 链接库不存在。" >&2
    exit 1
fi

mapfile -t source_files < <(find "$project_root/src" -maxdepth 1 -name '*.cpp' -print | sort)
mkdir -p "$output_dir"
"$zig_command" c++ -target aarch64-linux-gnu.2.17 -std=c++17 -O2 -s \
    -I/usr/include/SDL2 "${source_files[@]}" "$link_library" \
    -Wl,--allow-shlib-undefined -o "$output_dir/foldlight"
cp -a platform/brick/. "$output_dir/"
cp -a assets levels LICENSE "$output_dir/"
chmod +x "$output_dir/foldlight" "$output_dir/launch.sh"
echo "已生成 $output_dir"
