# Foldlight · 折光小岛

一款面向 TrimUI Brick Pro 原厂系统和电脑的三维推箱子游戏。小机器人用木箱压住封印、把激光折向晶体、沿轨道挪开长箱，最后把折起来的桥面拼回去。

![四个真实游戏画面，分别展示双箱、激光、轨道与折桥](docs/chapters.png)

**当前关卡索引包含 20 关。** C++17 实现网格规则、几何、着色器和动画，SDL2 处理窗口、输入和图形上下文。桌面使用 OpenGL，掌机使用 OpenGL ES 2.0 接口。已在原厂掌机上验证下方标明的画面分支。

[关卡与玩法](docs/LEVELS.md) · [系统设计](docs/DESIGN.md) · [掌机独立运行](docs/BRICK.md) · [Moonlight 串流](docs/MOONLIGHT.md) · [三人分工与演示](docs/PLAN.md) · [验证记录](docs/TESTS.md)

## 在掌机上玩

**已经安装**　原厂主页进入「应用 → Foldlight」，按 A 启动。首次安装后找不到图标，请正常重启一次。装好后无需电脑、网络或 TF 卡。

**第一次安装**　按 [USB 安装与按键指南](docs/BRICK.md) 从源码构建 ARM64 包，通过底部 USB-C 数据模式安装到机身。实测环境为 TrimUI Brick Pro（TG4040）原厂 1.1.2，使用 [画面分支的 a83d3b9 版本](https://github.com/RosiePenguin/Foldlight-Brick/commit/a83d3b91b8a9fcb63ec0d1728f6c833c8ee57145)。

**版本差异**　当前 `main` 直接进入第一关，按 Select 退出。实测画面版有主菜单，选 `CONTINUE` 继续或 `SELECT ISLAND` 选关，退出时按 Select 回菜单，再选 `QUIT`。

### 也可以用 Moonlight 串流

已在 TrimUI Brick Pro 原厂 1.1.2 上用十字键控制 Windows 版 Foldlight。电脑负责渲染，掌机显示画面并回传按键。无需 TF 卡、SSH 或数据线。

配对过的电脑打开移动热点和 Sunshine，掌机连上热点，在 Moonlight 进入 **Desktop**，先按几下十字键。等 Windows 识别到手柄后，在 **Windows 仓库根目录**打开 PowerShell 运行以下命令。

```powershell
Set-Location -LiteralPath '.\dist\Windows\Foldlight'
.\Foldlight.exe
```

第一次使用请看 [从热点、配对到手柄测试的完整步骤](docs/MOONLIGHT.md)。在 Ubuntu 终端也可以直接启动 C 盘里的 Windows 程序。当前版本只在启动时检测手柄，若连接前已打开游戏，保持串流并重启游戏。

## 第一次从源码运行

每位组员用自己的 GitHub 账号克隆仓库，在本机编译游戏。按目标选择一组命令。用 Sunshine 串流时请构建 Windows 版。用 Ubuntu / WSL 开发和测试 Linux 版时请按下面的 Ubuntu 步骤操作。

私有仓库的组员需要先接受 GitHub 协作邀请。通过 HTTPS 克隆时，按提示完成浏览器登录。如果终端显示 `Username` 和 `Password`，分别输入 GitHub 用户名和有仓库读取权限的个人访问令牌。GitHub 已停用 Git 操作的账号密码认证。

### Ubuntu / WSL

使用带图形桌面的 Ubuntu 或支持 WSLg 的 WSL 2。在 Ubuntu 终端逐行执行。若提示符为 `root@主机名:~#`，前两行可以省略 `sudo`。

```bash
sudo apt update
sudo apt install -y git build-essential cmake libsdl2-dev
git clone https://github.com/RosiePenguin/Foldlight-Brick.git
cd Foldlight-Brick
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/foldlight
```

`ctest` 会检查关卡可解性，以及模型导出再读入后是否一致。最后一行打开游戏窗口。WSLg 下默认使用 Mesa 软件渲染，有 X11 显示时优先使用 X11。若遇到黑屏，可在项目根目录运行 `SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 ./build/foldlight`。

### Windows 10 / 11 · PowerShell

安装 Git 和 64 位 MinGW-w64，在 PowerShell 中确认 `git --version` 和 `g++ --version` 都能显示版本号。首次编译时，脚本会自动下载并校验 SDL2 开发包。

```powershell
git clone https://github.com/RosiePenguin/Foldlight-Brick.git
Set-Location Foldlight-Brick
.\tools\build.ps1 -Target Windows
Set-Location -LiteralPath '.\dist\Windows\Foldlight'
.\Foldlight.exe
```

### 已有源码时如何更新

打开上次克隆的 `Foldlight-Brick` 目录，确认能看到 `CMakeLists.txt`。在 `main` 分支且本地修改已保存到 Git 时，运行 `git pull --ff-only` 同步组员的提交。每个工作目录只需克隆一次。

| 环境 | 更新后重新编译 | 日常启动 |
| --- | --- | --- |
| Ubuntu / WSL | `cmake --build build -j 4` | `./build/foldlight` |
| Windows PowerShell | `.\tools\build.ps1 -Target Windows` | 进入 `dist\Windows\Foldlight` 后执行 `.\Foldlight.exe` |

首次在 Ubuntu 中编译已有源码时，先执行 `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` 创建构建目录。负责掌机适配的组员可从同一份源码[交叉编译并选择 SSH、USB 调试或 TF 卡部署到 TrimUI Brick Pro](docs/BRICK.md)。

## 先玩一关

第一关用方向键按 **↑ → →**，上方木箱压住第一个封印。右上角变为 `LOCK 1/2`。去下方推第二个箱子，门变绿以后走进去。推错一步用 Z 撤销。

| 功能 | Windows / Linux | 手柄预设 |
| --- | --- | --- |
| 每按一次移动或推一格 | 方向键或 WASD | 十字键或左摇杆 |
| 撤销、重开 | Z、R | B、X |
| 旋转机关岛、通关后前往下一关 | F 或 Enter 旋转，Enter 进入下一关 | A |
| 选关 | 1–4 或 Q / E | L / R 肩键 |
| 进入或退出观察模式 | Tab | Y |
| 保存当前帧、退出 | F12、Esc | Start、Select |

掌机按键是 SDL 逻辑键，实际键位需现场校准。观察模式下方向键旋转视角，WASD 平移，Q / E 缩放，F 恢复全景。J / L 改变点光源横向位置，减号和等号调整强度，T 切换地板纹理，M 切换箱子颜色。按 O 导出机器人头顶的晶体为 `beacon-export.obj`，I 读回。截图写在当前目录。Tab 返回游戏并复位观察参数。

## 开发与测试

### 在 Ubuntu / WSL 验证渲染

WSLg 下可通过 `LIBGL_ALWAYS_SOFTWARE=0 ./build/foldlight` 手动测试硬件加速。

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

项目原创部分按 [MIT](LICENSE) 授权。SDL2 使用 [zlib 许可证](https://www.libsdl.org/license.php)，Windows 构建脚本会将其许可文件复制到输出目录。原厂固件、系统库及课程材料均不随源码分发。
