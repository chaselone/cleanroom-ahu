/* ctrl.h —— 六态状态机 + 联锁 + 报警 + 三个调节回路

   状态：OFF(停机) / STANDBY(值班) / RUN(运行) / SANITIZE(消毒) / PURGE(排残) / FAULT(故障)
   状态码与 Modbus HR-40301 一致：1 停机 2 运行 3 值班 4 消毒 5 排残 6 故障

   与界面（hmi/js/data.js 的 allowedFrom / setMode）语义完全一致：
     OFF      → 可启动(RUN)、可值班、可消毒
     STANDBY  → 可启动、可停机
     RUN      → 可停机、可值班
     SANITIZE → 只能「中止消毒」＝立即关臭氧转排残，不允许直接停机（L-17/L-25）
     PURGE    → 只能「结束排残」＝实测达标才真停（L-20），否则继续
     FAULT    → 只能复位，且必须报警全部清掉

   安全链在这里只做「显示与记录 + 受控动作」，真正的切断在安全继电器硬回路上。 */
#pragma once

#include <Arduino.h>
#include "config.h"

enum AhuState : uint8_t {
  ST_OFF = 1, ST_RUN = 2, ST_STANDBY = 3, ST_SANITIZE = 4, ST_PURGE = 5, ST_FAULT = 6
};
enum AhuSeason : uint8_t { SEA_SUMMER = 1, SEA_WINTER = 2, SEA_TRANSITION = 3 };

void ctrlBegin();
void ctrlPoll(uint32_t now);

uint8_t ctrlState();
uint8_t ctrlSeason();
bool    ctrlInGas();          /* 消毒或排残，门禁必须锁定 */
uint16_t ctrlAlarmWord1();
uint16_t ctrlAlarmWord2();
uint8_t  ctrlUnacked();

/* 报警表（下标即位序号，两字共 32 位；word=0 进 HR-40303，word=1 进 HR-40304） */
struct AlarmDef {
  const char* code;
  const char* name;
  uint8_t level;     /* 1 紧急 2 重要 3 一般 */
  uint8_t word;
  uint8_t bit;
};
extern const AlarmDef ALARM_DEFS[];
extern const uint8_t ALARM_N;

bool alarmActive(uint8_t i);
bool alarmLatched(uint8_t i);
bool alarmAcked(uint8_t i);
void alarmAckAll();
void alarmResetAll();      /* 只清条件已消失的锁存，条件仍成立的只做确认 */
int8_t alarmIndexOf(const char* code);
