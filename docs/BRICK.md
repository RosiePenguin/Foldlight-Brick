# TrimUI Brick Pro 原厂接入

**目标设备为 TG4040，原厂 Linux，AArch64。** 机背或系统信息应确认型号。普通 Brick 和 Brick Pro U 的平台不同。当前已有原厂 Apps 目录结构、启动脚本和 ARM64 可执行文件。能否进入菜单、创建 GLES 上下文、正确映射按键以及实际帧率仍需上机确认。

## 先做一次可撤回的试机

1. 关机取出 SD 卡，备份原有内容，确认根目录有 Apps。保留原有系统。试玩包不含刷机文件，也不需要 PortMaster。
2. 在电脑上先解压 Brick 测试包。把解压出来的 `Apps/Foldlight` 文件夹复制进卡上原有的 `Apps`。避免多一层目录。如果已有同名文件夹，先给旧版本改名备份。
3. 安全弹出，开机，在应用列表找 Foldlight。首次只验证进图、方向键、撤销、重开和退出。再跑一遍棱镜井与折桥。无响应时优先使用系统提供的退出方式。
4. 关机取卡，检查游戏目录内的 `launch.log`。脚本记录系统架构、库路径、输入设备、GL 渲染器和退出值。每次启动都会覆盖日志，保留诊断副本。回退时只移走自己复制的 Foldlight 文件夹即可。

```text
Apps/Foldlight/
  config.json    icon.png     launch.sh
  foldlight      LICENSE
  assets/beacon.obj
  levels/index.txt
  levels/01-ember.txt ... 04-fold.txt
```

## Windows 交叉编译

需要 PowerShell、tar、带 dpkg-deb 的 WSL 和 Zig 0.13.0。可以从 [Zig 官方](https://ziglang.org/download/) 获取编译器。把 Zig 加入 PATH，或传入绝对路径。

```powershell
.\tools\build.ps1 -Target Brick -Zig 'C:\tools\zig\zig.exe'
```

输出在 `dist/Brick/Apps/Foldlight`。工具从 [SDL 官方](https://www.libsdl.org/release/) 下载含跨平台公开头文件的开发包，从 [Debian](https://deb.debian.org/debian/pool/main/libs/libsdl2/) 取得 ARM64 SDL2 2.0.14 的链接库，校验 SHA-256。ARM 目标只使用头文件和 ARM64 链接库，运行依赖掌机自己的 SDL2、EGL 和 GLES 驱动。编译时指定 glibc 2.17 目标。若助教提供了设备匹配的 SDK，应优先使用对应 sysroot 交叉构建并记录版本。

## 按键校准

已识别控制器走 SDL GameController，可在程序旁放 `gamecontrollerdb.txt` 提供适配。若 SDL 只识别为 Joystick，程序读取方向帽或前两轴，同时将原始按钮号写到日志。此时可在同目录新建纯文本 `buttons.txt`，每行是原始编号和目标 SDL 逻辑编号，中间一个空格。

| SDL 逻辑编号 | 0 | 1 | 2 | 3 | 4 | 6 | 9 | 10 | 11 | 12 | 13 | 14 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 游戏操作 | 确认 | 撤销 | 重开 | 观察 | 退出 | 截图 | 前关 | 后关 | 上 | 下 | 左 | 右 |

例如日志显示按下想用于撤销的键得到 Raw button 7，就写入 `7 1`。这是示例，未测得本机键值。观察模式可用方向键环绕、肩键缩放、A 调亮度、B 改箱色、X 改纹理、Y 返回。设备如果仅发出键盘事件，使用 [main.cpp](../src/main.cpp) 的键盘分支并按实测补映射。

## 第一轮排错

| 现象 | 检查方向 |
| --- | --- |
| 菜单没有图标且无日志 | 检查是否多套了一层 Apps，和本机可启动应用对照 config.json 的键名、路径、图标格式，确认 launch.sh 为 LF 换行 |
| 日志出现 Permission denied | 查 SD 卡挂载方式和脚本执行权限。按原厂应用的方式启动，避免改系统挂载参数 |
| 文件存在却显示 not found | 检查 ARM64 及动态加载器 /lib/ld-linux-aarch64.so.1。目标不同就切换到匹配 SDK |
| 找不到 libSDL2-2.0.so.0 | 核实设备上的实际文件名和 ABI，联系助教取得兼容库。脚本支持应用内 lib 目录，避免覆盖系统库 |
| SDL 视频驱动或 GL 上下文失败 | 记录错误原文，对照同一台机器上能运行的原厂应用的 SDL 和 EGL 环境。检查是否需设备专用 SDL 构建 |
| 画面正常但操作不对 | 对照输入日志和前述两种映射途径，先验证退出，再测试全关 |

**依据与边界**　[官方 TG4040 卡资源](https://github.com/trimui/assets_brickpro) 和 [官方固件说明](https://github.com/trimui/firmware_brickpro) 可核实型号。[原厂应用示例](https://github.com/vhu231/trimui-brick-chrome) 记录了 Tina Linux、AArch64 和 Apps 路径，[另一原厂项目](https://github.com/Bigfjsh/SafeOff) 也标明 ARM64。这里的启动配置按公开结构拟定，未取得本组掌机固件和卡内应用实样，不能保证与具体版本完全兼容。
