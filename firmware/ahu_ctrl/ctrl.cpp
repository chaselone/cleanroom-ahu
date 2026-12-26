/* ctrl.cpp —— 状态机 / 联锁 / 报警 / 调节回路 */
#include "ctrl.h"
#include "auth.h"
#include "cfg.h"
#include "io.h"
#include "sim.h"
#include "mb.h"

/* ================= 报警表 =================
   位分配一旦定下就不能改（BMS 侧按位解析）。新增报警只能往后加。 */
const AlarmDef ALARM_DEFS[] = {
  /* word 0 = HR-40303 */
  { "E-101", "送风机故障 · 已停加热加湿、关冷热阀",   1, 0, 0  },
  { "E-102", "防冻保护动作 · 热水阀保持、循环泵请求", 1, 0, 1  },
  { "E-103", "消防联动 · 停机排烟",                   1, 0, 2  },
  { "E-105", "排残超时 · 浓度未达 0.1 ppm",           2, 0, 3  },
  { "E-106", "冷源不可用 · 表冷已禁",                 2, 0, 4  },
  { "E-108", "冷热对打 · 已关热侧",                   2, 0, 5  },
  { "E-109", "纯蒸汽未就绪 · 加湿已禁",               2, 0, 6  },
  { "E-110", "消毒密闭失败 · 阀门未关严",             1, 0, 7  },
  { "E-201", "房间压差过低",                          2, 0, 8  },
  { "E-202", "送风温度超限",                          2, 0, 9  },
  { "E-203", "高效过滤器阻力高",                      2, 0, 10 },
  { "E-301", "初效过滤器堵塞",                        3, 0, 11 },
  { "E-302", "中效过滤器堵塞",                        3, 0, 12 },
  { "E-303", "送风湿度超限",                          3, 0, 13 },
  /* word 1 = HR-40304 */
  { "E-304", "传感器断线 · 对应回路已切安全默认",     2, 1, 0  },
  { "E-305", "换气次数不足",                          2, 1, 1  },
  { "E-307", "房间负压（外部空气倒灌）",              1, 1, 2  },
  { "E-401", "检修门未关 · 禁止启动",                 3, 1, 3  },
  { "E-501", "断电恢复 · 已进值班，未自动回原模式",   2, 1, 4  },
  { "E-601", "控制超时 · 风机启动 10 s 无反馈",       1, 1, 5  },
};
const uint8_t ALARM_N = sizeof(ALARM_DEFS) / sizeof(ALARM_DEFS[0]);

static bool alAct[32], alLat[32], alAck[32];

bool alarmActive(uint8_t i)  { return i < ALARM_N ? alAct[i] : false; }
bool alarmLatched(uint8_t i) { return i < ALARM_N ? alLat[i] : false; }
bool alarmAcked(uint8_t i)   { return i < ALARM_N ? alAck[i] : true; }

int8_t alarmIndexOf(const char* code) {
  for (uint8_t i = 0; i < ALARM_N; i++) if (!strcmp(ALARM_DEFS[i].code, code)) return i;
  return -1;
}

static void raise(uint8_t i) {
  if (i >= ALARM_N) return;
  if (!alAct[i]) { alAct[i] = true; alAck[i] = false; }
  alLat[i] = true;                       /* 锁存只升不降，必须人工复位 */
}
static void clearAct(uint8_t i) { if (i < ALARM_N) alAct[i] = false; }

void alarmAckAll() { for (uint8_t i = 0; i < ALARM_N; i++) if (alAct[i]) alAck[i] = true; }

void alarmResetAll() {
  for (uint8_t i = 0; i < ALARM_N; i++) {
    if (!alAct[i]) { alLat[i] = false; alAck[i] = true; }   /* 条件已消失才清锁存 */
    else alAck[i] = true;                                   /* 条件还在的只确认 */
  }
}

/* ================= 内部状态 ================= */
static uint8_t  state = ST_OFF;
static uint8_t  season = SEA_SUMMER;

/* 软相位：顺序控制用，和六态正交 */
enum Phase : uint8_t {
  PH_IDLE = 0,
  PH_START_DAMPER, PH_START_FAN, PH_RUN_OK,
  PH_STOP_VALVE,  PH_STOP_PURGE, PH_STOP_FAN,
  PH_SAN_CLOSE,   PH_SAN_GAS,    PH_PURGE_RUN
};
static uint8_t  phase = PH_IDLE;
static uint16_t phaseT = 0;        /* 相位内秒表 */

static uint16_t sanHold = 0;       /* 消毒达标累计秒（浓度维持在 18 ppm 以上的累计时长） */
static uint16_t purgeOver = 0;     /* 排残超时累计秒 */
static uint16_t ozOkT = 0;         /* 浓度连续达标秒数（OZ_CONFIRM_S=300，uint8_t 装不下） */
static uint8_t  purgeRemain = 0;   /* 排残计划剩余分钟（30 min） */

