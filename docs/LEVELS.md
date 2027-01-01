# 20 关玩法与参考路线

主菜单选 `SELECT ISLAND`，按下表的编号找关卡。游戏按 [index.txt](../levels/index.txt) 排序。先看提示再试，底部折叠区有全部路线。

在 `REFERENCE SOLUTIONS` 中可以逐步演示表中标为「有」的六关。第 11 关开始出现守卫和金币，演示只复现机关操作。实玩时留意巡逻时机，金币不计入门锁。

| 关 | 名称与源文件 | 主题 | 提示 | 回放 |
| ---: | --- | --- | --- | :---: |
| 01 | [Ember Vault](../levels/01-ember.txt) | 枫火神社 | 把两个箱子分送到两块普通压板。 | 无 |
| 02 | [Prism Wells](../levels/02-prism.txt) | 深海星宫 | 先推走挡光箱，再从下方向上推斜镜。 | 无 |
| 03 | [Pair Depot](../levels/09-pair-depot.txt) | 枫火神社 | 留出转身空间，让三组颜色一一对应。 | 无 |
| 04 | [Paper Tide](../levels/04-fold.txt) | 云上灯市 | 压住左侧开关过桥，再处理右侧压板。 | 无 |
| 05 | [Split Spectrum](../levels/10-split-spectrum.txt) | 深海星宫 | 推动分束器，让两颗接收晶体同时发亮。 | 无 |
| 06 | [Folded Beacon](../levels/13-folded-beacon.txt) | 云上灯市 | 在岛外转动地形，再把镜面推入光路。 | 无 |
| 07 | [Turning Prism](../levels/12-turning-prism.txt) | 深海星宫 | 每推一次紫色旋转镜，反射方向就会变化。 | 无 |
| 08 | [Jade Foundry](../levels/03-jade.txt) | 森谷风车 | 五根长箱互相挡路，先腾出推动另一根的站位。 | 无 |
| 09 | [Glass Prism Maze](../levels/11-glass-corridor.txt) | 深海星宫 | 透过玻璃观察两面镜子的反射路线。 | 无 |
| 10 | [Jade Trio](../levels/07-jade-gates.txt) | 森谷风车 | 七根长箱对应三块压板，别把绕行通道堵死。 | 有 |
| 11 | [Ember Corners](../levels/05-ember-cross.txt) | 枫火神社 | 上方木箱停在月印左侧，另外两块压板也要同时压住。 | 无 |
| 12 | [Prism Pair](../levels/06-prism-pair.txt) | 深海星宫 | 清理上下两道光束，分开调整两面斜镜。 | 无 |
| 13 | [Paper Circuit](../levels/08-paper-circuit.txt) | 云上灯市 | 保持两个桥开关生效，再把镜子推入光路。 | 无 |
| 14 | [Spectrum Workshop](../levels/14-spectrum-workshop.txt) | 森谷风车 | 两组配对和分束反射要同时成立。 | 有 |
| 15 | [Foldlight Core](../levels/15-foldlight-core.txt) | 深海星宫 | 先处理配色，转动模块后重新检查镜面方向。 | 无 |
| 16 | [Chromatic Twins](../levels/16-chromatic-twins.txt) | 枫火神社 | 给月印遮光，让日印见光，同时完成两组配色与两路接收。 | 有 |
| 17 | [Bridge Foundry](../levels/17-bridge-foundry.txt) | 森谷风车 | 让横竖长箱压住开关，配对后借分束器接通两路。 | 无 |
| 18 | [Prism Causeway](../levels/18-prism-causeway.txt) | 云上灯市 | 长箱与配对箱各有任务，注意两面镜子的朝向。 | 有 |
| 19 | [Folded Foundry](../levels/19-folded-foundry.txt) | 森谷风车 | 旋转前安排分束与反射，检查穿过玻璃的两束光。 | 有 |
| 20 | [Foldlight Omega](../levels/20-foldlight-omega.txt) | 云上灯市 | 在岛外旋转一次，利用长箱的新轴向压开关并让镜面接通光路。 | 有 |

## 地图怎么读

