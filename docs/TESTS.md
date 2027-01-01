# 验证记录与复现

## 规则与模型

合并后的源码在 Windows、MinGW GCC 10.3 下通过 `puzzles` 和 `mesh` 两组 CTest。以下命令从仓库根目录运行。Linux 配置时去掉 `-G "MinGW Makefiles"`。

```powershell
cmake -S . -B build-test -G "MinGW Makefiles" -DGRAPHICS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-test -j 4
ctest --test-dir build-test -V
```

- [规则测试](../tests/check.cpp) 按索引读取 20 关。14 关用广度优先搜索得到动作串，6 关读取内置 `SOLUTION`。测试逐步执行、确认到达出口、连续撤销并检查重置。输出可与[关卡手册](LEVELS.md) 对照。随后在重新构建的 Windows 游戏中逐关运行手册的 20 条路线，均输出 `won=1`。搜索没有推进实时时钟，路线长度不含等待守卫的时间。
- 独立用例覆盖桥、长箱、颜色配对、分束与镜面、日月印、守卫接触、金币和旋转岛边界。以月印为例，箱子离两格、恰在左邻格、直接压在印上三种情况分别应为关、开、关。
- [网格测试](../tests/mesh.cpp) 检查基本体与晶体的三角形和绕序，验证 OBJ 导入导出及顶点坐标。仅需 C++ 工具链与 CMake。

## 桌面图形与回放

Windows 版对 20 个关卡分别截图，均通过非空画面检查。第 2 关同机位开关阴影及辉光，晶体展台切换材质、法线、线框时均检测到画面变化。脚本的像素差只说明画面发生变化，具体效果可打开导出的对照图复核。

先按 [README](../README.md) 构建 Windows 版。以下命令需 Python 和 Pillow 10.1 或更新版本。Linux 可将可执行文件路径作为 `render_check.py` 的第一个参数。

```powershell
python tools/render_check.py --all-levels
python tools/preview.py
```

第一条输出 `exports/b/` 下的逐关截图、`lighting.png` 与 `model.png`，同时在仓库根目录生成 `preview-N.bmp`。第二条从根目录的第 11、2、10、20 关 BMP 拼出 README 的四主题图。可给第一条加 `--es` 复查 GLES 接口，结果在 `exports/gles/`。

在 Windows 的 GLES 界面检查了参考解入口、暂停、单步和返回。第 10、14、16、18、19、20 关分别以 50、74、63、46、44、20 个动作到达出口。演示副本不含巡逻守卫和金币。

## TrimUI Brick Pro 独立运行

设备为原厂 1.1.2 的 TG4040，未插 TF 卡。[安装流程](BRICK.md) 使用 USB 数据模式和 ADB。首轮启动验证使用 [20 关版本](https://github.com/RosiePenguin/Foldlight-Brick/commit/a83d3b9)，之后单独复测键位并更新回放版。

| 项目 | 已确认的现象 |
| --- | --- |
| 构建和部署 | Windows 上通过 Zig 0.17.1 生成 AArch64 程序。掌机与本机程序 SHA-256 一致，机身索引含 20 关。 |
| 原厂菜单 | 首次安装后正常重启，应用列表出现 Foldlight，可从机身启动。 |
| 渲染 | 日志报告 PowerVR Rogue GE8300、OpenGL ES 3.2 和 512 阴影贴图。游戏使用 GLES 2.0 接口。 |
| 输入 | SDL 将设备识别为 Xbox 360 Controller。加载 [映射表](../platform/brick/gamecontrollerdb.txt) 后，A/B/X/Y 对应按钮 1/0/3/2。玩家重启游戏后确认两对面键与提示一致。 |
| 可选串流 | [Moonlight](MOONLIGHT.md) 可控制 Windows 版。该方式的图形由电脑渲染。 |

![TG4040 机身渲染的第一关，分辨率 1024 × 768](tg4040-stage01.png)

上图来自设备端 `./foldlight --brick --stage 1 --capture`。尚未逐关记录真机实时通关和长时间运行的帧率。`--benchmark 180` 会预热 30 帧，输出绘制耗时中位数和第 95 百分位，不能把桌面测量或程序限帧值当成掌机实测帧率。
