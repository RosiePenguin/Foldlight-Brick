<div align="center">

# Foldlight · 折光小岛

**推箱、折光、转动岛屿，点亮通往下一座小岛的门。**

一款面向电脑与 TrimUI Brick Pro 掌机的低多边形 3D 解谜游戏。

`C++17` · `SDL2` · `OpenGL / OpenGL ES 2.0` · `20 个关卡` · `4 套主题`

[玩法介绍](#游戏玩法) · [快速开始](#快速开始) · [操作指南](#操作指南) · [图形学与渲染](#图形学与渲染) · [掌机试玩](#掌机试玩与部署)

![Foldlight 四套主题的游戏实景，依次展示红枫神社、深海星宫、森谷风车和云上灯市](docs/chapters.png)

*当前版本实际运行截图，分别取自第 1、2、8、20 关。*

</div>

## 游戏玩法

玩家操控一台戴围巾的猫耳机器人，在浮空岛屿上寻找出口。每张地图都有自己的机关组合，需要推动箱体、改变光路或调整地形，使所有封印同时生效，再走进开启的门。走错一步可以撤销，也可以随时重开关卡。

- **压力与配对** — 将木箱推至压板，颜色配对关要求对应箱体到达同色封印。
- **光影封印** — 枫火神社第 11、16 关中，箱影固定向地图右侧延伸一格。让箱影盖住月印，日印则要避开箱影。两种印上都不能放箱子。封印生效时外圈变成青色，右上角的 `MOON` 或 `SUN` 同步更新。
- **光路解谜** — 推动斜镜、旋转镜和分束器，让激光抵达接收晶体。玻璃墙允许光线通过，会阻挡角色和箱体。
- **华容道式滑动** — 双格长箱只能沿箭头所示的轴向移动。多根长箱互相挡住路径，需要提前安排推箱顺序并为角色保留退路。
- **折桥与旋转岛屿** — 机关连接断开的道路，按键可以将特定岛屿旋转 90°，改变地形和光路的连接关系。
- **实时巡逻守卫** — 后半程的守卫沿各自路线来回移动，接触角色会扣除生命。角色每关有 3 点生命，耗尽后需要重试。利用箱体挡路、观察巡逻节奏可以安全通过。
- **金币收集** — 第 11–20 关随机生成金币，可在解谜和躲避守卫的同时收集，每关最多 8 枚。

屏幕右上角显示步数和封印进度。所有封印点亮后显示 `GATE OPEN`，此时进入出口才算通关。

## 四座岛屿

| 主题 | 画面特色 |
| --- | --- |
| 🏮 **枫火神社 · Maple Shrine** | 红枫、鸟居、暖色灯笼和飘落的树叶 |
| 💎 **深海星宫 · Tidal Orrery** | 蓝紫色晶体、发光水母、珊瑚与光学星环 |
| 🌿 **森谷风车 · Clover Mill** | 松林、草地、旋转风车、花朵和木质滑车 |
| 🌙 **云上灯市 · Lantern Sky** | 晚霞、浮空楼阁、云海和发光灯笼 |

20 个关卡交替使用四套主题。前 10 关集中于机关解谜，第 8、10 关分别包含 5 根、7 根互锁长箱。第 11 关开始加入守卫和金币，第 20 关综合考验旋转岛、光路与长箱操作。

<details>
<summary>查看完整 20 关列表</summary>

| 纯解谜（第 1–10 关） | 巡逻挑战（第 11–20 关） |
| --- | --- |
| 01 · Ember Vault | 11 · Ember Corners |
| 02 · Prism Wells | 12 · Prism Pair |
| 03 · Pair Depot | 13 · Paper Circuit |
| 04 · Paper Tide | 14 · Spectrum Workshop |
| 05 · Split Spectrum | 15 · Foldlight Core |
| 06 · Folded Beacon | 16 · Chromatic Twins |
| 07 · Turning Prism | 17 · Bridge Foundry |
| 08 · Jade Foundry | 18 · Prism Causeway |
| 09 · Glass Prism Maze | 19 · Folded Foundry |
| 10 · Jade Trio | 20 · Foldlight Omega |

</details>

## 快速开始

当前 20 关整合版本位于 `feature/b-rendering` 分支。首次获取源码时可直接克隆该分支，已有仓库则在对应分支上执行 `git pull --ff-only` 更新。

### Windows 10 / 11（PowerShell）

安装 Git 和 64 位 MinGW-w64，确保 `git --version` 与 `g++ --version` 可正常执行。构建脚本会自动下载并校验 SDL2 开发包。

```powershell
git clone --branch feature/b-rendering https://github.com/RosiePenguin/Foldlight-Brick.git
Set-Location Foldlight-Brick
.\tools\build.ps1 -Target Windows
Set-Location -LiteralPath '.\dist\Windows\Foldlight'
.\Foldlight.exe
```

如已克隆仓库，在仓库根目录执行后三条命令即可重新构建并启动。Windows 程序及关卡资源位于 `dist/Windows/Foldlight/`。

### Ubuntu / WSL 2

使用带图形桌面的 Ubuntu 或支持 WSLg 的 WSL 2。

```bash
sudo apt update
sudo apt install -y git build-essential cmake libsdl2-dev
git clone --branch feature/b-rendering https://github.com/RosiePenguin/Foldlight-Brick.git
cd Foldlight-Brick
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
./build/foldlight
```

后续更新源码后执行 `cmake --build build -j 4` 即可。WSLg 遇到黑屏时，可在仓库根目录使用 `SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 ./build/foldlight` 启动。

## 操作指南

游戏采用离散网格移动。建议第一次从主菜单的 **CONTINUE** 或 **SELECT ISLAND** 进入。选关界面可以直接选择所有 20 关。

| 功能 | 键盘 | 手柄默认键位 |
| --- | --- | --- |
| 移动 / 推箱 | 方向键或 WASD | 十字键 / 左摇杆 |
| 撤销一步 | Z / Backspace | B |
| 重开当前关 | R | X |
| 旋转岛屿（特定关卡） | F / Enter | A |
| 通关后前往下一关 | Enter | A |
| 切换关卡 | Q / E，或数字 1–9 | L / R 肩键 |
| 进入 / 退出观察模式 | Tab | Y |
| 进入本次操作回放 | F9 | — |
| 保存当前帧截图 | F12 | Start |
| 返回主菜单 | Esc | Select |

游戏自动保存通关记录。纯解谜关可继续上次的移动进度，守卫与金币关从本关起点重新开始。守卫造成的生命损失和已收集金币不会随一次推箱撤销而恢复。

### 回放与现场演示

主菜单选 **REFERENCE SOLUTIONS**，可查看第 10、14、16、18、19、20 关的参考解。打开时停在起点，画面显示当前步数和下一步方向。用左右键逐步查看，或按 Enter（掌机 A）播放和暂停。演示只展示解谜路线，实玩时请根据巡逻守卫的位置停步等待。

电脑上按 F9 可回放当前尝试。有参考解的关卡在第一步前按 F9，可直接打开该关的演示。

| 回放操作 | 键盘 | 手柄默认键位 |
| --- | --- | --- |
| 播放 / 暂停 | Enter / Space | A |
| 后退 / 前进一个操作 | ← / → | 十字键左右 |
| 微调回放进度 | ↑ / ↓ | 十字键上下 |
| 改变回放速度 | Q / E | L / R 肩键 |
| 切换环绕观察 | Tab | Y |
| 返回菜单 | Esc / Z / F9 | Select / B |

## 图形学与渲染

项目使用 C++17 自行实现网格规则、三维建模和渲染流程，SDL2 提供窗口、音频、输入与 GL 上下文。桌面使用 OpenGL 接口，掌机适配 OpenGL ES 2.0。

- **参数化建模** — 基础几何体、晶体切面、机器人、机关和主题装饰由三角网格构建，支持 OBJ 导入与导出。
- **几何变换** — 角色随方向转身，箱体移动、门控、折桥及旋转岛采用插值动画。岛屿旋转同时更新图形场景和规则状态。
- **材质与光照** — 程序纹理、材质预设、可调位置与强度的点光源、Blinn–Phong 高光和分档着色等效果。
- **实时阴影** — 单方向阴影贴图与 PCF 过滤。桌面贴图分辨率为 1024，GLES 为 512。
- **辉光与场景效果** — 发光的激光和晶体通过离屏缓冲及模糊合成产生辉光。四个主题拥有各自的动态地标、背景与粒子效果。

### 观察模式（LAB）

按 `Tab` 进入观察模式，可以直接调整同一画面的渲染参数，并使用 F12 保存前后对比截图。

| 操作 | 按键 |
| --- | --- |
| 环绕、俯仰相机 | 方向键 |
| 平移相机 | WASD |
| 缩放、恢复视角 | Q / E，F |
| 移动光源、调整强度 | J / L，- / = |
| 切换光色、材质、纹理与箱色 | K，M，T，C |
| 切换阴影、辉光 | H，B |
| 法线可视化、线框 | N，V |
| 进入 / 退出晶体展台 | G |
| 调整晶体边数 | X |
| 晶体升降、旋转、缩放 | U / Y，逗号 / 句号，[ / ] |
| 导出 / 导入 `beacon-export.obj` | O / I |

掌机的观察模式也支持十字键环绕和肩键缩放。完整实验按键建议在电脑端使用。

## 掌机试玩与部署

**TrimUI Brick Pro（TG4040）原厂 1.1.2 已实测独立运行。** 通过 USB 把 20 关版本装进机身后，可以直接用掌机游玩，无需 TF 卡或电脑串流。掌机模式默认关闭辉光。

1. 在原厂主页选择「应用 → Foldlight」，按 **A**。首次安装后若无图标，请用系统菜单正常重启一次。
2. 选 **CONTINUE** 继续，或选 **SELECT ISLAND** 后用十字键选关，按 **A** 确认。第一关按 **↑ → →** 可将上方木箱推到封印上。
3. 退出时按 **Select** 回到游戏主菜单，选 **QUIT**，按 **A** 返回原厂系统。

首次安装、更新或排错请看 [USB 安装与按键指南](docs/BRICK.md)。掌机使用底部 USB-C 数据模式连接，电脑用 Zig 构建，在 PowerShell 里通过 ADB 部署。详见 [真机截图与测试记录](docs/TESTS.md)。

如需电脑渲染、掌机控制，请看 [Moonlight 串流指南](docs/MOONLIGHT.md)。先在掌机进入 **Desktop** 并按几下十字键，等 Windows 识别手柄后启动 Windows 版 Foldlight。

## 开发与验证

无需安装 SDL2 也可以运行规则和网格测试。

```bash
cmake -S . -B build-test -DGRAPHICS=OFF
cmake --build build-test
ctest --test-dir build-test --output-on-failure
```

Windows MinGW 首次配置时为 CMake 加上 `-G "MinGW Makefiles"`。测试覆盖关卡可解性和回放、门锁状态、折光规则、长箱碰撞、旋转岛、巡逻守卫、金币及模型 OBJ 往返。

图形演示与性能测量可以直接通过命令行启动。以下示例在 Windows 打包目录内执行，Linux 使用相应的 `./build/foldlight` 可执行文件。

```powershell
# 跳到第 10 关
.\Foldlight.exe --stage 10

# 展示棱镜井点亮接收器的状态并保存 BMP
.\Foldlight.exe --stage 2 --moves UUDDRU --capture

# 直接进入晶体展台
.\Foldlight.exe --studio

# 测量第 20 关 180 帧的绘制时间
.\Foldlight.exe --stage 20 --benchmark 180
```

还可用 `--es` 请求 OpenGL ES 2.0 上下文，通过 `--no-shadows`、`--no-bloom`、`--normals` 和 `--wire` 进行同机位效果对照。仓库提供 [截图对照脚本](tools/render_check.py)，需安装 Python 与 Pillow。

## 项目结构

| 路径 | 内容 |
| --- | --- |
| [levels/](levels) | 文本关卡及关卡顺序索引 |
| [src/game.cpp](src/game.cpp) | 网格规则、机关、光路、岛屿、巡逻与金币 |
| [src/mesh.cpp](src/mesh.cpp) | 几何网格和 OBJ 导入导出 |
| [src/render.cpp](src/render.cpp) · [src/shaders.hpp](src/shaders.hpp) | GL 渲染、相机、材质、阴影与后处理 |
| [src/scene.cpp](src/scene.cpp) · [src/landscape.hpp](src/landscape.hpp) | 四套主题场景、角色模型及动画 |
| [src/main.cpp](src/main.cpp) · [src/hud.cpp](src/hud.cpp) · [src/session.hpp](src/session.hpp) | 输入、主菜单、回放、存档与音效 |
| [tests/](tests) | 自动求解与图形网格测试 |
| [platform/brick/](platform/brick) · [tools/](tools) | 掌机启动文件、构建部署和截图工具 |

更多文档见 [关卡设计与参考解](docs/LEVELS.md)、[系统设计](docs/DESIGN.md)、[团队分工及答辩安排](docs/PLAN.md) 和 [验证记录](docs/TESTS.md)。

## 许可证

项目原创内容采用 [MIT License](LICENSE)。第三方依赖 SDL2 使用 [zlib 许可证](https://www.libsdl.org/license.php)，Windows 打包脚本附带对应许可文件。
