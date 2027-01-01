# 项目分工与演示索引

| 负责方向 | 代码入口 | 现场可验证的操作 |
| --- | --- | --- |
| 组长负责建仓、基础模块、掌机、输入与交互 | [main.cpp](../src/main.cpp)、[session.hpp](../src/session.hpp)、[掌机文件](../platform/brick/) | 从原厂应用菜单启动。A 确认，B 撤销，Y 观察，Select 回菜单。 |
| 规则、关卡与整合 | [game.cpp](../src/game.cpp)、[关卡索引](../levels/index.txt)、[规则测试](../tests/check.cpp) | 第 2 关让镜子入光后撤销。第 16 关对照日月印，第 20 关单步观察转岛。 |
| 三维建模与渲染 | [mesh.cpp](../src/mesh.cpp)、[scene.cpp](../src/scene.cpp)、[render.cpp](../src/render.cpp)、[shaders.hpp](../src/shaders.hpp) | 演示晶体建模、OBJ 往返、材质和光照对照。 |

三人共同负责实机视频和演示文稿。

## 图形学功能复现

在电脑上打开游戏，按 Tab 进入 LAB。下表的字母键均指电脑键盘。

| 方向 | 现场操作 | 对应实现 |
| --- | --- | --- |
| 基本体建模 | G 进入晶体展台，X 改边数，V 看线框 | `Geometry`、`cube`、`sphere`、`lathe`、`crystal` |
| 网格存储 | O 导出，X 改变形状，再用 I 重载 | `readObj` 和 `writeObj`，范围为几何位置和面 |
| 材质与纹理 | M 换材质，T 换纹理，回场景用 C 改箱色 | `finish`、`tiles`、`pattern` |
| 几何变换 | U/Y 升降、逗号与句号旋转、左右方括号缩放 | `buildScene` 中的 `put` |
| 光照 | J/L 移动点光源，减号和等号调整强度，K 换光色 | `worldFragment`、`lamp`、`strength` |
| 观察 | 方向键环绕，WASD 平移，Q/E 缩放，F 复位 | `draw` 中的正交投影和地图适配 |
| 动画和记录 | 离开 LAB，查看逐步回放，用 F12 截图 | `ReplayFrame`、`animationDuration`、`capture` |
| 实时阴影与辉光 | 第 2 关在 LAB 用 H 和 B 分别切换 | 阴影贴图、四点 PCF、分离式模糊 |
| 完整游戏 | 选关、推箱、门控、巡逻、撤销、存档与原生掌机运行 | [系统设计](DESIGN.md) 和 [验证记录](TESTS.md) |

## AI 协作与提交

AI 辅助拆分需求、实现和排查问题。组员通过规则测试、图形对照及实机操作核对结果。例如掌机面键曾与提示相反，团队核对 SDL 映射、修正配置后，再由玩家在设备上逐键确认。

课程提交材料按顺序整理为可执行程序与数据资源及真实 AI 交互记录、源码快照与公开仓库链接、系统设计说明与实机演示视频。记录和视频随课程材料单独提交。
