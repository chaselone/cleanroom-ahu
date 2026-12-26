/* config.h —— 引脚、点位表、量程与阈值
   与 docs/点表.csv 一一对应；改点位只改这里，io.cpp / ctrl.cpp 按枚举下标访问。

   安全边界（不可越过）：
   急停 ES-101、消防 FD-101、防冻 FRZ-101、变频器故障 VFD-101-FAULT
   在电气上已由安全继电器直断 KM-101，本文件里的 DI 只用于「显示与记录」，
   软件不得把它们当作唯一保护手段。 */
#pragma once

#include <Arduino.h>

/* ---------- I2C ---------- */
#define PIN_SDA        8
#define PIN_SCL        9

#define ADS_A          0x48
#define ADS_B          0x49
#define ADS_C          0x4A
#define DAC_A          0x60
#define DAC_B          0x61

/* ---------- RS485 ---------- */
#define PIN_485_TX     43
#define PIN_485_RX     44
#define PIN_485_DE     2

/* ---------- DI：闭合 = LOW（光耦导通） ---------- */
enum DiIdx {
  DI_VFD_FB = 0,     /* DI-01 VFD-101-FB 运行反馈 */
  DI_VFD_FAULT,      /* DI-02 VFD-101-FAULT 变频器故障 */
  DI_FRZ101,         /* DI-03 FRZ-101 防冻低温开关（断开=低温） */
  DI_FS101,          /* DI-04 FS-101 加湿器故障 */
  DI_FS201,          /* DI-09 FS-201 冷冻水流开关（闭合=有流） */
  DI_FD101,          /* DI-05 FD-101 消防联动（闭合=火警） */
  DI_LS101,          /* DI-06 LS-101 检修门（断开=开门） */
  DI_ES101,          /* DI-07 ES-101 现场急停（断开=急停） */
  DI_OZ102,          /* DI-08 OZ-102 臭氧浓度开关（闭合=>0.1ppm） */
  DI_COUNT
};

static const uint8_t DI_PIN[DI_COUNT] = { 4, 5, 6, 7, 15, 16, 17, 18, 21 };

/* ---------- DO：HIGH = 继电器吸合 ---------- */
enum DoIdx {
  DO_KM101 = 0,      /* DO-01 送风机接触器 */
  DO_YV101,          /* DO-02 加湿器电动阀 */
  DO_YV102,          /* DO-03 新风阀开关备份 */
  DO_HL101,          /* DO-04 综合故障灯 */
  DO_HL102,          /* DO-05 值班指示灯 */
  DO_HA101,          /* DO-06 声光报警器 */
  DO_KM102,          /* DO-07 臭氧发生器 */
  DO_KM103,          /* DO-08 再热 1 级使能 */
  DO_COUNT
};

static const uint8_t DO_PIN[DO_COUNT] = { 38, 39, 40, 41, 42, 45, 46, 47 };

/* ---------- AI：4-20 mA 经 165Ω 采样电阻 ---------- */
#define AI_SHUNT_OHM   165.0f
#define AI_MA_MIN      4.0f
#define AI_MA_MAX      20.0f
#define AI_MA_BREAK_LO 3.6f    /* <3.6 mA 判断线 */
#define AI_MA_BREAK_HI 21.0f   /* >21 mA 判超量程/短路 */

enum AiIdx {
  AI_ST101 = 0,      /* 新风温度   -20~60 ℃  */
  AI_ST102,          /* 送风温度     0~50 ℃  */
  AI_PDT101,         /* 房间压差   -20~+40 Pa */
  AI_PT101,          /* 送风静压    0~1000 Pa */
  AI_DPT101,         /* 初效压差     0~500 Pa  */
  AI_DPT102,         /* 中效压差     0~600 Pa  */
  AI_DPT103,         /* 高效压差     0~800 Pa  */
  AI_SPT101,         /* 盘管后温度  -10~50 ℃  */
  AI_COUNT
};

struct AiPoint {
  uint8_t addr;      /* ADS1115 地址 */
  uint8_t ch;        /* 0~3 */
  float   engMin;    /* 4 mA 对应工程值 */
  float   engMax;    /* 20 mA 对应工程值 */
  const char* tag;
};

static const AiPoint AI_TABLE[AI_COUNT] = {
  { ADS_A, 0, -20.0f,  60.0f, "ST-101"  },
  { ADS_A, 1,   0.0f,  50.0f, "ST-102"  },
  { ADS_A, 2, -20.0f,  40.0f, "PDT-101" },
  { ADS_A, 3,   0.0f, 1000.0f,"PT-101"  },
  { ADS_B, 0,   0.0f, 500.0f, "DPT-101" },
  { ADS_B, 1,   0.0f, 600.0f, "DPT-102" },
  { ADS_B, 2,   0.0f, 800.0f, "DPT-103" },
  { ADS_B, 3, -10.0f,  50.0f, "SPT-101" },
};

/* ---------- AO：MCP4728 ---------- */
enum AoIdx {
  AO_TV101 = 0,      /* 冷冻水阀 0~100 % */
  AO_TV102,          /* 热水阀   0~100 % */
  AO_HV101,          /* 加湿阀   0~100 % */
  AO_VFD101,         /* 风机频率 0~50 Hz */
  AO_FV101,          /* 新风阀   0~100 % */
  AO_FV102,          /* 回风阀  20~95 %  */
  AO_FV103,          /* 排风阀   0~100 % */
  AO_COUNT
};

struct AoPoint {
  uint8_t addr;
  uint8_t ch;
  float   engMin;
  float   engMax;
  const char* tag;
};

static const AoPoint AO_TABLE[AO_COUNT] = {
  { DAC_A, 0,   0.0f, 100.0f, "TV-101"  },
  { DAC_A, 1,   0.0f, 100.0f, "TV-102"  },
  { DAC_A, 2,   0.0f, 100.0f, "HV-101"  },
  { DAC_A, 3,   0.0f,  50.0f, "VFD-101" },
  { DAC_B, 0,   0.0f, 100.0f, "FV-101"  },
  { DAC_B, 1,  20.0f,  95.0f, "FV-102"  },
  { DAC_B, 2,   0.0f, 100.0f, "FV-103"  },
};

/* ---------- 采样与节拍 ---------- */
#define TICK_MS          1000   /* 控制周期 1 s，与 HMI 演示层一致 */
#define DI_DEBOUNCE_MS     10   /* DI 采样间隔 */
#define DI_STABLE_CNT       3   /* 连续 3 次一致才算变化（30 ms） */
#define AI_SAMPLE_MS      200   /* 单路 AD 采样间隔，轮转 8 路 ≈ 1.6 s 一轮 */

/* ---------- 运行阈值 ---------- */
#define OZ_LIMIT_PPM       0.1f   /* 门禁解锁判据 */
#define OZ_CONFIRM_TICKS     5    /* 实测连续 5 拍达标才放行 */
#define OZ_PURGE_TIMEOUT_S 7200   /* 排残 2 h 未达标转故障 */
#define VFD_FB_TIMEOUT_S    10    /* 启动 10 s 无运行反馈 → E-101 */
#define VFD_FAULT_DEBOUNCE   3    /* 变频器故障 3 拍确认 */
#define FREEZE_LIMIT_C     2.0f   /* 盘管 <2 ℃ 判防冻 */
#define COIL_HOT_LIMIT_C  60.0f   /* 加热上限保护 */
