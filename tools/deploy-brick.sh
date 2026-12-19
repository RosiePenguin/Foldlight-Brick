#!/usr/bin/env bash
set -Eeuo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
package_dir="${FOLDLIGHT_PACKAGE:-$project_root/dist/Brick/Apps/Foldlight}"
device_host="${1:-}"
device_root="${2:-/mnt/UDISK/Apps/Foldlight}"

if [[ -z "$device_host" || "$device_host" == -* || $# -gt 2 ]]; then
    echo "用法：$0 root@掌机IP [远端应用目录]" >&2
    echo "示例：$0 root@192.168.1.42" >&2
    exit 2
fi
case "$device_root" in
    /mnt/UDISK/Apps/Foldlight|/mnt/SDCARD/Apps/Foldlight) ;;
    *) echo "目标必须是机身或存储卡的 Apps/Foldlight 目录。" >&2; exit 2 ;;
esac
for command_name in ssh tar; do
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

remote_command=$(cat "$project_root/tools/install-brick.sh")

tar -C "$package_dir" -cf - . | ssh -T -o ConnectTimeout=8 "$device_host" "target='$device_root'
$remote_command"
