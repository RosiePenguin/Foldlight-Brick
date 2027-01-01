# 在 TrimUI Brick Pro 上玩 Foldlight

**已经装好游戏？** 在原厂主页打开「应用 → Foldlight」，按 **A** 启动。首次安装后若菜单里只有原来的应用，请通过系统菜单正常重启一次，再翻到应用列表最后一页。以后可以拔掉数据线、关闭电脑，直接在掌机上玩。

我们在 **TG4040、原厂固件 1.1.2、无 TF 卡** 的设备上实测了 [20 关画面版 a83d3b9](https://github.com/RosiePenguin/Foldlight-Brick/commit/a83d3b91b8a9fcb63ec0d1728f6c833c8ee57145)。游戏装在机身存储，由掌机 GPU 渲染。仅在想用电脑渲染、掌机控制时才需要 [Moonlight 串流](MOONLIGHT.md)。

## 开始和退出

| 看到的界面 | 开始游戏 | 退出到原厂系统 |
| --- | --- | --- |
| 有主菜单的 `feature/b-rendering` 实测版 | 上下选 `CONTINUE` 继续，或选 `SELECT ISLAND`，用十字键选关，按 A 确认 | 关卡内按 Select 回主菜单，选 `QUIT` 后按 A |
| 直接进入第一关的 `main` 版（`51603ba`） | 十字键开始移动，L / R 切换关卡 | 按 Select 退出 |

**试一下第一关。** 从初始位置依次按 **↑ → →**，上面的木箱会压住一块封印。再按 **B** 撤销一步，或按 **X** 重开。推好两个箱子后走进出口，按 **A** 进入下一关。

| 游戏内操作 | TG4040 机身按键 |
| --- | --- |
| 菜单确认、选关页返回 | A、B |
| 移动或推箱 | 十字键或左摇杆 |
| 撤销一步 | B |
| 重开本关，重新分布金币 | X |
| 旋转机关岛、通关后下一关 | A |
| 上一关、下一关 | L、R |
| 进入或退出观察模式 | Y |
| 在观察模式转动视角、缩放 | 十字键、L / R |
| 在观察模式调整光强、切换材质、切换纹理 | A、B、X |
| 保存当前画面 | Start |

按 Y 进入观察模式时，守卫暂停移动。再次按 Y 回到解谜模式。原厂系统将内置手柄识别为 Xbox 360 手柄，掌机包自带的 [gamecontrollerdb.txt](../platform/brick/gamecontrollerdb.txt) 让 SDL 按机身的 A、B、X、Y 印字识别按键。

## 在掌机看参考解

按 Select 回到主菜单，选 **REFERENCE SOLUTIONS**。用十字键上下选第 10、14、16、18、19 或 20 关，按 **A** 打开。画面停在起点，显示步数和下一步方向。按十字键**右**走一步、**左**退一步，按 **A** 播放或暂停，按 **B** 返回参考解列表。

演示隐藏守卫和金币。回到自己的关卡后，可以按同样的顺序解机关，并在巡逻守卫经过时停步等待。

## 第一次安装到机身

### 1. 准备电脑和源码

使用 Windows PowerShell。安装 [Git](https://git-scm.com/downloads/win)、[Zig](https://ziglang.org/download/) 和带 `dpkg-deb` 的 Ubuntu / WSL。首次构建需要联网下载并校验 SDL2 依赖。实测使用 Zig 0.17.1，脚本通过默认 WSL 发行版解包 ARM64 链接库。

要试玩实测分支的 20 关画面版，首次运行下面两行。已经有这份源码的组员直接进入对应仓库根目录，确认能看到 `tools` 文件夹。

```powershell
git clone --branch feature/b-rendering https://github.com/RosiePenguin/Foldlight-Brick.git Foldlight-Preview
Set-Location -LiteralPath .\Foldlight-Preview
```

```powershell
git log -1 --oneline
zig version
wsl.exe -- dpkg-deb --version
.\tools\build.ps1 -Target Brick -Zig zig
```

看到 `Ready in dist/Brick/Apps/Foldlight` 表示掌机包已生成。安装脚本会读取整个文件夹，包括 ARM64 程序、关卡、模型、图标和启动脚本。选用其他提交时请在相应源码目录重新构建。

### 2. 用底部 USB-C 连接

1. 下载 [Google SDK Platform-Tools 的 Windows 版](https://developer.android.com/tools/releases/platform-tools)，把解压出的 `platform-tools` 文件夹放到仓库的 `local` 目录，使 `local\platform-tools\adb.exe` 存在。系统已有可用的 ADB 时跳过下载和下面第一条命令。
2. 掌机开机，底部 USB 选 **数据模式**，退出「USB 读卡模式」。用能传数据的线接到底部 USB-C，保持亮屏，只连接这一台 USB 调试设备。如有调试授权提示，请核对电脑后确认。
3. 在同一个 PowerShell 窗口运行以下命令。第一行只对当前终端生效。

```powershell
$env:Path = "$((Resolve-Path -LiteralPath '.\local\platform-tools').Path);$env:Path"
adb.exe devices
adb.exe -d shell cat /etc/model
adb.exe -d shell uname -m
adb.exe -d shell df -h /mnt/UDISK
```

设备列表应有一行状态为 `device`，型号为 `TG4040`，架构为 `aarch64`，最后一条应能看到挂载的 `/mnt/UDISK`。只显示充电、没有 Windows 盘符也可能连接成功。无需打开 SSH、Wi-Fi 或移动热点，**不要选择「SD 格式化」**。

### 3. 安装并刷新应用菜单

退出正在运行的 Foldlight，再在仓库根目录执行以下命令。

```powershell
.\tools\deploy-brick.ps1 -Usb
```

看到 `Installed /mnt/UDISK/Apps/Foldlight` 表示文件已写入机身。先返回主页再进「应用」。**这台机器实测需要正常重启一次才出现图标。** 等安装结束、电量充足后再重启，进入「应用 → Foldlight」按 A。游戏启动后可脱离电脑使用。

### 4. 以后更新关卡或画面

在有跟踪分支且改动已保存的源码目录，用 `git pull --ff-only` 获取更新。若 `git status -sb` 显示 `HEAD (no branch)`，请先核对要构建的版本，或在新文件夹按第 1 步克隆指定分支。更新后重新构建掌机包，检查 ADB 连接，再执行第 3 步。普通游玩无需重复安装。

安装脚本会检查 ARM64 架构、原厂目录、分区挂载和可写性。若目标目录已有旧版，记下 `Previous installation` 后的备份路径。需要保留游戏内截图、按键配置或日志时，更新前请先另存。

## 遇到问题

| 现象 | 下一步 |
| --- | --- |
| 找不到 `adb.exe` | 检查解压层级，在新开的 PowerShell 窗口重新设置第 2 步的路径 |
| `adb.exe devices` 为空或显示 `offline` | 唤醒掌机，确认底部数据模式，退出读卡模式，换数据线或 USB 口 |
| 显示 `unauthorized` 或多台设备 | 在掌机上完成授权，断开其他 USB 调试设备 |
| 分区未挂载或不可写 | 停止安装，向助教核对系统和存储位置，不强行挂载 |
| 安装成功但没有图标 | 正常重启后翻到最后一页。仍无图标时，用下方命令检查目录、索引和文件层级 |
| 图标可见但黑屏、闪退 | 尝试启动一次，再看 `launch.log` 末尾的 SDL、OpenGL ES、手柄及退出信息 |
| A/B、X/Y 对调 | 确认 `gamecontrollerdb.txt` 和 `foldlight` 位于同一目录，完全退出游戏后重新打开。若仍异常，核对启动日志中 `Device` 行的手柄 GUID 和配置文件首列 |
| SDL 只识别到原始摇杆 | 在应用目录的 `buttons.txt` 中每行填原始按钮号和 SDL 逻辑编号 |

```powershell
adb.exe -d shell ls -l /mnt/UDISK/Apps/Foldlight
adb.exe -d shell cat /mnt/UDISK/Apps/Foldlight/levels/index.txt
adb.exe -d shell tail -n 30 /mnt/UDISK/Apps/Foldlight/launch.log
```

尚未从菜单启动过时，日志可能还未生成。实测索引有 20 个关卡文件，启动日志显示 PowerVR Rogue GE8300、512 阴影贴图和 Xbox 360 Controller。更多信息见 [真机验证记录](TESTS.md)。

## 其他安装方式

- **Linux 构建**　安装原生 Zig、SDL2 开发头文件、curl 和 dpkg-deb 后，在仓库根目录执行 `bash tools/build-brick.sh`，输出目录相同。
- **SSH**　有设备登录权限时，在同一可互访的网络下开启 SSH，核对主机指纹。PowerShell 执行 `.\tools\deploy-brick.ps1 root@192.168.1.42`，Linux 执行 `./tools/deploy-brick.sh root@192.168.1.42`。将示例地址改成掌机的当前 IP，使用设备管理员提供的账号和登录方式。
- **TF 卡**　已有原厂资源卡时，关机取卡，把生成的 `Foldlight` 文件夹复制到卡上已有的 `Apps` 目录，安全弹出后插回开机。通过部署脚本写卡时，PowerShell 追加 `-Storage SDCARD` 或给 Linux 脚本传第二个参数 `/mnt/SDCARD/Apps/Foldlight`。