static uint16_t freezeT = 0;       /* 防冻延时计秒 */
static uint16_t vfdFbT = 0;
static uint8_t  vfdFaultT = 0;
static uint16_t chwBadT = 0;
static uint16_t steamBadT = 0;
static uint16_t dpLowT = 0;

/* 设定值（HR 可写，掉电要保，这里先用 RAM + 初值） */
static float spTemp = 20.0f;       /* 送风温度 ℃ */
static float spDP   = 10.0f;       /* 房间压差 Pa */
static float spRH   = 50.0f;       /* 送风湿度 %RH */

/* 回路积分项 */
static float iT = 0, iDP = 0, iRH = 0;

/* 上电来源：RTC 保留区能区分「首次上电」和「软复位/掉电恢复」 */
RTC_NOINIT_ATTR static uint32_t rtcMagic;
RTC_NOINIT_ATTR static uint32_t rtcState;
#define RTC_MAGIC 0xA5C3E1F7u

/* ================= 工具 ================= */
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* 设定值从 HR 读：40314 温度×0.1、40315 压差×0.1、40316 静压×0.1（静压暂留） */
static void loadSetpoints() {
  uint16_t t = mbHr(MB_HR_BASE + 13);
  if (t > 0 && t < 0x8000) spTemp = clampf(t / 10.0f, 16.0f, 26.0f);
  uint16_t d = mbHr(MB_HR_BASE + 14);
  if (d != 0 && d != 0x8000) {
    int16_t sd = (int16_t)d;
    spDP = clampf(sd / 10.0f, 5.0f, 20.0f);
  }
}

/* 风机频率指令（Hz） */
static void cmdFan(float hz) { AO(AO_VFD101, clampf(hz, 0.0f, 50.0f)); }

/* 停用所有调节输出：冷热湿阀归零（安全默认） */
static void zeroModulating() {
  AO(AO_TV101, 0); AO(AO_TV102, 0); AO(AO_HV101, 0);
  iT = iRH = 0;
}

/* 全部执行器断电：风机、臭氧、电再热三级、加湿电动阀、声光。
   电再热三级 64.5 kW 必须在这里清——故障态如果不切电再热，
   风停了还在加热，盘管干烧是真实的起火风险。 */
static void allOff() {
  zeroModulating();
  cmdFan(0);
  DO(DO_KM101, false); DO(DO_YV101, false); DO(DO_YV102, false);
  DO(DO_KM102, false); DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);
  DO(DO_HA101, false); DO(DO_HL102, false);
}

/* ================= 输入处理：安全链（最高优先级） ================= */
static bool  fire = false;         /* FD-101 火警 */
static bool  estop = false;        /* ES-101 急停 */
static bool  freeze = false;       /* 防冻（开关断 或 盘管 <2 ℃） */
static bool  vfdFault = false;     /* 变频器故障接点 */
static bool  doorOpen = false;     /* 检修门开 */
static bool  waterFlow = false;    /* 冷冻水有流 */
static bool  steamOk = true;       /* 蒸汽压力够 */
static bool  chwCold = true;       /* 冷冻水真的在制冷 */
static bool  e101Hold = false;     /* 启动超时导致的 E-101，需要显式清（否则 active 永真，故障态退不出） */

static void readInputs() {
  fire      = DI(DI_FD101);
  estop     = DI(DI_ES101);
  bool frz  = DI(DI_FRZ101);
  float spt = AI(AI_SPT101);
  /* 防冻判据：开关断开 或 盘管实测 <2 ℃。
     SPT 断线不在这里当防冻——断线由 E-304 独立报警，防冻仍看开关那条独立回路；
     拿断线去触发防冻会让一个传感器故障变成一次停机。 */
  freeze = frz || (!isnan(spt) && spt < 2.0f);
  vfdFault = DI(DI_VFD_FAULT);
  doorOpen = DI(DI_LS101);
  waterFlow = DI(DI_FS201);

  float sg = AI(AI_SG101);
  steamOk = !isnan(sg) ? (sg >= 0.2f) : false;    /* 断线按未就绪，宁可禁加湿 */

  float tw = AI(AI_TT202);
  chwCold = waterFlow && (!isnan(tw) ? (tw <= 13.0f) : false);
}

/* 安全链动作：返回 true 表示已强制接管，本拍不再跑控制逻辑。

   顺序与理由（wb 审查 §1 的修正）：
     消防 → 防冻 → 急停 → 风机故障。
   防冻排在急停之前，是因为急停的 allOff() 会把热水阀归零；盘管已经 <2 ℃ 时
   再断热水，冻裂是物理损坏。是否违背急停语义？不违背——急停要求的是「不再
   输出动力、不再加热、不再加湿、臭氧停」，而热水阀在防冻工况下是**保护性**输出：
   它靠市政热水自然循环保住盘管，不产生高温。这一点在对照表 §3 单独写明。
   风机故障也移进本函数并排在最后，避免 evaluateAlarms() 里的 zeroModulating()
   把防冻给出的 TV102=100 抹掉（L-08 的真因就在这里）。

   命中后 ctrlPoll 会跳过状态机与联锁后处理，只保留报警求值，所以这里的输出
   不会被后置逻辑改写。 */
