/* auth.h —— 三级权限、会话令牌、审计

   为什么要在固件里做，而不是界面里判：
     界面里的 ROLE 常量只能决定"按钮显不显示"，拦不住任何人直接发 Modbus 报文。
     现场屏是手机浏览器、BMS 是另一台设备、摩尔信使是第三台，
     三者都能直连 502 端口。所以真正的门必须装在寄存器写入这一层。

   三级角色：
     0 未登录  只读。能看状态、报警、流程，任何写操作返回异常码 01。
     1 操作员  启停/确认报警/改三个设定值（温度、压差、静压）。
     2 工程师  改组态、改 PID 与阈值、开仿真、开强制、清强制、改 PIN、复位锁存。

   寄存器（docs/点表.csv 的 HR 段）：
     HR-90400 角色（0/1/2，只读）
     HR-90401 令牌（16 bit，只读回显）
     HR-90402 写保护（1 = 当前无会话，只读）
     HR-90403 固件版本（只读）
     HR-90410 登录：写 4 位 PIN 尝试，成功后角色与令牌就绪，本寄存器读回 0
     HR-90411 会话剩余秒（只读）
     HR-90412 登出：写 1
     HR-90413/90414 改 PIN：90413 写目标角色（1 操作员 / 2 工程师），90414 写新 PIN

   会话：
     登录只认 PIN（写 HR-90410 尝试）。成功后固件生成 16 bit 随机令牌写入 HR-90401，
     角色写入 HR-90400，剩余秒数写入 HR-90411。受保护写之前先把令牌写到 HR-90401，
     固件比对通过才放行。

   **诚实的边界**：Modbus 是无连接协议，令牌寄存器可读，这套机制挡不住能长期
     占着 502 端口读寄存器、试令牌的攻击者；4 位 PIN 挡的是现场人员顺手乱改，
     真正的隔离靠网段（控制器只在机组内网、BMS 单向只读）。这一点写在 README 里。
     15 min 无任何受保护写操作即失效，角色回 0、令牌清零——屏放在现场，人可以走开。

   PIN 存 NVS，不存明文（FNV-1a 32 + 固定盐）。物理接触能刷固件的人本来就能绕过一切，
   哈希只解决"别让人一眼从串口读出 2222"。
*/
#pragma once

#include <Arduino.h>

#define ROLE_NONE 0
#define ROLE_OP   1
#define ROLE_ENG  2

#define AUTH_SESSION_S   900      /* 15 min 无操作失效 */
#define AUTH_FAIL_LOCK_N  5       /* 连续 5 次错误令牌/PIN 后临时锁定 */
#define AUTH_FAIL_LOCK_MS 60000   /* 锁定 60 s */
#define AUTH_PIN_OP_DEF  1111     /* 首次上电写入 NVS 的默认操作员 PIN */
#define AUTH_PIN_ENG_DEF 2222     /* 默认工程师 PIN，投产前必须改 */

void    authBegin();
void    authPoll();                      /* 每秒调用：会话倒计时 */

uint8_t authRole();                      /* 当前角色 0/1/2 */
uint16_t authToken();                    /* 当前令牌，0 = 无会话 */
uint16_t authRemain();                   /* 会话剩余秒 */

/* 登录：成功返回角色码，失败返回 0 */
uint8_t authLogin(uint16_t pin);
void    authLogout();

/* 令牌比对：mb.cpp 收到 HR-90401 写入时调用。对则激活会话，错则不改变状态 */
bool    authPresentToken(uint16_t t);

/* 权限判定：mb.cpp / ctrl.cpp 在写之前调用。通过时自动续期 */
bool    authAllow(uint8_t need);

/* 改 PIN：仅工程师会话可用，成功返回 true */
bool    authSetPin(uint8_t role, uint16_t pin);

void    authTouch();                     /* 续期（authAllow 内部已调，外部一般不用） */

/* ---------- 审计 ---------- */
#define AUTH_AUDIT_N 10
#define AUD_LOGIN_OK   1
#define AUD_LOGIN_FAIL 2
#define AUD_SETPOINT   3
#define AUD_CONFIG     4
#define AUD_SIM_ON     5
#define AUD_FORCE      6
#define AUD_CMD        7
#define AUD_LOGOUT     8
#define AUD_PIN        9
#define AUD_DENIED    10
#define AUD_TAKEOVER  11   /* 已有会话被新登录覆盖（单会话模型） */
#define AUD_LOCK      12   /* 连续失败触发临时锁定 */

void     authAudit(uint8_t ev, uint8_t role);
void     authAuditThrottled(uint8_t ev, uint8_t role);
/* 读第 i 条（0 = 最新）：返 0 = 空；否则返回事件码，并在 out 里填 [秒低16, 角色] */
uint8_t  authAuditGet(uint8_t i, uint16_t* tLow, uint16_t* role);
