# TrimUI Brick Pro 原厂接入

只想用掌机按键试玩，可直接看 [Moonlight 串流指南](MOONLIGHT.md)。该流程已验证 Windows 版能接收掌机输入。下面介绍把 ARM64 版安装到掌机、脱离电脑运行的步骤。

目标是让 Foldlight 在 TG4040 上独立运行。当前已构建 ARM64 应用，原厂 1.1.2 上还需要实测机身分区、菜单扫描、画面和按键。单凭设备信息里的内存容量无法判断有多少可写空间。

## 先选传输方式

| 手边的条件 | 建议 |
| --- | --- |
| 有助教提供的 SSH 登录方式 | 用 Windows PowerShell 通过 Wi-Fi 安装 |
| 有 USB 数据线，设备支持并允许 ADB 调试 | 用底部 USB-C 数据模式，通过 ADB 安装 |
| 有课程提供的原厂 TF 卡和读卡器 | 关机取卡，将 `dist/Brick/Apps/Foldlight` 整个文件夹复制到卡上已有的 `Apps` 目录，安全弹出后插回并开机 |
| 无卡、无数据线、无 SSH 登录方式 | 先用 [Moonlight](MOONLIGHT.md) 试玩。独立运行需向助教确认安装入口或借数据线 |

个人热点页面的密码只用于连接 Wi-Fi。Moonlight 串流由电脑渲染，掌机收画面并传回按键，无法验证本机 GLES 性能。USB 读卡模式与 ADB 调试是两个不同的功能。没有 TF 卡时，不能假定读卡模式开放了机身分区。无需格式化、刷机或修改系统启动文件。

借机时可问助教「我们使用 TG4040 原厂 1.1.2，没有 TF 卡。请问课程提供哪种开发者登录或 USB 调试方式？原厂应用菜单能从机身的哪个目录启动自编译程序？」

## 生成掌机包

在 Windows PowerShell 进入仓库。如果源码在 WSL，按实际发行版和用户目录调整第一行。第二行只需在首次构建或源码更新时执行，已经看到 `Ready in dist/Brick/Apps/Foldlight` 可以跳过。

~~~powershell
Set-Location -LiteralPath '\\wsl$\Ubuntu-22.04\root\Foldlight-Brick'
.\tools\build.ps1 -Target Brick -Zig zig
~~~

## Wi-Fi 与 SSH

1. 掌机连到电脑的移动热点，或两台设备接入允许设备互访的局域网。保持亮屏，开启掌机「设置 → 开发者 → SSH」，从「设备信息 → Wi-Fi」读取当前 IP。休眠重连后 IP 可能变化。
2. 在 Windows PowerShell 里操作。Windows 热点下，WSL 的网络有时无法直达掌机。下面假设助教提供的登录用户是 `root`。

~~~powershell
$ip = Read-Host 'Brick IP'
.\tools\deploy-brick.ps1 "root@$ip"
~~~

3. 首次连接先核对主机指纹。出现密码提示表示已连接 SSH，仍需认证。在本机输入设备的 SSH 密码，输入时没有回显。没有登录方式时按 `Ctrl+C` 退出，不要尝试热点、GitHub 或 Ubuntu 的密码。用完可关掉 SSH 和热点。

Linux 主机能直接连接掌机时，也可执行 `./tools/deploy-brick.sh root@192.168.1.42`，IP 换成当前值。需要 OpenSSH 客户端和 tar。

## USB 数据线与 ADB

1. 在 Windows 安装 [Android SDK Platform-Tools](https://developer.android.com/tools/releases/platform-tools)。若解压在下载目录，可在当前 PowerShell 运行 `$env:Path = "$HOME\Downloads\platform-tools;$env:Path"`。按实际解压位置调整。
2. 用能传数据的线连接底部 USB-C，选择「数据模式」，退出「USB 读卡模式」。若有 USB 调试选项，按课程授权开启，并在掌机上确认自己的电脑。
3. 在仓库根目录运行 `adb devices`。只连接这一台 USB 调试设备。只有状态为 `device` 时才执行部署。列表为空时检查线材、端口和固件支持，显示 `unauthorized` 时先完成设备授权，显示 `offline` 时重新连接。

~~~powershell
.\tools\deploy-brick.ps1 -Usb
~~~

这条命令不使用 SSH。脚本检查设备状态、ARM64 架构和原厂目录，通过 ADB 发送临时包，再调用与 SSH 相同的安装脚本。具体固件是否支持此功能需要实机验证。

## 安装后检查

两种脚本默认尝试 `/mnt/UDISK/Apps/Foldlight`。只在确认目录对应的分区已挂载且可写后才解包，检查关卡和程序后再替换应用。若已有旧版，记下输出的 `Previous installation` 路径，可在退出游戏后用备份恢复。仅在装有 TF 卡时才选择 PowerShell 的 `-Storage SDCARD` 或给 Linux 脚本传第二个参数 `/mnt/SDCARD/Apps/Foldlight`。

看到 `Installed` 表示文件已放好。重新进入「应用」查找 Foldlight，启动第一关后测试移动、撤销和退出。若无图标，先确认原厂菜单是否扫描这个目录。启动后黑屏或闪退，再按所用方式查看 `launch.log`。

~~~powershell
ssh "root@$ip" 'cat /mnt/UDISK/Apps/Foldlight/launch.log'
~~~

~~~powershell
adb -d shell cat /mnt/UDISK/Apps/Foldlight/launch.log
~~~

应用目录应包含以下文件。

~~~text
Apps/Foldlight/
  config.json    icon.png    launch.sh
  foldlight      LICENSE
  assets/beacon.obj
  levels/index.txt
  levels/01-ember.txt ... 04-fold.txt
~~~

## Linux 下的 ARM64 构建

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
| SSH 连接超时 | 唤醒掌机，确认当前 IP、热点和 SSH 开关 |
| SSH 出现密码提示 | 网络已通，需要设备提供的登录方式 |
| UDISK 未挂载或不可写 | 停止安装，向助教确认原厂目录。不要强行挂载 |
| 文件存在却显示 not found | 检查 AArch64、/lib/ld-linux-aarch64.so.1 和动态库 |
| 找不到 libSDL2 | 核实设备实际库路径。脚本通过 LD_LIBRARY_PATH 优先使用系统库 |
| SDL 或 GL 上下文失败 | 查看 launch.log，记录 SDL、EGL 和 GLES 错误 |
| 按键不对 | 查看日志里的 Raw button，补充 buttons.txt |

已在 TG4040 原厂 1.1.2 上确认 Windows 移动热点能连接至 SSH 认证提示。暂未完成真机登录与应用启动。
