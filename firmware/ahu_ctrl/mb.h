/* mb.h —— Modbus 从站（寄存器表）+ 485 传感器主站轮询

   一条 485 总线上不能同时挂两个主站，所以默认分工是：
     以太网口（WiFi）→ 本机作 Modbus TCP 从站，摩尔信使 / BMS 从这里读写；
     485 口        → 本机作主站，轮询 5 个温湿度/臭氧/水温传感器。
   如果现场 BMS 只有 485，把 MB_RTU_SLAVE 置 1，届时 485 改作从站，
   传感器轮询自动停（改成由 BMS 直读传感器）。

   地址与 docs/点表.csv 完全一致：
     线圈     00001~00010  DO-01..DO-10
     离散输入 10001~10015  DI-01..DI-15（点表顺序）
     输入寄存 40001~40018  AI-01..AI-18（工程值×10，有符号）
     保持寄存 40301~40323  状态/命令/反馈/设定/模拟开关
              40330~40347  AI 仿真值
              40350~40364  DI 仿真值
              90400~90403  角色与令牌 */
#pragma once

#include <Arduino.h>
#include "config.h"

#define MB_RTU_SLAVE 0          /* 0=485 做主站查传感器；1=485 做从站 */

#define MB_HR_BASE   300        /* 40301 → offset 300 */
#define MB_HR_SIZE   500

void mbBegin();
void mbPoll();

/* 供 net.cpp 调用：收到一帧 PDU，填回响应 PDU。返回长度，0 表示不该应答 */
uint8_t mbHandlePdu(const uint8_t* pdu, uint8_t len, uint8_t* resp);

/* 供界面/状态机使用 */
uint16_t mbHr(uint16_t offset);
void     mbSetHr(uint16_t offset, uint16_t v);
void     mbSetStatus(uint8_t state, uint8_t season);
void     mbSetAlarmWords(uint16_t w1, uint16_t w2, uint8_t unacked);
uint8_t  mbTakeCommand();      /* 读走控制命令并清零 */

void     mbRtuFeed(const uint8_t* buf, uint8_t len);   /* RTU 收到的字节 */
uint16_t mbCrc16(const uint8_t* buf, uint16_t len);