static bool safetyChain() {
  /* ---- 消防最高：停机、关新风回风、开排风（L-23） ---- */
  if (fire) {
    raise(alarmIndexOf("E-103"));
    allOff();
    AO(AO_FV101, 0); AO(AO_FV102, 0); AO(AO_FV103, 100);
    state = ST_FAULT; phase = PH_IDLE;
    return true;
  }
  if (alAct[alarmIndexOf("E-103")]) clearAct(alarmIndexOf("E-103"));

  /* ---- 防冻（L-07）：保热水阀、关表冷与新风、停加湿与电再热、延时 60 s 停风机 ---- */
  if (freeze) {
    raise(alarmIndexOf("E-102"));
    AO(AO_TV101, 0);                       /* 关表冷，别继续冻 */
    AO(AO_TV102, 100);                     /* 热水全开，死也不关 */
    AO(AO_HV101, 0);                       /* 停加湿，冷风+湿更危险 */
    AO(AO_FV101, 0);                       /* 关新风，减少冷风进盘管 */
    DO(DO_KM102, false);                   /* 臭氧停（wb 未提，自查补：消毒中防冻会继续投臭氧） */
    DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);  /* 电再热停 */
    DO(DO_YV101, false); DO(DO_YV102, false);
    freezeT++;
    if (freezeT >= 60 || state != ST_RUN) { cmdFan(0); DO(DO_KM101, false); }
    state = ST_FAULT; phase = PH_IDLE;
    return true;
  }
  freezeT = 0;
  if (alAct[alarmIndexOf("E-102")]) clearAct(alarmIndexOf("E-102"));

  /* ---- 现场急停（L-24） ---- */
  if (estop) {
    allOff();
    if (state == ST_SANITIZE) {
      enter(ST_PURGE);                     /* L-25：残臭氧不许直接回停机 */
    } else if (state == ST_PURGE || state == ST_FAULT) {
      /* 排残不能被急停取消（否则残气留在房里）；故障态保持，等复位 */
    } else {
      /* wb §5：原来这里不改 state/phase，启动或吹扫到一半被急停，
         释放后 stepStart/stepStop 会从冻结的 phaseT 续跑，跳过剩余计时直接
         合风机。改为落到停机空闲态，释放后必须人工重新启动。 */
      state = ST_OFF; phase = PH_IDLE; phaseT = 0;
    }
    return true;
  }

  /* ---- 风机故障接点（L-09），3 拍去抖，排在防冻之后（L-08） ---- */
  if (vfdFault) {
    if (vfdFaultT < 10) vfdFaultT++;
    if (vfdFaultT >= VFD_FAULT_DEBOUNCE) {
      raise(alarmIndexOf("E-101"));
      zeroModulating();
      DO(DO_KM102, false);
      DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);
      state = ST_FAULT; phase = PH_IDLE;
      return true;
    }
  } else vfdFaultT = 0;

  return false;
}

/* ================= 状态机 ================= */
static void enter(uint8_t s);      /* 前置声明：安全链里有几处要切态 */
static void enter(uint8_t s) {
  if (s == state) return;
  state = s;
  phaseT = 0;
  switch (s) {
    case ST_OFF:
      phase = PH_IDLE; allOff();
      AO(AO_FV101, 0); AO(AO_FV102, 0); AO(AO_FV103, 0);
      DO(DO_HL102, false);
      break;
    case ST_STANDBY:
      phase = PH_RUN_OK;
      DO(DO_HL102, true);
      AO(AO_FV101, 30); AO(AO_FV102, 60); AO(AO_FV103, 20);
      cmdFan(25.0f);
      DO(DO_KM101, true);
      break;
    case ST_RUN:
      phase = PH_START_DAMPER;
      DO(DO_HL102, false);
      break;
    case ST_SANITIZE:
      phase = PH_SAN_CLOSE;
      purgeOver = 0; ozOkT = 0;
      break;
    case ST_PURGE:
      phase = PH_PURGE_RUN;
      purgeRemain = 30; purgeOver = 0; ozOkT = 0;
      break;
    case ST_FAULT:
      phase = PH_IDLE;
      zeroModulating();
      DO(DO_KM102, false);          /* 臭氧无论如何先停 */
      DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);  /* 电再热三级全切 */
      DO(DO_YV101, false); DO(DO_YV102, false);
      e101Hold = false;
      break;
  }
}

