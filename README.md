# 植物远征 · 卡牌塔防冒险

![植物远征开始界面](assets/start/start_background.png)

在地图上选择路线，收集卡牌，用有限的阳光安排每一回合。植物要守住棋盘上的防线，技能牌则可以用来处理迫近的敌人。战斗结束后，利用奖励、事件和休息点调整牌组，准备迎战最终 Boss。

## 开始游戏

- 在标题画面点击「开始游戏」，或按 Enter、空格键进入卡牌介绍。
- 在地图上点击可到达的节点。按 Enter 可以进入当前可到达的战斗。
- 在战斗中点击或拖动手牌，选择有效目标。留意阳光消耗，布置好植物后点击「结束回合」。
- 在休息点查看牌组，根据后续路线决定是否精简卡牌。

## Windows 本地构建

本项目使用 C++17、SFML 2.x 和 CMake。已在 Windows 上用 GCC 14.2、SFML 2.5.1、CMake 3.30 和 Ninja 完成 Release 编译。请选用与编译器匹配的 SFML 版本。

在仓库根目录打开 PowerShell，将下面的 SFML 路径替换为包含 SFMLConfig.cmake 的实际目录。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSFML_DIR="D:/SFML-2.5.1/lib/cmake/SFML"
cmake --build build
cd build
.\plant_expedition.exe
```

构建会将 assets、data 和 SFML 动态库复制到程序旁。请从程序所在目录启动，避免相对路径失效。

仓库不分发字体。程序会尝试读取 Windows 的黑体、微软雅黑或宋体。若系统缺少中文字体，可将有使用权的中文字体放在 `assets/fonts/simhei.ttf`，再复制到运行目录的相同位置。缺少数字专用字体时，战斗数值使用默认字体。

## 源码导览

| 模块 | 入口 |
| --- | --- |
| 窗口与场景切换 | [Game.cpp](src/Game.cpp) · [SceneManager.cpp](src/SceneManager.cpp) |
| 选牌与牌组管理 | [DraftScene.cpp](src/DraftScene.cpp) · [DeckManager.cpp](src/DeckManager.cpp) |
| 路线、事件与休息点 | [MapScene.cpp](src/MapScene.cpp) |
| 战斗与奖励 | [BattleScene.cpp](src/BattleScene.cpp) · [BattleRewardScene.cpp](src/BattleRewardScene.cpp) |
| 卡牌、地图与战斗数据 | [data](data/) |
| 图片与动画 | [assets](assets/) |

本仓库用于项目展示与学习。涉及的第三方角色与素材权利归各自权利人所有。
