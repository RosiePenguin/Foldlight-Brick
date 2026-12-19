set -eu
case "${target:-}" in
    /mnt/UDISK/Apps/Foldlight|/mnt/SDCARD/Apps/Foldlight) ;;
    *) echo "Invalid Foldlight target." >&2; exit 2 ;;
esac
storage=${target%/Apps/Foldlight}
if [ "$(uname -m)" != aarch64 ] || [ ! -d /usr/trimui ]; then
    echo "Expected a stock ARM64 TrimUI device." >&2
    exit 1
fi
if ! grep -qs " $storage " /proc/mounts || [ ! -w "$storage" ]; then
    echo "$storage is not mounted or writable." >&2
    exit 1
fi
mkdir -p "$storage/Apps"
stage=$(mktemp -d "$storage/.foldlight.XXXXXX")
tar -xf - -C "$stage"
for item in foldlight launch.sh config.json icon.png assets/beacon.obj levels/index.txt; do
    test -s "$stage/$item" || { echo "Missing $item" >&2; exit 1; }
done
while IFS= read -r level || [ -n "$level" ]; do
    test -s "$stage/levels/$level" || { echo "Missing level $level" >&2; exit 1; }
done < "$stage/levels/index.txt"
chmod +x "$stage/foldlight" "$stage/launch.sh"
backup=""
if [ -e "$target" ]; then
    backup="$stage.previous"
    mv "$target" "$backup"
    echo "Previous installation: $backup"
fi
if ! mv "$stage" "$target"; then
    if [ -n "$backup" ]; then mv "$backup" "$target"; fi
    exit 1
fi
echo "Installed $target. Open Foldlight in Apps."
