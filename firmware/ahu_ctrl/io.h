/* io.h —— 采集与输出层
   铁律（来自 ds r1 裁决，不得简化）：
   1) 业务层只能通过 DI()/AI() 读，不许直接摸寄存器、不许拿上次值顶替；
   2) 4-20mA 断线（<3.6 mA / >21 mA）时 AI() 必须返回 NAN，业务侧走安全默认；
   3) 断线不许用「推导值」「指令值」「模型值」补，宁可停机。 */
#pragma once

#include <Arduino.h>
#include "config.h"

void ioBegin();

/* 采样：DI 每 10 ms 一次（内部去抖），AI 每 200 ms 轮转一路，AO 变化即下发 */
void ioPoll();

/* 读：业务层唯一入口 */
bool  DI(uint8_t idx);      /* 返回「闭合」语义（已按点表定义取反，见 io.cpp） */
float AI(uint8_t idx);      /* 断线返回 NAN */
bool  aiBroken(uint8_t idx);
float aiMilliAmp(uint8_t idx);

/* 写：DO 立即生效；AO 排队到下一个 I2C 空档 */
void DO(uint8_t idx, bool on);
void AO(uint8_t idx, float engValue);
bool DOState(uint8_t idx);
float AOState(uint8_t idx);

/* 自检：启动时打印 I2C 上找到的芯片、DI 实时状态、各路 AI 电流 */
void ioSelfTest();

/* RS485 采集写入（mb485 侧调用） */
void ioSetAi485(uint8_t idx, float v, bool ok);

/* 阀门关到位反馈（演示版由 AO 指令 + 延时推定；真机接 4 个限位开关后改为 DI）
   注意：这是「位置推定」，联锁判据不得使用它，只用于流程显示与顺控推进。 */
uint8_t posOf(uint8_t aoIdx);