/* 启动顺序：开新风阀 10 s → 启风机 → 等反馈 10 s → 稳态 */
static void stepStart() {
  phaseT++;
  switch (phase) {
    case PH_START_DAMPER:
      AO(AO_FV101, 100); AO(AO_FV102, 20); AO(AO_FV103, 30);
      if (phaseT >= 10) { DO(DO_KM101, true); cmdFan(43.0f); phase = PH_START_FAN; phaseT = 0; vfdFbT = 0; }
      break;
    case PH_START_FAN: {
      vfdFbT++;
      if (DI(DI_VFD_FB)) { phase = PH_RUN_OK; phaseT = 0; vfdFbT = 0; clearAct(alarmIndexOf("E-601")); e101Hold = false; }
      else if (vfdFbT >= VFD_FB_TIMEOUT_S) {
        raise(alarmIndexOf("E-601"));
        raise(alarmIndexOf("E-101"));
        e101Hold = true;                 /* 由 evaluateAlarms 统一按「条件是否还在」撤 active */
        enter(ST_FAULT);
      }
      break;
    }
    default: break;
  }
}

/* 受控停机入口。
   为什么不能直接 enter(ST_OFF)：enter 里 allOff() 会立刻停风机，
   吹扫就没了。停机必须保留风机把盘管残余湿气带走，所以这里只切状态与相位，
   风机由 stepStop 按 PH_STOP_PURGE 显式维持。这是有意为之，不是绕过。 */
static void startStop() {
  state = ST_OFF; phase = PH_STOP_VALVE; phaseT = 0;
  iT = iRH = 0;
}

/* 停止顺序：关调节阀 2 s → 吹扫 30 s（风机保持 43 Hz）→ 停风机 → 关阀 */
static void stepStop() {
  phaseT++;
  switch (phase) {
    case PH_STOP_VALVE:
      zeroModulating();
      if (phaseT >= 2) { phase = PH_STOP_PURGE; phaseT = 0; }
      break;
    case PH_STOP_PURGE:
      zeroModulating();
      /* 吹扫必须真有风。原来依赖「上一态是运行、43 Hz 还没被改」这种巧合，
         从值班停机或急停后就不成立，所以每拍显式给。 */
      DO(DO_KM101, true); cmdFan(43.0f);
      DO(DO_KM102, false); DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);
      if (phaseT >= 30) { phase = PH_STOP_FAN; phaseT = 0; DO(DO_KM101, false); cmdFan(0); }
      break;
    case PH_STOP_FAN:
      if (phaseT >= 3) {
        allOff();
        AO(AO_FV101, 0); AO(AO_FV102, 0); AO(AO_FV103, 0);
        DO(DO_HL102, false);
        phase = PH_IDLE; phaseT = 0;        /* state 已经是 ST_OFF，enter() 会因同态直接返回 */
      }
      break;
    default: break;
  }
}

/* 消毒：关阀密闭最多 60 s → 投臭氧 60 min → 转排残 */
static void stepSanitize() {
  phaseT++;
  if (phase == PH_SAN_CLOSE) {
    DO(DO_KM102, false);            /* 阀没关严、风机没转起来之前绝不投臭氧（L-16） */
    DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);  /* 密闭期间不许加热 */
    /* 密闭 = 新风/排风关 + 回风全开 + 送风机低速运行。
       风机不能停：臭氧必须靠风机送到房间再经回风回来，停了就只在发生器附近打转。 */
    AO(AO_FV101, OZ_SAN_NEWFAN_PCT);
    AO(AO_FV103, OZ_SAN_EXH_PCT);
    AO(AO_FV102, OZ_SAN_RET_PCT);
    cmdFan(OZ_SAN_FAN_HZ);
    DO(DO_KM101, true);
    zeroModulating();
    bool sealed = posOf(AO_FV101) == 0 && posOf(AO_FV103) == 0 && posOf(AO_FV102) >= 90
                  && AOState(AO_VFD101) >= OZ_SAN_FAN_HZ - 0.5f
                  && DI(DI_VFD_FB);      /* 风机真转起来（硬反馈），不是只给了频率 */
    if (sealed) { phase = PH_SAN_GAS; phaseT = 0; sanHold = 0; clearAct(alarmIndexOf("E-110")); }
    else if (phaseT > OZ_SAN_SEAL_TIMEOUT_S) {
      raise(alarmIndexOf("E-110"));
      enter(ST_FAULT);
    }
    return;
  }

  if (phase == PH_SAN_GAS) {
    /* 每拍重申阀位与风机：stepSanitize 之外没人改，但停机段/联锁可能在前一拍动过 */
    AO(AO_FV101, OZ_SAN_NEWFAN_PCT);
    AO(AO_FV103, OZ_SAN_EXH_PCT);
    AO(AO_FV102, OZ_SAN_RET_PCT);
    cmdFan(OZ_SAN_FAN_HZ);
    DO(DO_KM101, true);
    DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);

    /* 风机停了还继续投臭氧 = 往不流动的风管里灌毒气，房间拿不到、机组里越积越浓 */
    if (!DI(DI_VFD_FB)) {
      DO(DO_KM102, false);
      raise(alarmIndexOf("E-110"));
      enter(ST_FAULT);
      return;
    }

    /* 按实测浓度闭环控发生器，不按时间开环投。
       50 g/h 对 600 m³ 理论 31 min 就到 20 ppm，再投会冲到 30 ppm 以上，
       滤材、密封胶、铜件都受不了。滞环 18~22 ppm 之间补投 / 停投。
       拿不到浓度就一律停投——宁可消毒失败，不可盲投。 */
    float oz = AI(AI_OZ101);
    bool ozBad = isnan(oz);
    bool needGas;
    if (ozBad)                            needGas = false;                                   /* 没数据不投 */
    else if (oz < OZ_TARGET_PPM - OZ_HYST_PPM)  needGas = true;                             /* 低于 18 补投 */
    else if (oz >= OZ_TARGET_PPM + OZ_HYST_PPM) needGas = false;                            /* 到 22 停投 */
    else                                  needGas = DOState(DO_KM102);                     /* 带内保持，不在阈值上抖 */
    DO(DO_KM102, needGas);

    /* 达到下阈值才累计维持时间；掉出去只暂停累计，不清零 */
    if (!ozBad && oz >= OZ_TARGET_PPM - OZ_HYST_PPM && sanHold < OZ_HOLD_SEC) sanHold++;

    if (phaseT >= OZ_SAN_TIMEOUT_S) {     /* 3 h 还没攒够：发生器衰减 / 漏气 / 传感器坏 */
      DO(DO_KM102, false);
      raise(alarmIndexOf("E-110"));
      enter(ST_FAULT);
      return;
    }
    if (sanHold >= OZ_HOLD_SEC) {         /* 浓度维持满 60 min → 消毒完成 */
      DO(DO_KM102, false);
      enter(ST_PURGE);
    }
  }
}

