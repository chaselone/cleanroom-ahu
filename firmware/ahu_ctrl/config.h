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

/* ---------- RS485：本地传感器 + 给 BMS 的从站 ---------- */
#define MB_SLAVE_ID    1        /* 本机作为 Modbus 从站的地址 */
#define MB_BAUD        9600
#define MB_TCP_PORT    502

/* 从站挂在 485 上的传感器（本机是主站） */
#define SENSOR_HT101   11
#define SENSOR_HT102   12
#define SENSOR_ST103   13
#define SENSOR_HT103   14
#define SENSOR_OZ101   21
#define SENSOR_TT201   31       /* 1# 冷机 */
#define SENSOR_TT202   32       /* 2# 冷机 */
#define SENSOR_TT203   33       /* 市政热水 */
#define SENSOR_TT204   34       /* 热水回水 */

#define PIN_485_TX     43
#define PIN_485_RX     44
#define PIN_485_DE     14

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
  DI_CH01_RUN,       /* DI-10 1# 冷机运行 */
  DI_CH02_RUN,       /* DI-11 2# 冷机运行 */
  DI_CH03_RUN,       /* DI-12 3# 冷机运行 */
  DI_HP01_MODE,      /* DI-13 热泵模式（闭合=制热） */
  DI_PS101,          /* DI-14 冷冻水泵运行 */
  DI_PMP101,         /* DI-15 防冻联锁水泵反馈 */
  DI_COUNT           /* = 15 */
};

static const uint8_t DI_PIN[DI_COUNT] = {
  4, 5, 6, 7, 15, 16, 17, 18, 21,   /* DI-01..DI-09 */
  1, 2, 3, 10, 11, 12                /* DI-10..DI-15 */
};

/* ---------- DO：HIGH = 继电器吸合 ---------- */
enum DoIdx {
  DO_KM101 = 0,      /* DO-01 送风机接触器 */
  DO_YV101,          /* DO-02 加湿器电动阀 */
  DO_YV102,          /* DO-03 新风阀开关备份 */
  DO_HL101,          /* DO-04 综合故障灯 */
  DO_HL102,          /* DO-05 值班指示灯 */
  DO_HA101,          /* DO-06 声光报警器 */
  DO_KM102,          /* DO-07 臭氧发生器 */
  DO_KM103,          /* DO-08 再热 1 级 */
  DO_KM104,          /* DO-09 再热 2 级 */
  DO_KM105,          /* DO-10 再热 3 级 */
  DO_COUNT           /* = 10 */
};

static const uint8_t DO_PIN[DO_COUNT] = { 38, 39, 40, 41, 42, 45, 46, 47, 48, 13 };

/* ---------- AI：4-20 mA 经 165Ω 采样电阻 ---------- */
#define AI_SHUNT_OHM   165.0f
#define AI_MA_MIN      4.0f
#define AI_MA_MAX      20.0f
#define AI_MA_BREAK_LO 3.6f    /* <3.6 mA 判断线 */
#define AI_MA_BREAK_HI 21.0f   /* >21 mA 判超量程/短路 */

/* 枚举顺序 = docs/点表.csv 的 AI-01..AI-18 顺序 = Modbus 输入寄存器 40001..40018 顺序，
   三者必须一致，改动任何一处都要同步另外两处。 */
enum AiIdx {
  AI_ST101 = 0,      /* AI-01 新风温度     -20~60 ℃   4-20mA */
  AI_HT101,          /* AI-02 新风湿度       0~100 %RH  485    */
  AI_ST102,          /* AI-03 送风温度       0~50 ℃    4-20mA */
  AI_HT102,          /* AI-04 回风湿度       0~100 %RH  485    */
  AI_ST103,          /* AI-05 房间温度      10~35 ℃    485    */
  AI_HT103,          /* AI-06 房间湿度       0~100 %RH  485    */
  AI_PDT101,         /* AI-07 房间压差     -20~+40 Pa   4-20mA */
  AI_PT101,          /* AI-08 送风静压       0~1000 Pa  4-20mA */
  AI_DPT101,         /* AI-09 初效压差       0~500 Pa   4-20mA */
  AI_DPT102,         /* AI-10 中效压差       0~600 Pa   4-20mA */
  AI_DPT103,         /* AI-11 高效压差       0~800 Pa   4-20mA */
  AI_SPT101,         /* AI-12 盘管后温度   -10~50 ℃    4-20mA */
  AI_OZ101,          /* AI-13 臭氧浓度       0~50 ppm   485    */
  AI_TT201,          /* AI-14 冷冻水供水    -5~20 ℃     485    */
  AI_TT202,          /* AI-15 冷冻水回水    -5~25 ℃     485    */
  AI_TT203,          /* AI-16 热水供水       0~90 ℃     485    */
  AI_TT204,          /* AI-17 热水回水       0~90 ℃     485    */
  AI_SG101,          /* AI-18 纯蒸汽压力     0~1.0 MPa  4-20mA */
  AI_COUNT           /* = 18 */
};

enum AiSrc { SRC_ADC = 0, SRC_485 };

struct AiPoint {
  uint8_t addr;      /* ADS1115 地址；0 表示走 RS485 */
  uint8_t ch;        /* 0~3 */
  float   engMin;    /* 4 mA 对应工程值（RS485 时是量程下限） */
  float   engMax;    /* 20 mA 对应工程值（RS485 时是量程上限） */
  const char* tag;
};

