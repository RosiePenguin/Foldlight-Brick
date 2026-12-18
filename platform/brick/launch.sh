#!/bin/sh
cd "$(dirname "$0")" || exit 1
exec > ./launch.log 2>&1
echo 'Foldlight | TG4040 stock test'
uname -sm
echo "Working directory: $PWD"
for entry in /lib/ld-linux-aarch64.so.1 /usr/lib/libSDL2* /usr/lib/libEGL* /usr/lib/libGLES* /usr/trimui/lib/libSDL2* /dev/input/js* /dev/input/event*; do
    if [ -e "$entry" ]; then echo "$entry"; fi
done
case "$(uname -m)" in
    aarch64|arm64) ;;
    *) echo 'This package needs ARM64 Linux.'; exit 1 ;;
esac
if [ ! -f ./foldlight ] || [ ! -f levels/index.txt ] || [ ! -f assets/beacon.obj ]; then
    echo 'Check the extracted Apps/Foldlight folder.'
    exit 1
fi
if [ ! -x ./foldlight ]; then chmod +x ./foldlight || exit 1; fi
export LD_LIBRARY_PATH="$PWD/lib:/usr/trimui/lib:/usr/lib:/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-mali}"
./foldlight --brick
result=$?
echo "Exit status: $result"
exit "$result"