| 字符 | 规则 |
| --- | --- |
| `#` / `.` / `~` | 墙、地面、空隙 |
| `@` / `G` | 唯一出生点、唯一门，门只允许角色进入 |
| `B` / `p` | 普通机关箱、压板，任意箱体覆盖即生效 |
| `M` / `S` | 月印、日印。两格都必须空出。月印左邻格需要箱子，日印左邻格必须没有箱子 |
| `>` / `<` / `R` | 固定向右发射器、固定向左发射器、接收器，三者都不能站人 |
| `/` / `\` | 可推的两种斜镜，朝向固定；只需调整实际光路，不强制推动每一面镜子 |
| `h` / `v` | 横向和纵向双格箱，标记放左端或上端，紧邻的第二格写 `.` |
| `s` / `=` | 桥开关、折桥。所有开关被压住时通行，开关也计入门锁 |
| `1` / `2` / `3` | 配对箱，分别只激活 `a` / `b` / `c` 压板 |
| `a` / `b` / `c` | 配对压板，错误箱型可以占据但不计 active |
| `*` | 可推动分束器，把入射光分成两个垂直方向；只有进入激光路径后才会分束 |
| `:` | 玻璃墙，挡角色和箱子，但允许激光通过 |
| `r` | 可推旋转镜，带大号亮紫色晶体顶标；初始为 `/`，每次成功推动旋转 90° |

地图以左上角为 (0, 0)，先写列再写行。第一行是标题，第二行是英文提示。可在等宽网格前写入以下配置。

- `FOLD x y width height pivotX pivotY` 定义旋转矩形与枢轴。角色要站在区域外，箱子不能横跨边界。
- `GUARD secondsPerTile x1 y1 x2 y2 ...` 定义每格耗时和巡逻折线，拐点之间只能水平或竖直移动。
- `SOLUTION 动作串` 提供游戏内回放。U、D、L、R 依次代表上、下、左、右，F 为顺时针旋转 90°。

<details>
<summary>展开全部 20 条验证路线（含解谜答案）</summary>

以下动作来自 [规则测试](../tests/check.cpp)。有内置路线的关卡直接验证原路线，其余关卡使用广度优先搜索。每次成功移动或转岛计一步，步数不代表实时难度或最短纪录。

| 关 | 动作数 | 从起点依次执行 |
| ---: | ---: | --- |
| 01 | 14 | `URRDLLDRRURRRR` |
| 02 | 10 | `UUDDRURURR` |
| 03 | 18 | `RUUDDRRUUDDRRUUDDR` |
| 04 | 19 | `ULURURDDDURRDDRUURR` |
| 05 | 16 | `URURRRULURURRDRR` |
| 06 | 15 | `DDRRRFRRURRRRRR` |
| 07 | 11 | `URURRRURRDR` |
| 08 | 26 | `RRRURUURULLDDULLLDRRURRRDR` |
| 09 | 24 | `DRRRUUURUURUULRDDDRRRRRR` |
| 10 | 50 | `UUURDRDRDDRRRRUULLLURDRRRUUUULLLDULLLDRRRDDDRRDDRR` |
| 11 | 27 | `UURRRRULURRDDDLDLLRRRUURRRR` |
| 12 | 16 | `UURULUDDDDRRRUDR` |
| 13 | 25 | `UUURDDUURDRUDDURRRRDURRRR` |
| 14 | 74 | `DDRRDDDDRRRUURUULUUURRLLDDDRDDLDDLLLUUUULLUURLDDRDDDDRRRRRRULUUURULDDRRRRR` |
| 15 | 31 | `URRRRRRRLLLLDFFRRDRRUURRFFLLRRR` |
| 16 | 63 | `DDDRDDLDDRUUUDDDDRRRRRRRRRRUULLLLLRRRRRUUUULLLLLRRRUULRRRDDDDRR` |
| 17 | 32 | `RRDDDDDLUURRDDDDDRRRRRUURURURRRR` |
| 18 | 46 | `RLDRLDDRDDDDDRRRRUURUDDRRULRUURRUULLLRRRDDRRRR` |
| 19 | 44 | `URRRRURRDDRUDDUULULDLDRRULLLLFFFDRRRRRRRURRR` |
| 20 | 20 | `DRRRRFRDRUURRRULDRRR` |

</details>

如需复现第 2 关开门瞬间，在 Windows 构建目录运行 `.\Foldlight.exe --stage 2 --moves UUDDRU --capture`。完整路线会走进出口，截图只取前六个动作。更多边界条件见 [系统设计](DESIGN.md)。
