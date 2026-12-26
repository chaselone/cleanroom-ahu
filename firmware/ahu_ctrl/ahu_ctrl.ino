/* ahu_ctrl.ino —— 洁净机组 AHU-01 主程序（ESP32-S3）

   本文件只做三件事：初始化、按节拍跑 ioPoll、每秒吐一行状态。
   状态机 / 联锁 / 报警放在 ctrl.cpp，权限放在 auth.cpp，组态放在 cfg.cpp，
   Web 与 Modbus 放在 net.cpp。全部用 __has_include 做软链接：
   缺哪个文件都还能编译，最差退回到「只能看 IO 自检」。

   安全：ES-101 急停、FD-101 消防、FRZ-101 防冻、VFD-101-FAULT
   已由安全继电器硬断 KM-101 线圈，MCU 只是旁路显示。本程序崩溃不会让机组失去保护。 */
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "io.h"

#if __has_include("ctrl.h")
  #include "ctrl.h"
  #include "auth.h"
  #include "cfg.h"
  #define HAS_CTRL 1
#else
  #define HAS_CTRL 0
#endif

#if __has_include("net.h")
  #include "net.h"
  #include "mb.h"
  #define HAS_NET 1
#else
  #define HAS_NET 0
#endif

static uint32_t lastTick = 0;
static uint32_t bootMs   = 0;

/* ---- 状态行：每秒打印，用来在没接屏的时候肉眼确认机组状态 ---- */
static const char* STATE_NAME[] = { "?", "停机", "运行", "值班", "消毒", "排残", "故障" };

static void printStatus() {
  Serial.printf("[%lus] ", (millis() - bootMs) / 1000);

  uint8_t st = 1;
#if HAS_CTRL
  st = ctrlState();
#endif
  Serial.printf("%s", STATE_NAME[st > 6 ? 0 : st]);
#if HAS_CTRL
  if (ctrlUnacked()) Serial.printf(" 报警%u", ctrlUnacked());
#endif
  Serial.print(F(" | "));

  /* 安全相关四个点放最前，出问题一眼能看见 */
  Serial.printf("ES=%s FD=%s FRZ=%s VFDF=%s | ",
    DI(DI_ES101) ? "急停" : "正常",
    DI(DI_FD101) ? "火警" : "正常",
    DI(DI_FRZ101) ? "低温" : "正常",
    DI(DI_VFD_FAULT) ? "故障" : "正常");

  Serial.printf("RUN=%s DOOR=%s FLOW=%s | ",
    DI(DI_VFD_FB) ? "转" : "停",
    DI(DI_LS101) ? "开" : "关",
    DI(DI_FS201) ? "有" : "无");

  /* AI 逐路打印，断线显示 -- */
  for (uint8_t i = 0; i < AI_COUNT; i++) {
    float v = AI(i);
    if (isnan(v)) Serial.printf("%s=--", AI_TABLE[i].tag);
    else          Serial.printf("%s=%.1f", AI_TABLE[i].tag, v);
    if (i + 1 < AI_COUNT) Serial.print(' ');
  }

  Serial.print(" | AO:");
  for (uint8_t i = 0; i < AO_COUNT; i++) {
    Serial.printf(" %s=%.0f", AO_TABLE[i].tag, AOState(i));
  }

  int bad = 0;
  for (uint8_t i = 0; i < AI_COUNT; i++) if (aiBroken(i)) bad++;
  if (bad) Serial.printf(" | 断线 %d 路", bad);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\n\nAHU-01 控制器启动（ESP32-S3）"));
  Serial.println(F("注意：急停/消防/防冻/变频器故障为硬接线保护，软件仅显示。"));

  /* 看门狗 8 s：主循环卡死则复位。复位后 ioBegin 把 8 路 DO 全拉低，机组停在停机态。 */
  esp_task_wdt_config_t wdtCfg = { .timeout_ms = 8000, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_init(&wdtCfg);
  esp_task_wdt_add(NULL);

  ioBegin();
  bootMs = millis();
  lastTick = millis();

  delay(1800);          /* 等一轮 AD 采样，让自检有数可看 */
  ioSelfTest();

#if HAS_NET
  mbBegin();          /* 先建寄存器表，再开网口，否则第一帧读到的全是 0 */
#endif
#if HAS_NET               /* 组态与权限都落在寄存器区上，没有 mb 就没有落脚处 */
  cfgBegin();         /* 组态从 NVS 读出，必须在 ctrlBegin 之前：控制逻辑按组态门控 */
  authBegin();        /* 权限、PIN、会话、审计环 */
  netBegin();
#endif
#if HAS_CTRL
  ctrlBegin();
#endif
}

void loop() {
  ioPoll();

  uint32_t now = millis();

#if HAS_NET
  mbPoll();           /* 寄存器刷新 + 485 传感器轮询 */
  netPoll();          /* HTTP + Modbus TCP */
#endif
#if HAS_CTRL
  authPoll();         /* 会话倒计时：15 min 无写操作自动降级，防止人走开屏仍挂着工程师 */
#endif
#if HAS_CTRL
  ctrlPoll(now);
#endif

  esp_task_wdt_reset();

  if (now - lastTick >= TICK_MS) {
    lastTick = now;
    printStatus();
  }

  delay(2);
}
