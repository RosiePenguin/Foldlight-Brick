#!/usr/bin/env bash
set -Eeuo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
package_dir="${FOLDLIGHT_PACKAGE:-$project_root/dist/Brick/Apps/Foldlight}"
device_host="${1:-}"
device_root="${2:-/mnt/UDISK/Apps/Foldlight}"

if [[ -z "$device_host" ]]; then
    echo "用法：$0 root@掌机IP [远端应用目录]" >&2
    echo "示例：$0 root@192.168.1.42" >&2
    exit 2
fi
for command_name in ssh tar sha256sum; do
    if ! command -v "$command_name" >/dev/null 2>&1; then
        echo "找不到 $command_name，请先安装它。" >&2
        exit 1
    fi
done
for required_file in foldlight launch.sh config.json icon.png assets/beacon.obj levels/index.txt; do
    if [[ ! -e "$package_dir/$required_file" ]]; then
        echo "应用包缺少 $required_file。先运行 tools/build-brick.sh。" >&2
        exit 1
    fi
done

if ! ssh -o BatchMode=yes -o ConnectTimeout=8 "$device_host" 'test "$(uname -m)" = aarch64 && test -d /mnt/UDISK'; then
    echo "无法通过 SSH 验证 TG4040。请确认掌机已联网、已开启 SSH，并使用正确的 root@IP。" >&2
    exit 1
fi

timestamp="$(date +%Y%m%d-%H%M%S)"
stage="${device_root}.incoming"
backup="${device_root}.backup-${timestamp}"
remote_command="set -eu
rm -rf '$stage'
mkdir -p '$stage'
tar -xf - -C '$stage'
chmod +x '$stage/foldlight' '$stage/launch.sh'
if [ -e '$device_root' ]; then mv '$device_root' '$backup'; fi
mv '$stage' '$device_root'
rm -rf '$backup'"

tar -C "$package_dir" -cf - . | ssh -o ConnectTimeout=8 "$device_host" "$remote_command"
echo "已部署到 $device_host:$device_root"
echo "请回到原厂菜单刷新 Apps，选择 Foldlight 启动。"