/* 4-20mA 共 9 路，占满 3 片 ADS1115 的 9 个通道，余 3 路备用；
   RS485 共 5 路（含 4 路冷热源温度），addr 填 0。 */
static const AiPoint AI_TABLE[AI_COUNT] = {
  { ADS_A, 0, -20.0f,  60.0f,   "ST-101"  },   /* AI-01 4-20mA */
  { 0,     0,   0.0f, 100.0f,   "HT-101"  },   /* AI-02 485 湿度 */
  { ADS_A, 1,   0.0f,  50.0f,   "ST-102"  },   /* AI-03 4-20mA */
  { 0,     0,   0.0f, 100.0f,   "HT-102"  },   /* AI-04 485 回风湿度 */
  { 0,     0,  10.0f,  35.0f,   "ST-103"  },   /* AI-05 485 */
  { 0,     0,   0.0f, 100.0f,   "HT-103"  },   /* AI-06 485 */
  { ADS_A, 2, -20.0f,  40.0f,   "PDT-101" },   /* AI-07 4-20mA */
  { ADS_A, 3,   0.0f, 1000.0f,  "PT-101"  },   /* AI-08 4-20mA */
  { ADS_B, 0,   0.0f, 500.0f,   "DPT-101" },   /* AI-09 4-20mA */
  { ADS_B, 1,   0.0f, 600.0f,   "DPT-102" },   /* AI-10 4-20mA */
  { ADS_B, 2,   0.0f, 800.0f,   "DPT-103" },   /* AI-11 4-20mA */
  { ADS_B, 3, -10.0f,  50.0f,   "SPT-101" },   /* AI-12 4-20mA */
  { 0,     0,   0.0f,  50.0f,   "OZ-101"  },   /* AI-13 485 */
  { 0,     0,  -5.0f,  20.0f,   "TT-201"  },   /* AI-14 485 */
  { 0,     0,  -5.0f,  25.0f,   "TT-202"  },   /* AI-15 485 */
  { 0,     0,   0.0f,  90.0f,   "TT-203"  },   /* AI-16 485 */
  { 0,     0,   0.0f,  90.0f,   "TT-204"  },   /* AI-17 485 */
  { ADS_C, 0,   0.0f,   1.0f,   "SG-101"  },   /* AI-18 4-20mA，MPa */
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

/* ---------- 模拟测试（摩尔信使联调用） ---------- */
#define SIM_MODE_ADDR      40320  /* 写 1：IO 不驱硬件，只记状态 */
#define SIM_FORCE_ADDR     40321  /* 写 1：允许改写 AI/DI 读数 */
#define SIM_CLEAR_ADDR     40322  /* 写 1：清空全部强制 */
#define SIM_SRC_ADDR       40323  /* 只读：0=实采 1=仿真 */
#define SIM_AI_BASE        40330  /* +0..17：AI 仿真值（工程值×10，有符号） */
#define SIM_DI_BASE        40350  /* +0..14：DI 仿真值（0/1） */

/* ---------- 运行阈值 ---------- */
#define OZ_LIMIT_PPM       0.1f   /* 门禁解锁判据 */
#define OZ_CONFIRM_S       300    /* 实测连续 5 min 达标才放行（L-20）。
                                     界面演示层用 5 拍只为看得见效果，真机取 5 min。 */
#define OZ_PURGE_TIMEOUT_S 7200   /* 排残 2 h 未达标转故障 */
#define OZ_SAN_FAN_HZ      35.0f  /* 消毒循环风机频率。
                                     臭氧必须由送风机送到房间、再经回风回到机组。
                                     风机停着时臭氧只在发生器附近几十厘米内——分子扩散
                                     1 h 走不到 30 cm，房间末端浓度为零，消毒等于没做。 */
#define OZ_SAN_NEWFAN_PCT   0.0f  /* 消毒期间新风阀全关：不往室外排、也不稀释 */
#define OZ_SAN_EXH_PCT      0.0f  /* 排风阀全关：同上 */
#define OZ_SAN_RET_PCT    100.0f  /* 回风阀全开：形成 机组→房间→回风→机组 闭合回路 */
#define OZ_SAN_SEAL_TIMEOUT_S 90  /* 关阀 + 起风机留 90 s（阀全行程 60 s，风机启动另需时间） */
/* 消毒浓度闭环：50 g/h 发生器 + 600 m³ 房间，理论 20 ppm 需 25.7 g（31 min），
   扣滤材与表面分解实际约 45~60 min 到浓。所以不能按时间开环投——4 倍产量照旧定时
   会冲到 30 ppm 以上，腐蚀 HEPA 密封胶与铜件。改为按 OZ-101 实测控发生器启停。 */
#define OZ_TARGET_PPM      20.0f  /* 目标浓度 */
#define OZ_HYST_PPM         2.0f  /* 滞环：掉到 18 补投，到 22 停投 */
#define OZ_HOLD_SEC        3600   /* 达标（>=18 ppm）累计维持 60 min 才算消毒完成 */
#define OZ_SAN_TIMEOUT_S   10800  /* 总超时 3 h 仍未达标 → 转故障（发生器衰减/泄漏/传感器坏） */
#define VFD_FB_TIMEOUT_S    10    /* 启动 10 s 无运行反馈 → E-101 */
#define VFD_FAULT_DEBOUNCE   3    /* 变频器故障 3 拍确认 */
#define FREEZE_LIMIT_C     2.0f   /* 盘管 <2 ℃ 判防冻 */
#define COIL_HOT_LIMIT_C  60.0f   /* 加热上限保护 */
