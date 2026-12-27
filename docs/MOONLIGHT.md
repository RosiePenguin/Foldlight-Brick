# 用 TrimUI Brick Pro 串流玩 Foldlight

> 如果希望关掉电脑后继续玩，请按 [掌机独立运行指南](BRICK.md) 安装游戏。已安装的掌机直接打开「应用 → Foldlight」。

实测环境为原厂 1.1.2 的 TG4040、Windows 电脑、Sunshine 和掌机自带的 Moonlight。电脑运行 `Foldlight.exe`，掌机接收画面，实体按键通过 Sunshine 传给 Windows 的虚拟手柄。两边同时显示游戏是正常现象。串流时电脑需要保持开机、唤醒并连接掌机。

## 已配对，每次这样玩

1. 电脑打开 **移动热点**，确认 Sunshine 正在运行。掌机连接这个热点。
2. 在掌机进入 **应用 → Moonlight 串流 → Desktop**，看到电脑桌面后按几下十字键。初次使用或刚断线重连时，可用下文的 `joy.cpl` 检查手柄。
3. **保持 Desktop 串流，随后启动 Windows 版游戏。** 从下面两组命令中任选一组。游戏当前只在启动时查找手柄。
4. 点一下游戏窗口。如果显示主菜单，按 Enter 确认 `CONTINUE`，或通过 `SELECT ISLAND` 选择第一关。从第一关初始位置按 **→、←**，机器人应当走一格再退回来。按 **↑、→、→** 可把上方木箱推到机关上。
5. 按键盘 **Esc** 或手柄逻辑键 **Select**。若回到游戏主菜单，选 `QUIT` 再按 Enter 或 A。退出游戏后，在 Moonlight 中断开串流，保留配对即可。

### 在 Windows PowerShell 启动

假设 Windows 仓库在用户文档的 `New project\foldlight-brick` 下。其他组员按自己的克隆位置调整第一行。路径里有空格，保留引号。

```powershell
Set-Location -LiteralPath "$HOME\Documents\New project\foldlight-brick\dist\Windows\Foldlight"
.\Foldlight.exe
```

已经在游戏目录时，只执行第二行。该目录下应同时有 `SDL2.dll`、`levels` 和 `assets`，这样游戏能读到打包的关卡和模型。

### 在 Ubuntu / WSL 终端启动同一个 Windows 程序

将下方的 `你的Windows用户名` 和仓库位置改成电脑上的实际目录。WSL 中 Windows 的 C 盘通常挂在 `/mnt/c`。括号让游戏退出后终端回到原目录。

```bash
(cd "/mnt/c/Users/你的Windows用户名/Documents/New project/foldlight-brick/dist/Windows/Foldlight" && ./Foldlight.exe)
```

`./build/foldlight` 启动的是 Linux 版。在这台机器上，WSLg 能显示 Linux 游戏窗口，但 WSL 看不到 Sunshine 在 Windows 上创建的手柄。需要接收该手柄时，请运行带 `.exe` 的 Windows 版。

## 首次配置

### 1. 编译 Windows 版

按 [README 的 Windows 步骤](../README.md) 安装 Git 和 64 位 MinGW-w64，克隆源码。已有 Windows 仓库的组员直接在仓库根目录打开 PowerShell，运行以下命令。

```powershell
.\tools\build.ps1 -Target Windows
```

看到 `Ready in dist/Windows/Foldlight` 即可。源码、关卡或资源更新后，在 Windows 仓库重新编译。若在 WSL 和 Windows 各有一份仓库，先确认 Windows 那份也包含最新改动。

### 2. 电脑开热点，掌机连热点

1. Windows 打开「设置 → 网络和 Internet → 移动热点」，选择通过 Wi-Fi 共享。记下热点名称和密码。若掌机搜不到热点，可尝试 2.4 GHz。
2. 在掌机「设置 → Wi-Fi」选中上一步的电脑热点。掌机自己的「个人热点」保持关闭。确认 Windows 热点的已连接设备中出现掌机。
3. 在 Windows PowerShell 运行 `ipconfig`，查找移动热点对应的虚拟网卡，通常显示为「本地连接* 数字」。**Moonlight 要填的是电脑在该网卡上的 IPv4 地址。** 本次实测为 `192.168.137.1`。掌机「设备信息」里显示的是掌机自己的地址，不能填到这个位置。

### 3. 电脑安装 Sunshine，设置虚拟手柄

