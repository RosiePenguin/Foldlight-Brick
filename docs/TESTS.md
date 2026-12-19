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
xvfb-run -a ./build/foldlight --stage 3 --capture
xvfb-run -a ./build/foldlight --stage 4 --moves ULURURDDD --capture
python3 tools/preview.py
```

最后一条需要 Pillow，负责检查非纯色和拼合截图，重新生成应用图标。游戏本身不依赖 Python。命令行 moves 先执行全部动作，再显示最终状态。

## 掌机独立运行测试

串流使用电脑的 GPU，独立运行的帧率、输入和稳定性需在掌机启动 ARM64 程序后单独记录。

| 记录项 | 当前状态 |
| --- | --- |
| 型号、原厂版本、SD 资源版本、SDL 版本 | 待记录 |
| 冷启动、截图、退出和二次启动 | 待测 |
| 十字键、肩键、摇杆、ABXY、Start / Select | 待测 |
| 四关实机通关、折桥与门控撤销 | 待测 |
| 60 秒帧时间中位数、P95，最低可读字号 | 待测 |

## AI 协作留档

此次原型使用 AI 辅助完成需求拆分、C++ 实现、自动求解、构建与文档。测试中发现首关原先需要 32 步，打开中间通道后为 14 步。第二项问题是 WSL 隐藏窗口截图黑屏，已记录复现环境和替代路径。后续每次重要改动保存日期、问题、提示、采用和拒绝的建议、修改人、对应提交与复测证据。这份摘要供团队追踪，完整交互记录另随课程材料保存。
