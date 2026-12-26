/* sim.h —— 模拟测试层（给摩尔信使 / Modbus 主站联调用）

   两个独立开关，别混：
     SIM_MODE (HR-40320)  输出侧：DO/AO 只记账、不驱硬件。现场还没接线、
                          或接线了但不想让阀门真的动，就开这个。
     FORCE    (HR-40321)  输入侧：允许改写 AI/DI 读数。喂 -10 ℃ 的假送风温度
                          去验防冻联锁，就开这个。

   典型联调顺序：
     40320=1（别碰真设备）→ 40321=1（喂假数）→ 40306=1（发启动）→ 看 40301 状态
     往后每验一条联锁，改 40330+ 的仿真值，看 40303 报警字有没有按时置位。

   安全：仿真只在 FORCE=1 时生效，且**安全联锁（急停/消防/防冻）不走仿真**——
   那几个点永远取实采，否则联调时能把自己骗过去。 */
#pragma once

#include <Arduino.h>
#include "config.h"

void simBegin();
void simPoll();

bool simModeOn();       /* 输出侧仿真：DO/AO 不驱硬件 */
bool simForceOn();      /* 输入侧强制：AI/DI 可被改写 */
void simSetMode(bool on);
void simSetForce(bool en);
void simClearAll();

/* 读：返回 true 表示本次读数被仿真接管 */
bool simAiGet(uint8_t idx, float* out);
bool simDiGet(uint8_t idx, bool* out);

/* 写：仿真模式下记状态但不驱硬件（由 io.cpp 调用，也供 Modbus 记账） */
void simNoteDo(uint8_t idx, bool on);
void simNoteAo(uint8_t idx, float v);

/* 原始寄存器视图（Modbus 与界面共用） */
uint16_t simAiRaw(uint8_t idx);          /* 工程值×10，有符号，0x8000 表示未设 */
void     simPutAiRaw(uint8_t idx, uint16_t raw);
uint8_t  simDiRaw(uint8_t idx);
void     simPutDiRaw(uint8_t idx, uint8_t v);
bool     simDoRaw(uint8_t idx);
float    simAoRaw(uint8_t idx);
