# 原型验证记录

## 已做

| 环境 | 方法与结果 |
| --- | --- |
| Windows 64 位，GCC 10.3 | CMake 配置 GRAPHICS=OFF。CTest 的 puzzles 和 mesh 两组通过 |
| Windows，SDL2 2.30.11，Intel Arc | 从打包目录逐关运行完整参考解，四关分别在 14、10、14、19 步输出 won=1，并保存 BMP |
| Windows Sunshine + TG4040 原厂 1.1.2 Moonlight | [串流实测](MOONLIGHT.md)通过。掌机连接 Windows 热点，进入 Desktop。Windows 的 `joy.cpl` 能收到按键，随后启动的 `Foldlight.exe` 报告 `Xbox 360 Controller`，实测掌机可操控角色。同次测试中 WSL 的 Linux 版未检测到该手柄 |
| 从两个终端启动 Windows 版 | 用带空格路径的游戏副本验证。PowerShell 运行第一关 `--moves URR --capture`，WSL 从 C 盘运行同一份 Windows 程序的第二关 `--stage 2 --moves UUDDRU --capture`。两次均识别到 Xbox 360 手柄，分别走完 3 步和 6 步，生成 960 × 720 非纯色截图 |
| WSL Ubuntu 22.04，Mesa llvmpipe | Xvfb 下分别用 SDL 的 GLES 和桌面 OpenGL 上下文绘制，人工检查激光、轨道和已展开的桥。README 的第一关来自 Windows，其余为这组 Linux 截图 |
| ARM64 Linux | Zig 0.13.0 交叉链接。file 与 readelf 确认 AArch64、动态加载器 /lib/ld-linux-aarch64.so.1、所需 GLIBC_2.17 与 SDL2 动态库。启动脚本通过 sh -n，描述文件可解析 |

规则测试覆盖同压和松开、双格远端和侧推、门拦截、反斜镜、普通箱挡光、未接通桥、非法地图、搜索解回放、通关冻结、撤销和重置。几何测试校验六类基本体与自制晶体的三角形数量、OBJ 输出再输入后的每个角点。当前重点是规则和出图，未做全套手柄按键自动化及长期运行测试。

## 复现截图

在 Linux 安装 Xvfb、xauth 和 Mesa 后，从仓库根目录运行。WSL 默认虚拟 GPU 下有一次隐藏窗口产生纯黑图片，改为 X11 配合软件渲染后核对成功。看到保存成功的日志仍要检查图像内容。

```sh
export SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1
xvfb-run -a ./build/foldlight --capture
xvfb-run -a ./build/foldlight --es --stage 2 --moves UUDDRU --capture
xvfb-run -a ./build/foldlight --stage 8 --capture
xvfb-run -a ./build/foldlight --stage 4 --moves ULURURDDD --capture
python3 tools/preview.py
```

最后一条需要 Pillow，负责检查非纯色和拼合截图，重新生成应用图标。游戏本身不依赖 Python。命令行 moves 先执行全部动作，再显示最终状态。

## 掌机独立运行测试

[实测代码 a83d3b9](https://github.com/RosiePenguin/Foldlight-Brick/commit/a83d3b91b8a9fcb63ec0d1728f6c833c8ee57145) 来自 `feature/b-rendering`。在无 TF 卡的 TG4040 原厂 1.1.2 上，使用 [USB 安装流程](BRICK.md) 完成机身安装。下表只记录这次测试的结果。

| 检查项 | 结果 |
| --- | --- |
| 构建与传输 | Windows 上用 Zig 0.17.1 交叉编译 AArch64 程序，通过 ADB 部署到 `/mnt/UDISK/Apps/Foldlight`。电脑和掌机的可执行文件 SHA-256 一致，掌机关卡索引有 20 项 |
| 菜单与启动 | 首次安装后重新进入「应用」仍无图标。通过系统菜单正常重启一次后出现 Foldlight，按 A 可以启动并游玩 |
| 原生渲染 | 第一关在掌机生成 1024 × 768 截图。启动日志报告 OpenGL ES 3.2、PowerVR Rogue GE8300、512 阴影贴图，游戏使用 GLES 2.0 接口 |
| 输入 | SDL 识别为 `Xbox 360 Controller`，实测可操作游戏。尚未逐键核验 |
| 后续验证 | 全 20 关实机通关、存档恢复、重复启停、长时间稳定性和帧时间统计仍待测试 |

![TG4040 在机身上渲染的第一关枫火神社，角色、箱体与两块封印清晰可见](tg4040-stage01.png)

截图为掌机上运行 `./foldlight --brick --stage 1 --capture` 的输出。单帧截图用于确认渲染结果，帧率需单独测量。

### TG4040 机身按键复测

在原厂 1.1.2 的 TG4040 上，SDL 默认按 Xbox 位置分配四个面键。加载掌机包内的 `gamecontrollerdb.txt` 后，SDL 将 A、B、X、Y 分别绑定到按钮 1、0、3、2。对照加载前后的映射表，十字键、肩键、Start 和 Select 的绑定一致。重新打开游戏后，玩家实测确认 A/B 和 X/Y 均与界面提示相符。

## AI 协作留档

此次原型使用 AI 辅助完成需求拆分、C++ 实现、自动求解、构建与文档。测试中发现首关原先需要 32 步，打开中间通道后为 14 步。第二项问题是 WSL 隐藏窗口截图黑屏，已记录复现环境和替代路径。后续每次重要改动保存日期、问题、提示、采用和拒绝的建议、修改人、对应提交与复测证据。这份摘要供团队追踪，完整交互记录另随课程材料保存。
