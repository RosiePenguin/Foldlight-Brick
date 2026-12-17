# Foldlight · 折光小岛

一款面向 TrimUI Brick Pro 原厂系统和电脑的三维推箱子游戏。小机器人用木箱压住封印、把激光折向晶体、沿轨道挪开长箱，最后把折起来的桥面拼回去。

![四个真实游戏画面，分别展示双箱、激光、轨道与折桥](docs/chapters.png)

**当前是可试玩的早期版本。** 每个主题一关，均能通关、撤销和重开。C++17 自写规则、几何、着色器和动画，SDL2 处理窗口、输入和图形上下文。桌面使用 OpenGL，掌机使用 OpenGL ES 2.0 接口。ARM64 已完成交叉编译，仍需在 TG4040 原厂机上验证。

[四关字符图与玩法](docs/LEVELS.md) · [系统设计](docs/DESIGN.md) · [原厂掌机接入](docs/BRICK.md) · [三人分工与演示](docs/PLAN.md) · [验证记录](docs/TESTS.md)

## 先玩一关

Windows 试玩包解压后，在 Foldlight 文件夹内双击 `Foldlight.exe`。保留同目录的 SDL2.dll、assets 和 levels。仓库提供源码，直接下载 GitHub 的源码压缩包需要先编译。

第一关用方向键按 **↑ → →**，上方木箱压住第一个封印。右上角变为 `LOCK 1/2`。去下方推第二个箱子，门变绿以后走进去。推错一步用 Z 撤销。

| 功能 | Windows / Linux | 手柄预设 |
| --- | --- | --- |
| 每按一次移动或推一格 | 方向键或 WASD | 十字键或左摇杆 |
| 撤销、重开 | Z、R | B、X |
| 通关后前往下一关 | Enter | A |
| 选关 | 1–4 或 Q / E | L / R 肩键 |
| 进入或退出观察模式 | Tab | Y |
| 保存当前帧、退出 | F12、Esc | Start、Select |

掌机按键是 SDL 逻辑键，实际键位需现场校准。观察模式下方向键旋转视角，WASD 平移，Q / E 缩放，F 恢复全景。J / L 改变点光源横向位置，减号和等号调整强度，T 切换地板纹理，M 切换箱子颜色。按 O 导出机器人头顶的晶体为 `beacon-export.obj`，I 读回。截图写在当前目录。Tab 返回游戏并复位观察参数。

## 从源码开始

### Windows 10 / 11

安装 64 位 MinGW-w64 的 g++，保证 `g++ --version` 可用。项目使用 PowerShell 和系统自带 tar，首次构建会下载并校验 SDL2 开发包。

```powershell
git clone https://github.com/RosiePenguin/Foldlight-Brick.git
Set-Location Foldlight-Brick
.\tools\build.ps1 -Target Windows
.\dist\Windows\Foldlight\Foldlight.exe
```

如脚本被本机策略限制，可在仓库根目录使用下方 CMake 方式，并指定 SDL2 的 CMake 配置路径。手动编译时使用与编译器位数匹配的 SDL2。

### Ubuntu / WSL 图形环境

```sh
sudo apt install build-essential cmake libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/foldlight
```

在 WSLg 上，游戏默认使用 Mesa 软件渲染，有 X11 显示时优先使用 X11。这能绕过部分显卡驱动下的黑屏。可通过 `LIBGL_ALWAYS_SOFTWARE=0` 手动使用硬件加速。

可用 `./build/foldlight --es --stage 2 --moves UUDDRU --capture` 以 GLES 接口验证激光反射并写出 `preview-2.bmp`。WSL 无窗口截图遇黑屏时，使用 [验证记录](docs/TESTS.md) 中的 Xvfb 命令。常规运行需在仓库根目录或含资源的构建目录启动。

### 只测试逻辑和模型

无需安装 SDL2。Windows 使用 MinGW 时给第一条命令加上 `-G "MinGW Makefiles"`。

```sh
cmake -S . -B build-test -DGRAPHICS=OFF
cmake --build build-test
ctest --test-dir build-test --output-on-failure
```

## 去哪里改

| 路径 | 用途 |
| --- | --- |
| [levels](levels) | 一关一个文本文件，索引决定顺序 |
| [src/game.cpp](src/game.cpp) | 解析地图、推进一步、光路、开桥、撤销 |
| [src/mesh.cpp](src/mesh.cpp) | 基本体三角化、OBJ 导入导出 |
| [src/render.cpp](src/render.cpp) | GL 接口、着色器、相机、纹理、截图 |
| [src/scene.cpp](src/scene.cpp) | 关卡材质、角色与场景动画 |
| [src/main.cpp](src/main.cpp) 和 [src/hud.cpp](src/hud.cpp) | 键盘、手柄、屏幕提示 |
| [platform/brick](platform/brick) 和 [tools](tools) | 原厂启动文件、交叉编译和预览工具 |
| [tests](tests) | 自动找解、规则回归、网格往返 |

项目原创部分按 [MIT](LICENSE) 授权。SDL2 使用 [zlib 许可证](https://www.libsdl.org/license.php)，Windows 包附带其许可。原厂固件、系统库及课程材料均不随源码分发。
