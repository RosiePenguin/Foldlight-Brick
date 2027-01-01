<div align="center">

# Foldlight · 折光小岛

**推箱、折光、转动岛屿，点亮通往下一座小岛的门。**

一款面向电脑与 TrimUI Brick Pro 掌机的低多边形 3D 解谜游戏。

`C++17` · `SDL2` · `OpenGL / OpenGL ES 2.0` · `20 个关卡` · `4 套主题`

[玩法介绍](#游戏玩法) · [快速开始](#快速开始) · [操作指南](#操作指南) · [图形学与渲染](#图形学与渲染) · [掌机试玩](#掌机试玩与部署)

![Foldlight 四套主题的游戏实景，依次展示枫火神社、深海星宫、森谷风车和云上灯市](docs/chapters.png)

*Windows 版游戏截图，按左上、右上、左下、右下顺序为第 11、2、10、20 关。*

</div>

## 游戏玩法

控制戴红围巾的猫耳机器人，把箱子推到能让所有机关同时生效的位置。右上角出现 **GATE OPEN** 后，走进出口才算过关。第 1 关先按 **↑ → →**，可以看到上方箱子压住第一块封印。推错了随时撤销。

| 主题 | 代表玩法 |
| --- | --- |
| 枫火神社 | 压板、配色与光影封印。第 11、16 关让箱影覆盖月印，第 16 关的日印还要见光，印上都不能放箱子。 |
| 深海星宫 | 推开挡光箱，利用镜面和分束器点亮晶体。玻璃透光，角色和箱子无法穿过。 |
| 森谷风车 | 双格长箱只能沿箭头滑动。第 10 关有七根长箱、三块压板，要为角色留出绕行空间。 |
| 云上灯市 | 压开关接通折桥，站在岛外旋转地图模块，改变通道、激光方向和长箱轴向。 |

前 10 关专注机关。后 10 关增加巡逻守卫和随机金币，每关 3 点生命、8 枚金币，收集金币不影响通关。想看某关的操作步骤，可打开[全部 20 关与验证路线](docs/LEVELS.md)。

[系统设计与玩法说明](docs/DESIGN.md) · [原厂掌机安装](docs/BRICK.md) · [测试记录](docs/TESTS.md) · [分工与图形学演示](docs/PLAN.md)

## 快速开始

默认分支 `main` 已包含四种主题、20 关、光影封印和六关参考解。首次使用按下面的步骤从源码构建。已经克隆的组员先用 `git status -sb` 检查本地改动，保存后切到 `main` 并执行 `git pull --ff-only`，然后重新构建。

### Windows 10 / 11（PowerShell）

安装 Git 和 64 位 MinGW-w64，确保 `git --version` 与 `g++ --version` 可正常执行。构建脚本会自动下载并校验 SDL2 开发包。

```powershell
git clone https://github.com/RosiePenguin/Foldlight-Brick.git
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
git clone https://github.com/RosiePenguin/Foldlight-Brick.git
cd Foldlight-Brick
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
./build/foldlight
```

后续更新源码后执行 `cmake --build build -j 4` 即可。WSLg 遇到黑屏时，可在仓库根目录使用 `SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 ./build/foldlight` 启动。

## 操作指南

游戏采用离散网格移动。建议第一次从主菜单的 **CONTINUE** 或 **SELECT ISLAND** 进入。选关界面可以直接选择所有 20 关。

| 功能 | 键盘 | 掌机 / 手柄逻辑键 |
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

![第 16 关逐步回放，画面上方显示下一步的方向](docs/replay.png)

主菜单选 **REFERENCE SOLUTIONS**，可查看第 10、14、16、18、19、20 关的参考解。打开时停在起点，画面显示当前步数和下一步方向。用左右键逐步查看，或按 Enter（掌机 A）播放和暂停。演示只展示解谜路线，实玩时请根据巡逻守卫的位置停步等待。

电脑上按 F9 可回放当前尝试。有参考解的关卡在第一步前按 F9，可直接打开该关的演示。

| 回放操作 | 键盘 | 掌机 / 手柄逻辑键 |
| --- | --- | --- |
| 播放 / 暂停 | Enter / Space | A |
| 后退 / 前进一个操作 | ← / → | 十字键左右 |
| 微调回放进度 | ↑ / ↓ | 十字键上下 |
| 改变回放速度 | Q / E | L / R 肩键 |
| 切换环绕观察 | Tab | Y |
| 离开回放 | Esc / Z / F9 | Select / B |

## 图形学与渲染

项目用 C++17 自行实现网格规则、三维建模和渲染。SDL2 提供窗口、音频、输入与图形上下文。桌面 OpenGL 和掌机 OpenGL ES 2.0 共用场景和着色逻辑。桌面支持实时阴影与辉光，掌机使用较小的阴影贴图并默认关闭辉光。详见[系统设计](docs/DESIGN.md)。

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

**TrimUI Brick Pro（TG4040）原厂 1.1.2 已实测独立运行。** 已安装时从原厂「应用 → Foldlight」启动。首次安装后如果没有图标，请通过系统菜单正常重启一次。游戏内按 Select 回主菜单，选 QUIT 退出。

首次安装或更新请按 [USB 部署指南](docs/BRICK.md) 操作。用 Zig 构建 ARM64 程序，通过底部 USB-C 和 ADB 写入机身，无需 TF 卡或串流。查看[真机截图与验证记录](docs/TESTS.md)。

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

## 许可证

项目原创内容采用 [MIT License](LICENSE)。第三方依赖 SDL2 使用 [zlib 许可证](https://www.libsdl.org/license.php)，Windows 打包脚本附带对应许可文件。