/* 排残：新风全开 + 排风全开 + 风机 50 Hz（L-18） */
/* 排残完成判据（L-18/L-19/L-20/L-21 统一口径）：
   计划 30 min 走完 **且** 实测连续 OZ_CONFIRM_S 达标 **且** 冗余开关不报警。
   断线一律不达标。stepPurge 与「用户按停止」共用这一个函数，避免两处判据不一致
   （wb §2 指出的：手动停止缺 purgeRemain==0，能绕过 30 min 计划排残）。 */
static bool purgeReady() {
  if (purgeRemain > 0) return false;
  float oz = AI(AI_OZ101);
  if (isnan(oz) || oz >= 0.1f) return false;
  if (DI(DI_OZ102)) return false;
  return ozOkT >= OZ_CONFIRM_S;
}

static void stepPurge() {
  DO(DO_KM102, false);
  DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);  /* 排残期间不许加热 */
  AO(AO_FV101, 100); AO(AO_FV103, 100); AO(AO_FV102, 0);
  DO(DO_KM101, true); cmdFan(50.0f);
  zeroModulating();

  float oz = AI(AI_OZ101);
  bool ozoneOk = DI(DI_OZ102);       /* 冗余开关：闭合表示仍 >0.1 ppm */

  /* 放行判据：实测 <0.1 且冗余开关不报警，连续 OZ_CONFIRM_S 拍（L-20）
     断线一律按未达标（L-21） */
  if (!isnan(oz) && oz < 0.1f && !ozoneOk) { if (ozOkT < 65535) ozOkT++; }
  else ozOkT = 0;

  phaseT++;
  if (purgeRemain > 0) {                 /* 先走完 30 min 计划排残 */
    if (phaseT >= 60) { phaseT = 0; purgeRemain--; }
    return;
  }
  {
    purgeOver++;
    if (purgeReady()) {
      clearAct(alarmIndexOf("E-105"));
      enter(ST_STANDBY);
      return;
    }
    if (purgeOver % 300 == 0) raise(alarmIndexOf("E-105"));   /* 每 5 min 提醒一次 */
    if (purgeOver > 7200) { raise(alarmIndexOf("E-105")); enter(ST_FAULT); }   /* 2 h 转故障 */
  }
}

/* ================= 调节回路 ================= */
static void loopTemp() {
  float pv = AI(AI_ST102);
  if (isnan(pv)) { AO(AO_TV101, 0); AO(AO_TV102, 0); iT = 0; return; }   /* 断线走安全默认 */

  float e = spTemp - pv;
  iT = clampf(iT + e * 0.02f, -60.0f, 60.0f);
  float u = e * 3.0f + iT;              /* 比例 3 %/K，积分慢，够稳 */

  if (u >= 0) {                          /* 需要降温 → 表冷阀 */
    AO(AO_TV102, 0);
    AO(AO_TV101, clampf(u * 2.0f, 0, 100));
  } else {                               /* 需要升温 → 热水阀 */
    AO(AO_TV101, 0);
    AO(AO_TV102, clampf(-u * 2.0f, 0, 100));
  }

  /* 电再热分级：热水阀到顶还差 1 K 以上才投，避免频繁投切 */
  float shortfall = spTemp - pv;
  int lvl = 0;
  if (season == SEA_WINTER || season == SEA_TRANSITION) {
    if (shortfall > 1.0f) lvl = 1;
    if (shortfall > 2.0f) lvl = 2;
    if (shortfall > 3.5f) lvl = 3;
  }
  if (!cfgHas(CAP_REHEAT)) { DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false); return; }
  DO(DO_KM103, lvl >= 1); DO(DO_KM104, lvl >= 2); DO(DO_KM105, lvl >= 3);
}