1. 在 [Sunshine 官方发布页](https://github.com/LizardByte/Sunshine/releases) 下载适合电脑的安装程序。普通 Intel / AMD 64 位 Windows 电脑选择 `Sunshine-Windows-AMD64-installer.msi`。
2. 安装并启动后，在这台电脑上打开 [Sunshine 本机管理页](https://localhost:47990)，首次使用时创建管理账号。确认 **Applications** 中有 **Desktop**。用 Desktop 试玩无需再单独添加游戏。
3. 在 **Troubleshooting → Virtual Input** 查看虚拟手柄驱动状态。已有可用驱动可跳过安装。本次使用 [ViGEmBus 官方发布版](https://github.com/nefarius/ViGEmBus/releases/latest) 模拟 Xbox 360 手柄。该驱动已停止维护，安装时按提示操作，若需重启请先保存工作，重启后重新打开热点。
4. 打开 [Configuration → Input](https://localhost:47990/config#gamepad_driver)。本次使用的 Sunshine 版本为 `2026.914.233613`，按下表设置，保存并应用更改。

| Sunshine 设置 | 本次配置 |
| --- | --- |
| Enable Gamepad Input | 勾选 |
| Windows Gamepad Drivers | ViGEmBus |
| Emulated Gamepad Type | X360 (Xbox 360) |

### 4. 在原厂 Moonlight 输入电脑 IP 并配对

1. 掌机打开「应用 → Moonlight 串流」。首次出现 IP 输入框时填写第 2 步查到的电脑 IPv4 地址，只填数字和点。
2. **如果自动尝试旧 IP，在配对页按 MENU，进入 Setting 后先别动方向键，直接短按 A（OPEN）。** 这台原厂机实测会打开 IP 输入界面。方向键只会在 Resolution、Frame Rate、Bitrate 的数字间移动。重新输入电脑 IP 并确认。
3. 掌机显示 PIN 后，在电脑打开 [Sunshine 的 PIN 页面](https://localhost:47990/pin)，输入这次的 PIN。将 **Device Name** 填为容易识别的名字，例如 `TrimUI-Brick-Pro`，点击 **Send**。只批准自己掌机发起的配对。
4. 看到应用列表后选 **Desktop**。可先沿用掌机的 720p、60 FPS、3 Mbps 设置，确认输入正常后再按网络情况调整。Desktop 会显示电脑桌面，演示前记得关掉私人窗口和通知。

### 5. 验证输入，再开游戏

在串流中按几下掌机方向键。在电脑按 **Win + R**，输入 `joy.cpl` 并回车，选中 Xbox 360 手柄，进入「属性 → 测试」。十字键方向或按键指示应随操作变化。关闭测试窗口，保持串流，按本文开头的命令启动 Windows 游戏。

终端出现包含 `Xbox 360 Controller` 的 `Device` 行，说明游戏枚举到了手柄。最后用第一关的机器人移动确认输入生效。完整按键表见 [README](../README.md)，ABXY 按 Xbox 逻辑键识别，可能与掌机印字位置有差异。

## 常见问题

| 现象 | 处理方法 |
| --- | --- |
| `Pair Failed` 或一直连接旧地址 | 检查 Windows 热点是否因省电关闭、掌机是否仍在已连接列表，以及 Sunshine 是否运行。重新核对电脑热点 IPv4，按 MENU 后直接按 A 改 IP。配对超时后重新发起并使用新 PIN |
| 画面正常，`joy.cpl` 没有手柄 | 保持 Desktop 串流并按键。若 Sunshine 日志出现 `No gamepad input is available` 或 ViGEmBus 未运行，回到第 3 步检查驱动和输入开关 |
| `joy.cpl` 有响应，游戏角色不动 | 确认打开的是 Windows 的 `Foldlight.exe`。先连接 Desktop，手柄出现后再重开游戏并点一下窗口。若方向键只旋转视角，按 Y 或 Tab 退出观察模式 |
| 从 Moonlight 直接点 Foldlight 后按键失效 | 应用可能比虚拟手柄先启动。退出游戏，改用 Desktop，先验证手柄再启动游戏 |
| 黑屏、卡顿或掉帧 | 确认电脑屏幕已唤醒，先在电脑本地检查画面。只有串流卡顿时，可尝试降至 30 FPS 或降低码率 |
| 找不到关卡或模型 | 在 Windows 仓库重新构建，进入包含 `Foldlight.exe`、`levels`、`assets` 的目录再启动 |

## 与掌机独立运行的区别

本流程无需 TF 卡、数据线或 SSH。它能验证实体按键和玩法，测到的画面由电脑 GPU 绘制。若需关掉电脑继续玩，或测量掌机 OpenGL ES 性能，请看 [ARM64 本地部署](BRICK.md) 和 [实机验证记录](TESTS.md)。
