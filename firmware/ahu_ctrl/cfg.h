/* cfg.h —— 组态（16 维）存 NVS + 能力位图

   一个必须先说清的事实：组态不是界面上的"显示选项"，它决定
     · 哪些 I/O 参与控制（没配臭氧就没有消毒流程，AO 不输出）
     · 哪些联锁成立（选了集中冷冻水才有 L-31 冷源不可用）
     · 点位表与 Modbus 地址表怎么解释
   所以组态必须存在**固件**里、必须停机才能改、必须工程师权限。
   存在浏览器 localStorage 里的组态，刷新一次就回默认，不是组态，是皮肤。

   存储：
     16 个字节（每维存该维 options 数组的序号）+ 2 个 uint16 能力位图 + 版本号 + CRC。
     位图是固件真正用来判行为的，序号只是回读给界面显示"当前选的是哪一项"。
     两者由界面同时下发；固件不信序号的语义，只信位图。

   改的时机：
     只有停机态允许固化（cfgCommit 返回 false 否则）。运行中改组态 = 在阀门动作
     过程中抽走保护，这条与界面 v0.14 的决定一致。
*/
#pragma once

#include <Arduino.h>

#define CFG_DIM_N 16

/* 能力位图低位（HR-90440） */
#define CAP_OZONE       0x0001   /* 有臭氧消毒 */
#define CAP_REHEAT      0x0002   /* 有电再热 */
#define CAP_STEAM_HUM   0x0004   /* 有纯蒸汽加湿 */
#define CAP_DEHUM       0x0008   /* 有除湿工况 */
#define CAP_ZONE_DP     0x0010   /* 有分区压差回路 */
#define CAP_FILTER_DP   0x0020   /* 有过滤器压差监测 */
#define CAP_ACCESS      0x0040   /* 有门禁联锁 */
#define CAP_HEATREC     0x0080   /* 有排风热回收 */
#define CAP_VFD_MODBUS  0x0100   /* 风机变频走通讯 */
#define CAP_BMS_MODBUS  0x0200   /* 上位走 Modbus */
#define CAP_CHILLER_COM 0x0400   /* 冷机可通讯 */
#define CAP_ROLES_3     0x0800   /* 启用三级权限（关掉则只有查看/工程师两级） */

/* 能力位图高位（HR-90441） */
#define CAP_COLD_CHW    0x0001   /* 冷源：集中冷冻水 */
#define CAP_COLD_MODULE 0x0002   /* 冷源：风冷模块机 */
#define CAP_COLD_NONE   0x0004   /* 冷源：无 */
#define CAP_HEAT_MUNI   0x0008   /* 热源：市政热水 */
#define CAP_HEAT_HP     0x0010   /* 热源：热泵 */
#define CAP_HEAT_ELEC   0x0020   /* 热源：电加热 */
#define CAP_HEAT_NONE   0x0040   /* 热源：无 */

void     cfgBegin();                       /* 读 NVS，首次写入默认组态 */
bool     cfgCommit();                      /* 把寄存器区草稿固化；失败返回 false */

uint16_t cfgVer();                         /* 组态版本，每次成功固化 +1 */
uint16_t cfgCapsLo();
uint16_t cfgCapsHi();
bool     cfgHas(uint16_t capLo);           /* 能力查询，caps 低位 */
bool     cfgLocked();                      /* true = 当前不允许改（非停机） */

/* 供 ctrl.cpp 设"我现在是什么状态"，cfgCommit 据此判能不能改 */
void     cfgSetState(uint8_t state);

/* 固化结果码（HR-90451），界面据此区分「被拒」和「没收到」 */
#define CFG_OK              0
#define CFG_E_AUTH          1   /* 未登录 / 权限不足 / 令牌无效 */
#define CFG_E_STATE         2   /* 非停机态 */
#define CFG_E_MULTI_COLD    3   /* 冷源多选 */
#define CFG_E_MULTI_HEAT    4   /* 热源多选 */
#define CFG_E_NONE_COLD     5   /* 冷源一个都没选 */
#define CFG_E_NONE_HEAT     6   /* 热源一个都没选 */
#define CFG_E_DIM           7   /* 组态序号非法 */
#define CFG_E_NVS           8   /* 落盘或读回校验失败 */

uint8_t  cfgLastError();