static void loopHumid() {
  if (!cfgHas(CAP_STEAM_HUM)) { AO(AO_HV101, 0); iRH = 0; return; }   /* 没配蒸汽加湿就别给阀 */
  float pv = AI(AI_HT102);
  if (isnan(pv)) { AO(AO_HV101, 0); iRH = 0; return; }
  float e = spRH - pv;
  iRH = clampf(iRH + e * 0.01f, -40.0f, 40.0f);
  float u = e * 2.0f + iRH;
  if (u <= 0) { AO(AO_HV101, 0); return; }
  /* 加湿阀最小开度 5 %（L-06）：开了就不许给 1 % 这种残值，干蒸汽管会积水 */
  AO(AO_HV101, clampf(u * 2.0f, 5.0f, 100.0f));
}

static void loopDP() {
  if (!cfgHas(CAP_ZONE_DP)) return;                                  /* 没配分区压差就不动风阀 */
  float pv = AI(AI_PDT101);
  if (isnan(pv)) return;                 /* 压差断线：保持当前阀位，不动 */
  float e = spDP - pv;
  iDP = clampf(iDP + e * 0.02f, -50.0f, 50.0f);
  float u = e * 2.0f + iDP;
  /* 回风阀关小升压，排风阀开大泄压 */
  AO(AO_FV102, clampf(78.0f - u, 20.0f, 95.0f));
  AO(AO_FV103, clampf(25.0f - u * 0.6f, 5.0f, 60.0f));
}

/* ================= 联锁后处理（在回路之后、下发之前） ================= */
static void interlockAfterControl() {
  float cool = AOState(AO_TV101);
  float heat = AOState(AO_TV102);
  float hum  = AOState(AO_HV101);
  bool fanOn = DOState(DO_KM101);

  /* L-31 冷源不可用：断流或回水温度高 → 表冷归零（只在运行态判）
     wb §3：这条必须排在 L-01 之前。否则 cool>heat 且冷源失效时，
     L-01 先按「保留大的」把热水阀关掉，L-31 再把表冷阀关掉，两阀全关，
     本来该保留的热侧被误杀。 */
  if (state == ST_RUN || state == ST_STANDBY) {
    if (!chwCold) {
      if (chwBadT < 600) chwBadT++;
      if (chwBadT >= 60) {
        if (cool > 0) { AO(AO_TV101, 0); cool = 0; }
        iT = 0;                 /* 冷源恢复瞬间不许带着饱和积分冲满开度 */
        raise(alarmIndexOf("E-106"));
      }
    } else { chwBadT = 0; clearAct(alarmIndexOf("E-106")); }
  }

  /* L-01 冷热互斥：非除湿工况不许两阀同时 >2 % */
  if (cool > 2.0f && heat > 2.0f) {
    if (cool > heat) { AO(AO_TV102, 0); heat = 0; }
    else             { AO(AO_TV101, 0); cool = 0; }
    raise(alarmIndexOf("E-108"));
  } else if (alAct[alarmIndexOf("E-108")]) {
    clearAct(alarmIndexOf("E-108"));     /* 不再对打了就撤 active，锁存留着等复位 */
  }

  /* L-03 加热禁加湿：加热阀 >70 % 时加湿阀强制 0 */
  if (heat > 70.0f && hum > 0) { AO(AO_HV101, 0); hum = 0; }

  /* L-04 风机停禁加湿 */
  if (!fanOn && hum > 0) { AO(AO_HV101, 0); hum = 0; }

  /* L-36 蒸汽未就绪禁加湿：持续 10 s */
  if (!steamOk) {
    if (steamBadT < 600) steamBadT++;
    if (steamBadT >= 10) { AO(AO_HV101, 0); raise(alarmIndexOf("E-109")); }
  } else { steamBadT = 0; clearAct(alarmIndexOf("E-109")); }

  /* 加湿与 YV-101 同步：HV-101 开度 >0 时电动阀跟随 */
  DO(DO_YV101, AOState(AO_HV101) > 0.5f);
}

