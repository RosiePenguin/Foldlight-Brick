# TrimUI Brick Pro 原厂接入

**盒子型号已确认为 TG4040。** 目标系统是原厂 Tina Linux，CPU 架构为 AArch64。没有 TF 卡时，优先尝试掌机可写的 UDISK 分区。公开的 TG4040 原生应用通常使用 /mnt/UDISK/Apps，由原厂 Apps 菜单启动。仓库不修改 eMMC 启动文件，不刷机，不覆盖系统库。

## 没有 TF 卡时的安装流程

### A. Wi-Fi + SSH

1. 掌机和电脑连接同一个 Wi-Fi。
2. 在掌机设置里打开 SSH、远程调试或 Developer 入口，并记录 IP。不同固件的名称可能不同。如果没有入口，不要猜测密码，使用下面的 USB 或 TF 卡路径。
3. 交叉编译建议在 Windows PowerShell 完成，Ubuntu / WSL 负责 SSH 传输。这样不会把 Windows 版 Zig 当成 Linux 可执行文件。

~~~bash
sudo apt update
sudo apt install -y openssh-client
~~~

4. 在 Windows PowerShell 仓库根目录生成 TG4040 应用。

~~~bash
.\tools\build.ps1 -Target Brick -Zig 'C:\tools\zig\zig.exe'
~~~

5. 用掌机 IP 发送到内部存储。第一次 SSH 连接时人工确认指纹。

~~~bash
./tools/deploy-brick.sh root@掌机IP
~~~

脚本会验证 aarch64 和 /mnt/UDISK，再把应用放入 /mnt/UDISK/Apps/Foldlight。IP 为 192.168.1.42 时运行 ./tools/deploy-brick.sh root@192.168.1.42。若你的固件只扫描另一个目录，可以显式指定远端路径。

~~~bash
./tools/deploy-brick.sh root@192.168.1.42 /mnt/SDCARD/Apps/Foldlight
~~~

6. 回到原厂菜单刷新 Apps，选择 Foldlight。日志位于应用目录的 launch.log。

### B. USB 调试或 ADB

部分 TG4040 固件可以在关闭 USB Storage 后，从底部 USB-C 数据口提供 ADB。电脑安装 Android Platform Tools，运行 adb devices，看到状态为 device 才能继续。我们还没有实测你们这台机器的 ADB，因此不能保证所有固件都支持。

若 adb shell uname -m 返回 aarch64，可将生成的 dist/Brick/Apps/Foldlight 复制到临时目录，再在设备上移动到 /mnt/UDISK/Apps/Foldlight。不要修改 /etc、/usr/trimui 或启动分区。

### C. 三种入口都没有

需要向助教或 TrimUI 支持获取官方传输入口，或者借用一张已准备好的 TF 卡完成首次安装。原厂菜单是否扫描 UDISK Apps 取决于固件版本。不要为了安装游戏刷写固件或拆机。

应用目录应包含以下文件。

~~~text
Apps/Foldlight/
  config.json    icon.png    launch.sh
  foldlight      LICENSE
  assets/beacon.obj
  levels/index.txt
  levels/01-ember.txt ... 04-fold.txt
~~~

部署脚本只替换 Foldlight 目录。回退时可以删除或改名 /mnt/UDISK/Apps/Foldlight。如果应用没有出现在菜单，先确认固件扫描范围，再查看 launch.log。

## ARM64 构建

Ubuntu / WSL 使用 tools/build-brick.sh。脚本下载并校验 ARM64 SDL2 链接库，使用 Zig 生成 TG4040 所需的 AArch64 ELF。Windows PowerShell 仍可使用 tools/build.ps1 -Target Brick。

~~~bash
./tools/build-brick.sh
~~~

输出在 dist/Brick/Apps/Foldlight。程序依赖掌机自己的 SDL2、EGL 和 GLES 驱动。Linux 主机也可以安装原生 Linux 版 Zig 后运行 tools/build-brick.sh，ZIG 环境变量需要指向 Linux 版 Zig。

~~~bash
ZIG=/opt/zig/zig ./tools/build-brick.sh
~~~

若助教提供设备匹配的 SDK，应优先使用对应 sysroot 交叉构建并记录版本。

## 按键校准

程序支持 SDL GameController、原始 Joystick、方向帽和前两条摇杆轴。可在程序旁放 gamecontrollerdb.txt 提供适配。若 SDL 只识别为 Joystick，可在应用目录放 buttons.txt，每行写原始按钮号和目标逻辑编号。

| 游戏操作 | 手柄预设 |
| --- | --- |
| 移动、推箱 | 十字键或左摇杆 |
| 撤销、重开 | B、X |
| 进入观察、截图 | Y、Start |
| 退出、选关 | Select、L/R |

## 第一轮排错

| 现象 | 检查方向 |
| --- | --- |
| 菜单没有图标且无日志 | 确认固件是否扫描 /mnt/UDISK/Apps，并确认文件没有多套一层目录 |
| SSH 无法连接 | 检查同一 Wi-Fi、SSH 开关、IP 和数据线。不要猜测凭据 |
| 文件存在却显示 not found | 检查 AArch64、/lib/ld-linux-aarch64.so.1 和动态库 |
| 找不到 libSDL2 | 核实设备实际库路径。脚本通过 LD_LIBRARY_PATH 优先使用系统库 |
| SDL 或 GL 上下文失败 | 查看 launch.log，记录 SDL、EGL 和 GLES 错误 |
| 按键不对 | 查看日志里的 Raw button，补充 buttons.txt |

**边界**　盒子照片确认本机型号为 TG4040。我们尚未在这台掌机上实测 SSH、菜单扫描范围和真实按键，所以第一次部署必须保留日志和回退路径。不要刷写固件或修改 eMMC 启动分区。
