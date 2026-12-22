#pragma once

#include <array>

// ===== 新增：全局游戏状态 =====
// 用于跨场景共享数据（生命值、下场额外僵尸数等）
struct GameState {
    int life = 20;                  // 全局生命值，所有战斗共用
    int sun = 4;                    // 全局阳光值，战斗开始时继承
    int extraZombiesNextBattle = 0; // 下场战斗额外生成的僵尸数（由pendingExtraEliteZombies转化而来）
    int pendingExtraEliteZombies = 0; // 待生成的精英僵尸数（坏事件A设置，进入Hard/Boss战斗时生效）
    int currentNode = 0;            // 当前所在地图节点索引（只有通关后才推进）
    int combatNode = -1;            // 当前挑战中的战斗节点（-1 表示不在战斗中）
    std::array<bool, 10> nodeCompleted = {true, false, false, false, false, false, false, false, false, false}; // 节点完成状态
};