/* ================= 报警求值（非安全链的那部分） ================= */
static void evaluateAlarms() {
  /* E-304 传感器断线：聚合一条 */
  bool anyBroken = false;
  for (uint8_t i = 0; i < AI_COUNT; i++) {
    if (aiBroken(i)) { anyBroken = true; break; }
    /* 485 来源的断线也要算 */
    if (AI_TABLE[i].addr == 0 && isnan(AI(i))) { anyBroken = true; break; }
  }
  if (anyBroken) raise(alarmIndexOf("E-304")); else clearAct(alarmIndexOf("E-304"));

  /* 温度/湿度超限：只在运行与值班态判。
     消毒、排残、故障态风机是停的，送风温度必然偏离设定，
     那不算故障，在那里报等于天天误报，把真报警淹掉。 */
  bool regulate = (state == ST_RUN || state == ST_STANDBY);
  float st = AI(AI_ST102);
  if (regulate && !isnan(st) && fabs(st - spTemp) > 3.0f) raise(alarmIndexOf("E-202"));
  else clearAct(alarmIndexOf("E-202"));

  float rh = AI(AI_HT102);
  if (regulate && !isnan(rh) && fabs(rh - spRH) > 10.0f) raise(alarmIndexOf("E-303"));
  else clearAct(alarmIndexOf("E-303"));

  float dp = AI(AI_PDT101);
  if (!isnan(dp)) {
    if (dp < 0) raise(alarmIndexOf("E-307")); else clearAct(alarmIndexOf("E-307"));
    if (dp < 2.0f) { if (dpLowT < 600) dpLowT++; if (dpLowT >= 30) raise(alarmIndexOf("E-201")); }
    else { dpLowT = 0; clearAct(alarmIndexOf("E-201")); }
  }

  /* 过滤器压差 */
  float g4 = AI(AI_DPT101), f8 = AI(AI_DPT102), h13 = AI(AI_DPT103);
  if (!isnan(g4)  && g4  > 150) raise(alarmIndexOf("E-301")); else clearAct(alarmIndexOf("E-301"));
  if (!isnan(f8)  && f8  > 300) raise(alarmIndexOf("E-302")); else clearAct(alarmIndexOf("E-302"));
  if (!isnan(h13) && h13 > 450) raise(alarmIndexOf("E-203")); else clearAct(alarmIndexOf("E-203"));

  /* L-13 换气次数：风量按频率推算（17840 m³/h @43 Hz，房间 600 m³）。
     这是推算值，只用于报警提示，不参与任何联锁判据。 */
  if (state == ST_RUN) {
    float hz = AOState(AO_VFD101);
    float ach = (17840.0f * (hz / 43.0f)) / 600.0f;
    if (ach < 25.0f && hz > 1.0f) raise(alarmIndexOf("E-305")); else clearAct(alarmIndexOf("E-305"));
  } else clearAct(alarmIndexOf("E-305"));

  /* L-22 检修门（禁启动的拦截在 handleCommand，这里只报警） */
  if (doorOpen) raise(alarmIndexOf("E-401")); else clearAct(alarmIndexOf("E-401"));

  /* E-101 送风机故障：接点故障或启动超时，两者任一成立即 active，
     都不成立就撤 active（锁存仍留，由人工复位清）。
     wb §4 指出的根因：这条原来只有 raise 没有 clearAct，
     active 永真 → 复位判据 anyLive 恒为假不过 → 故障态永远退不回停机。 */
  bool e101 = (vfdFault && vfdFaultT >= VFD_FAULT_DEBOUNCE) || e101Hold;
  if (e101) raise(alarmIndexOf("E-101")); else clearAct(alarmIndexOf("E-101"));

  /* 综合故障灯 + 声光：任一 level 1 或未确认的报警 */
  bool anyAlarm = false, urgent = false;
  for (uint8_t i = 0; i < ALARM_N; i++) {
    if (alAct[i] || alLat[i]) anyAlarm = true;
    if (alAct[i] && ALARM_DEFS[i].level == 1) urgent = true;
  }
  DO(DO_HL101, anyAlarm);
  DO(DO_HA101, urgent);
}

/* ================= 命令 ================= */
static void handleCommand() {
  uint8_t c = mbTakeCommand();
  if (!c) return;

  switch (c) {
    case 1:   /* 启动 */
      if (state == ST_OFF || state == ST_STANDBY) {
        /* L-22 检修门开禁止启动；防冻与消防同时拦（拒因由 E-401/E-102/E-103 体现） */
        if (doorOpen || freeze || fire) break;
        enter(ST_RUN);
      }
      break;
    case 2:   /* 停机（受控退出） */
      if (state == ST_SANITIZE) { DO(DO_KM102, false); enter(ST_PURGE); }      /* 立即关臭氧转排残 */
      else if (state == ST_PURGE) {
        /* 与 stepPurge 共用 purgeReady()：30 min 计划 + 连续达标 + 冗余不报警，缺一不可 */
        if (purgeReady()) enter(ST_STANDBY);
      }
      else if (state == ST_RUN) { startStop(); }        /* 受控停机：保留风机走 30 s 吹扫 */
      else if (state == ST_STANDBY) { enter(ST_OFF); }
      break;
    /* L-17 消毒期、L-19 排残期：除停机键外一律拒绝（下面的 case 已经按状态互斥，
       这里显式写出来是为了让审查能对号，不是空注释） */
    case 3:   /* 值班 */
      if (state == ST_OFF || state == ST_RUN) enter(ST_STANDBY);
      break;
    case 4:   /* 消毒：只能从停机进（L-15），且该机组必须配了臭氧 */
      if (state == ST_OFF && cfgHas(CAP_OZONE)) enter(ST_SANITIZE);
      break;
    case 5:   /* 复位 */
      clearAct(alarmIndexOf("E-501"));     /* 断电恢复提示是一次性事件，条件不会自己消失，复位时清 */
      alarmResetAll();
      if (state == ST_FAULT) {
        /* 只有「条件确实都不在了」才允许退出故障态。
           各条报警的 active 已由 safetyChain / evaluateAlarms 按实际条件维护，
           这里只做一次汇总判断。 */
        bool anyLive = false;
        for (uint8_t i = 0; i < ALARM_N; i++) if (alAct[i]) anyLive = true;
        if (!anyLive) { enter(ST_OFF); }
      }
      break;
    case 6:   /* 确认报警（消除声光，不改锁存） */
      alarmAckAll();
      break;
    default: break;
  }
}

/* ================= 主循环 ================= */
void ctrlBegin() {
  memset(alAct, 0, sizeof(alAct)); memset(alLat, 0, sizeof(alLat)); memset(alAck, 0, sizeof(alAck));
  season = SEA_SUMMER;
  mbSetHr(MB_HR_BASE + 13, 200);     /* 送风温度设定 20.0 ℃ */
  mbSetHr(MB_HR_BASE + 14, 100);     /* 房间压差设定 10.0 Pa */
  mbSetHr(MB_HR_BASE + 15, 6000);    /* 送风静压设定 600 Pa */

  if (rtcMagic == RTC_MAGIC) {
    /* 软复位/掉电恢复：不自动回原模式，进值班并报 E-501（L-26） */
    uint32_t prev = rtcState;
    if (prev == ST_RUN || prev == ST_STANDBY || prev == ST_SANITIZE || prev == ST_PURGE) {
      enter(ST_STANDBY);
      raise(alarmIndexOf("E-501"));
    } else {
      enter(ST_OFF);
    }
  } else {
    enter(ST_OFF);                    /* 首次上电：停机待命 */
    rtcMagic = RTC_MAGIC;
  }
  rtcState = state;
}

void ctrlPoll(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < TICK_MS) return;
  last = now;

  readInputs();
  loadSetpoints();
  handleCommand();

  bool forced = safetyChain();
  if (!forced) {
    switch (state) {
      case ST_RUN:      stepStart();   if (state == ST_RUN && phase == PH_RUN_OK) { loopTemp(); loopHumid(); loopDP(); } break;
      case ST_OFF:      if (phase != PH_IDLE) stepStop(); else allOff(); break;
      case ST_STANDBY:  AO(AO_FV101, 30); AO(AO_FV102, 60); AO(AO_FV103, 20); cmdFan(25.0f); DO(DO_KM101, true); break;
      case ST_SANITIZE: stepSanitize(); break;
      case ST_PURGE:    stepPurge();    break;
      case ST_FAULT:    zeroModulating();
                        DO(DO_KM102, false);
                        DO(DO_KM103, false); DO(DO_KM104, false); DO(DO_KM105, false);
                        DO(DO_YV101, false); DO(DO_YV102, false);
                        break;
    }
    interlockAfterControl();     /* 只在没被安全链接管时做工艺联锁 */
  }

  evaluateAlarms();              /* 报警求值必须每拍跑，安全链命中时也要亮灯 */

  /* 回写 Modbus：状态、季节、报警字、未确认数 */
  mbSetStatus(state, season);
  uint16_t w1 = 0, w2 = 0; uint8_t un = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) {
    if (!alAct[i] && !alLat[i]) continue;
    if (ALARM_DEFS[i].word == 0) w1 |= (1u << ALARM_DEFS[i].bit);
    else                         w2 |= (1u << ALARM_DEFS[i].bit);
    if (!alAck[i]) un++;
  }
  mbSetAlarmWords(w1, w2, un);

  rtcState = state;
  cfgSetState(state);              /* 组态只能在停机态固化，cfgCommit 用这个判 */
}

uint8_t ctrlState()      { return state; }
uint8_t ctrlSeason()     { return season; }
bool    ctrlInGas()      { return state == ST_SANITIZE || state == ST_PURGE; }
uint16_t ctrlAlarmWord1() { return mbHr(MB_HR_BASE + 2); }
uint16_t ctrlAlarmWord2() { return mbHr(MB_HR_BASE + 3); }

uint8_t ctrlUnacked() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) if ((alAct[i] || alLat[i]) && !alAck[i]) n++;
  return n;
}
