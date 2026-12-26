/* mb.cpp —— Modbus 协议处理 + 寄存器表 + 485 传感器轮询 */
#include "mb.h"
#include "auth.h"
#include "cfg.h"
#include "io.h"
#include "sim.h"

/* ---------- 点表顺序 → 内部枚举顺序 的映射 ----------
   docs/点表.csv 的 DI 顺序是：01 VFD-FB / 02 VFD-FAULT / 03 FRZ / 04 FS-101 /
   05 FD / 06 LS / 07 ES / 08 OZ-102 / 09 FS-201 / 10~12 冷机 / 13 热泵模式 /
   14 PS-101 / 15 PMP-101。内部枚举把 FS-201 放在第 5 位，所以必须映射，
   不能直接 DI(i)——这是最容易错的地方。 */
static const uint8_t MB_DI_MAP[DI_COUNT] = {
  DI_VFD_FB, DI_VFD_FAULT, DI_FRZ101, DI_FS101, DI_FD101,
  DI_LS101, DI_ES101, DI_OZ102, DI_FS201,
  DI_CH01_RUN, DI_CH02_RUN, DI_CH03_RUN, DI_HP01_MODE, DI_PS101, DI_PMP101
};

static uint16_t hr[MB_HR_SIZE];

/* Modbus 报文里的地址是 0-based（40001 在报文里就是 0）。
   40301~40364 正好落在 hr[300..363]，直接索引；
   90400~90403 的 0-based 地址是 50399~50402，超出 hr[] 范围，
   映射到 hr[400..403] 这块尾部保留区，免得为四个寄存器把数组开到 5 万。 */
static const uint16_t AUTH_HR_BASE = 50399;   /* 90400 − 40001 */
static const uint8_t  AUTH_HR_N    = 100;     /* 90400~90499 全部映射到 slot 400~499 */
static const uint16_t AUTH_SLOT    = 400;

static int mapHr(uint16_t a) {
  if (a < MB_HR_SIZE) return (int)a;
  if (a >= AUTH_HR_BASE && a < AUTH_HR_BASE + AUTH_HR_N)
    return (int)(AUTH_SLOT + (a - AUTH_HR_BASE));
  return -1;
}
static uint16_t heartbeat = 0;
static uint32_t hbMs = 0;

/* ---------- CRC16 (Modbus) ---------- */
uint16_t mbCrc16(const uint8_t* buf, uint16_t len) {
  uint16_t crc = 0xFFFF;
  for (uint16_t i = 0; i < len; i++) {
    crc ^= buf[i];
    for (uint8_t b = 0; b < 8; b++)
      crc = (crc & 1) ? ((crc >> 1) ^ 0xA001) : (crc >> 1);
  }
  return crc;
}

void mbBegin() {
  memset(hr, 0, sizeof(hr));
  hr[AUTH_SLOT + 3] = 0x0100;     /* HR-90403 固件版本 v1.0.0（主.次.修订） */
  for (uint8_t i = 0; i < AI_COUNT; i++) simPutAiRaw(i, 0x8000);

#if MB_RTU_SLAVE
  Serial1.begin(MB_BAUD, SERIAL_8N1, PIN_485_RX, PIN_485_TX);
  pinMode(PIN_485_DE, OUTPUT);
  digitalWrite(PIN_485_DE, LOW);
#else
  Serial1.begin(MB_BAUD, SERIAL_8N1, PIN_485_RX, PIN_485_TX);
  pinMode(PIN_485_DE, OUTPUT);
  digitalWrite(PIN_485_DE, LOW);
#endif
}

uint16_t mbHr(uint16_t offset) { return offset < MB_HR_SIZE ? hr[offset] : 0; }
void mbSetHr(uint16_t offset, uint16_t v) { if (offset < MB_HR_SIZE) hr[offset] = v; }

void mbSetStatus(uint8_t state, uint8_t season) {
  hr[MB_HR_BASE + 0] = state;
  hr[MB_HR_BASE + 1] = season;
}
void mbSetAlarmWords(uint16_t w1, uint16_t w2, uint8_t unacked) {
  hr[MB_HR_BASE + 2] = w1;
  hr[MB_HR_BASE + 3] = w2;
  hr[MB_HR_BASE + 4] = unacked;
}
uint8_t mbTakeCommand() {
  uint8_t c = (uint8_t)hr[MB_HR_BASE + 5];
  hr[MB_HR_BASE + 5] = 0;
  return c;
}

/* ---------- 把各个值刷进寄存器 ---------- */
static void refreshRegs() {
  uint32_t now = millis();
  if (now - hbMs >= 500) { hbMs = now; heartbeat++; }

  /* 反馈：×0.1 */
  auto put10 = [](uint16_t off, float v) {
    if (isnan(v)) { hr[off] = 0x8000; return; }
    long x = lround(v * 10.0f);
    if (x < -32768) x = -32768;
    if (x > 32767) x = 32767;
    hr[off] = (uint16_t)(int16_t)x;
  };
  put10(MB_HR_BASE + 6,  AOState(AO_VFD101));
  put10(MB_HR_BASE + 7,  AOState(AO_TV101));
  put10(MB_HR_BASE + 8,  AOState(AO_TV102));
  put10(MB_HR_BASE + 9,  AOState(AO_HV101));
  put10(MB_HR_BASE + 10, AOState(AO_FV102));
  put10(MB_HR_BASE + 11, AOState(AO_FV101));
  put10(MB_HR_BASE + 12, AOState(AO_FV103));

  hr[MB_HR_BASE + 18] = heartbeat;                       /* HR-40319 */
  hr[MB_HR_BASE + 19] = simModeOn() ? 1 : 0;             /* HR-40320 回显 */
  hr[MB_HR_BASE + 20] = simForceOn() ? 1 : 0;            /* HR-40321 回显 */
  hr[MB_HR_BASE + 22] = simModeOn() ? 1 : 0;             /* HR-40323 来源 */

  /* 仿真表双向同步：Modbus 写进来的值要能到 sim，界面写的也要能读到 */
  for (uint8_t i = 0; i < AI_COUNT; i++) hr[MB_HR_BASE + 29 + i] = simAiRaw(i);
  for (uint8_t i = 0; i < DI_COUNT; i++) hr[MB_HR_BASE + 49 + i] = simDiRaw(i);
}

/* ---------- 写权限（这一层才是真正的门） ----------

   界面里的角色常量只能决定按钮显不显示，谁都拦不住直连 502 的报文。
   所以每一个写操作在落到寄存器之前都要过这里，不通过直接回 Modbus 异常 01。

   分级：
     操作员  40306 命令、40314~40316 三个设定值
     工程师  40320~40322 仿真/强制、40330~40364 仿真值、90413/90414 改 PIN、90450 组态固化
     任何人  90401 令牌（校验）、90410 登录（试 PIN）、90412 登出
     只读    其余全部——包括所有反馈、报警、状态

   返回：0 = 允许；1 = 需要登录；2 = 权限不足
*/
static uint8_t needRoleFor(uint16_t off) {
  if (off == MB_HR_BASE + 5) return ROLE_OP;                  /* 40306 命令 */
  if (off >= MB_HR_BASE + 13 && off <= MB_HR_BASE + 15) return ROLE_OP;  /* 40314~40316 设定值 */

  if (off >= MB_HR_BASE + 19 && off <= MB_HR_BASE + 21) return ROLE_ENG; /* 40320~40322 */
  if (off >= MB_HR_BASE + 29 && off <  MB_HR_BASE + 29 + AI_COUNT) return ROLE_ENG;
  if (off >= MB_HR_BASE + 49 && off <  MB_HR_BASE + 49 + DI_COUNT) return ROLE_ENG;

  if (off == 413 || off == 414) return ROLE_ENG;              /* 90413/90414 改 PIN */
  if (off == 450) return ROLE_ENG;                            /* 90450 组态固化 */
  if (off >= 421 && off <= 436) return ROLE_ENG;               /* 90421~90436 组态草稿 */
  if (off == 440 || off == 441) return ROLE_ENG;               /* 能力位图 */

  return 0xFF;                                                /* 只读 */
}

/* 这些入口自己管权限（登录/令牌/登出），不走 needRoleFor 的通用判定 */
static bool specialIsEntry(uint16_t off) {
  return off == 401 || off == 410 || off == 411 || off == 412 || off == 414 || off == 450;
}

/* 远程写 DO 是否放行：
   运行中 DO 由状态机独占，远程直写线圈等于绕过全部联锁。只有仿真模式开启时
   才允许写，且仍需工程师会话。仿真开关本身就要工程师会话才能开。 */
static bool doRemoteAllowed() {
  if (!simModeOn()) return false;
  return authAllow(ROLE_ENG);
}

/* 特殊入口：返回 true 表示已处理（不需要再走普通写） */
static bool specialWrite(uint16_t off, uint16_t v) {
  if (off == 401) {                 /* HR-90401 令牌 */
    authPresentToken(v);
    return true;
  }
  if (off == 410) {                 /* HR-90410 登录 */
    authLogin(v);
    hr[410] = 0;                    /* 读回恒 0，不把 PIN 留在寄存器里 */
    return true;
  }
  if (off == 411) return true;      /* 90411 剩余秒只读，写无效但不报错 */
  if (off == 412) {                 /* HR-90412 登出 */
    if (v) authLogout();
    hr[412] = 0;
    return true;
  }
  if (off == 414) {                 /* HR-90414 改 PIN：配合 90413 给目标角色 */
    uint8_t target = (uint8_t)(hr[413] ? hr[413] : ROLE_OP);
    authSetPin(target, v);
    hr[414] = 0;
    hr[413] = 0;
    return true;
  }
  if (off == 450) {                 /* HR-90450 组态固化 */
    if (v) cfgCommit();
    hr[450] = 0;
    return true;
  }
  return false;
}

/* ---------- 写寄存器的副作用 ---------- */
static void onHrWrite(uint16_t offset, uint16_t v) {
  if (specialWrite(offset, v)) return;

  uint8_t need = needRoleFor(offset);
  if (need == 0xFF) return;                     /* 只读寄存器：静默忽略，不回错（见下方说明） */
  if (!authAllow(need)) return;                 /* 未登录或权限不足：丢弃 */

  /* 仿真表：写进 sim */
  if (offset >= MB_HR_BASE + 29 && offset < MB_HR_BASE + 29 + AI_COUNT) {
    simPutAiRaw(offset - (MB_HR_BASE + 29), v);
    return;
  }
  if (offset >= MB_HR_BASE + 49 && offset < MB_HR_BASE + 49 + DI_COUNT) {
    simPutDiRaw(offset - (MB_HR_BASE + 49), (uint8_t)(v ? 1 : 0));
    return;
  }

  switch (offset) {
    case MB_HR_BASE + 19:   /* HR-40320 模拟模式 */
      simSetMode(v != 0);
      hr[offset] = simModeOn() ? 1 : 0;
      break;
    case MB_HR_BASE + 20:   /* HR-40321 强制使能 */
      simSetForce(v != 0);
      hr[offset] = simForceOn() ? 1 : 0;
      break;
    case MB_HR_BASE + 21:   /* HR-40322 强制清除 */
      if (v) { simClearAll(); hr[offset] = 0; }
      break;
    case MB_HR_BASE + 5:    /* HR-40306 控制命令：保持值，等状态机取走 */
      hr[offset] = v;
      break;
    default:
      hr[offset] = v;       /* 设定值等：写保护在状态机层判 HR-90402 */
      break;
  }
}

/* ---------- PDU 处理（TCP 与 RTU 共用） ---------- */
uint8_t mbHandlePdu(const uint8_t* pdu, uint8_t len, uint8_t* resp) {
  if (len < 2) return 0;
  uint8_t fn = pdu[0];

  auto exc = [&](uint8_t code) -> uint8_t {
    resp[0] = fn | 0x80; resp[1] = code; return 2;
  };

  switch (fn) {
    /* ---- 01 读线圈 / 02 读离散输入 ---- */
    case 0x01:
    case 0x02: {
      if (len < 4) return exc(0x03);
      uint16_t start = (pdu[1] << 8) | pdu[2];
      uint16_t count = (pdu[3] << 8) | pdu[4];
      uint16_t total = (fn == 0x01) ? DO_COUNT : DI_COUNT;
      if (count == 0 || count > 2000 || start + count > total) return exc(0x02);
      uint8_t bytes = (count + 7) / 8;
      resp[0] = fn; resp[1] = bytes;
      memset(resp + 2, 0, bytes);
      for (uint16_t i = 0; i < count; i++) {
        bool bit = (fn == 0x01) ? DOState(start + i) : DI(MB_DI_MAP[start + i]);
        if (bit) resp[2 + i / 8] |= (1 << (i % 8));
      }
      return 2 + bytes;
    }

    /* ---- 03 读保持寄存器 / 04 读输入寄存器 ---- */
    case 0x03:
    case 0x04: {
      if (len < 4) return exc(0x03);
      uint16_t start = (pdu[1] << 8) | pdu[2];
      uint16_t count = (pdu[3] << 8) | pdu[4];
      if (count == 0 || count > 125) return exc(0x03);
      if (fn == 0x03) {
        for (uint16_t i = 0; i < count; i++)
          if (mapHr(start + i) < 0) return exc(0x02);   /* 有一段越界就整帧拒 */
      } else {
        if (start >= AI_COUNT || start + count > AI_COUNT) return exc(0x02);
      }
      resp[0] = fn; resp[1] = count * 2;
      for (uint16_t i = 0; i < count; i++) {
        uint16_t v;
        if (fn == 0x03) {
          v = hr[mapHr(start + i)];
        } else {
          float a = AI(start + i);
          long x = isnan(a) ? -32768 : lround(a * 10.0f);
          if (x < -32768) x = -32768;
          if (x > 32767) x = 32767;
          v = (uint16_t)(int16_t)x;
        }
        resp[2 + i * 2] = (uint8_t)(v >> 8);
        resp[3 + i * 2] = (uint8_t)(v & 0xFF);
      }
      return 2 + count * 2;
    }

    /* ---- 05 写单线圈 ---- */
    case 0x05: {
      if (len < 4) return exc(0x03);
      uint16_t addr = (pdu[1] << 8) | pdu[2];
      uint16_t val = (pdu[3] << 8) | pdu[4];
      if (addr >= DO_COUNT) return exc(0x02);
      if (val != 0xFF00 && val != 0x0000) return exc(0x03);
      if (!doRemoteAllowed()) return exc(0x01);
      DO(addr, val == 0xFF00);
      memcpy(resp, pdu, 5);
      return 5;
    }

    /* ---- 06 写单保持寄存器 ---- */
    case 0x06: {
      if (len < 4) return exc(0x03);
      uint16_t addr = (pdu[1] << 8) | pdu[2];
      uint16_t val = (pdu[3] << 8) | pdu[4];
      int off = mapHr(addr);
      if (off < 0) return exc(0x02);
      /* 需要写入权限的寄存器，权限不够直接回异常，让主站看得见"被拒"而不是以为写成功 */
      if (needRoleFor((uint16_t)off) == 0xFF && !specialIsEntry((uint16_t)off))
        return exc(0x02);                       /* 只读寄存器：必须让主站知道写不进去 */
      if (needRoleFor((uint16_t)off) != 0xFF && !specialIsEntry((uint16_t)off)
          && !authAllow(needRoleFor((uint16_t)off))) return exc(0x01);
      onHrWrite((uint16_t)off, val);
      memcpy(resp, pdu, 5);
      return 5;
    }

    /* ---- 15 写多线圈 ---- */
    case 0x0F: {
      if (len < 6) return exc(0x03);
      uint16_t start = (pdu[1] << 8) | pdu[2];
      uint16_t count = (pdu[3] << 8) | pdu[4];
      if (count == 0 || start + count > DO_COUNT) return exc(0x02);
      if (!doRemoteAllowed()) return exc(0x01);
      for (uint16_t i = 0; i < count; i++)
        DO(start + i, (pdu[6 + i / 8] >> (i % 8)) & 1);
      memcpy(resp, pdu, 5);
      return 5;
    }

    /* ---- 16 写多保持寄存器 ---- */
    case 0x10: {
      if (len < 6) return exc(0x03);
      uint16_t start = (pdu[1] << 8) | pdu[2];
      uint16_t count = (pdu[3] << 8) | pdu[4];
      if (count == 0) return exc(0x02);
      /* 整段只鉴权一次：取最高所需角色，避免每个寄存器重复 authAllow 反复续期 */
      uint8_t need = 0; bool hasReadOnly = false;
      for (uint16_t i = 0; i < count; i++) {
        int o = mapHr(start + i);
        if (o < 0) return exc(0x02);
        uint8_t r = needRoleFor((uint16_t)o);
        if (r == 0xFF && !specialIsEntry((uint16_t)o)) hasReadOnly = true;
        if (r != 0xFF && !specialIsEntry((uint16_t)o) && r > need) need = r;
      }
      if (hasReadOnly) return exc(0x02);
      if (need && !authAllow(need)) return exc(0x01);
      for (uint16_t i = 0; i < count; i++) {
        uint16_t v = (pdu[6 + i * 2] << 8) | pdu[7 + i * 2];
        onHrWrite(mapHr(start + i), v);
      }
      memcpy(resp, pdu, 5);
      return 5;
    }

    default:
      return exc(0x01);
  }
}

/* ---------- 485 传感器轮询（本机作主站） ---------- */
#if !MB_RTU_SLAVE
struct SensorJob {
  uint8_t  slave;
  uint8_t  aiIdx;
  uint16_t reg;
};

static const SensorJob JOBS[] = {
  { SENSOR_HT101, AI_HT101, 0x0001 },   /* 温湿度表：reg0=温度×10, reg1=湿度×10，只要湿度 */
  { SENSOR_HT102, AI_HT102, 0x0001 },
  { SENSOR_ST103, AI_ST103, 0x0000 },
  { SENSOR_HT103, AI_HT103, 0x0000 },
  { SENSOR_OZ101, AI_OZ101, 0x0000 },
  { SENSOR_TT201, AI_TT201, 0x0000 },   /* 1# 冷机出水温度 */
  { SENSOR_TT202, AI_TT202, 0x0000 },   /* 2# 冷机出水温度 */
  { SENSOR_TT203, AI_TT203, 0x0000 },   /* 市政热水供水 */
  { SENSOR_TT204, AI_TT204, 0x0000 },   /* 热水回水 */
};
static const uint8_t JOB_N = sizeof(JOBS) / sizeof(JOBS[0]);

static uint8_t  jobCursor = 0;
static uint32_t jobMs = 0;
static uint8_t  failCnt[16] = { 0 };

/* 发一帧 03 读寄存器，等回应。超时 300 ms。 */
static bool readSlave(uint8_t slave, uint16_t reg, uint16_t* out) {
  uint8_t req[8] = { slave, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, 0, 1, 0, 0 };
  uint16_t crc = mbCrc16(req, 6);
  req[6] = (uint8_t)(crc & 0xFF);
  req[7] = (uint8_t)(crc >> 8);

  digitalWrite(PIN_485_DE, HIGH);
  Serial1.write(req, 8);
  Serial1.flush();
  digitalWrite(PIN_485_DE, LOW);

  uint8_t resp[7];
  uint8_t got = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < 300 && got < 7) {
    if (Serial1.available()) resp[got++] = Serial1.read();
  }
  if (got < 7 || resp[0] != slave || resp[1] != 0x03) return false;
  uint16_t c = mbCrc16(resp, 5);
  if (resp[5] != (uint8_t)(c & 0xFF) || resp[6] != (uint8_t)(c >> 8)) return false;
  *out = (resp[3] << 8) | resp[4];
  return true;
}
#endif

void mbPoll() {
  refreshRegs();

#if !MB_RTU_SLAVE
  uint32_t now = millis();
  if (now - jobMs >= 400 && JOB_N > 0) {
    jobMs = now;
    const SensorJob& j = JOBS[jobCursor];
    uint16_t raw = 0;
    bool ok = readSlave(j.slave, j.reg, &raw);
    if (ok) failCnt[jobCursor] = 0;
    else if (failCnt[jobCursor] < 255) failCnt[jobCursor]++;

    /* 连续 3 次失败才判掉线，避免单次干扰就让读数跳 NAN */
    ioSetAi485(j.aiIdx, ok ? raw / 10.0f : NAN, ok || failCnt[jobCursor] < 3);

    jobCursor = (jobCursor + 1) % JOB_N;
  }
#endif
}

/* ---------- RTU 从站帧解析（MB_RTU_SLAVE=1 时才用） ---------- */
void mbRtuFeed(const uint8_t* buf, uint8_t len) {
  if (len < 4) return;
  if (buf[0] != MB_SLAVE_ID) return;
  uint16_t crc = mbCrc16(buf, len - 2);
  if (buf[len - 2] != (uint8_t)(crc & 0xFF) || buf[len - 1] != (uint8_t)(crc >> 8)) return;

  uint8_t resp[300];
  uint8_t rlen = mbHandlePdu(buf + 1, len - 3, resp);
  if (!rlen) return;

  uint8_t frame[302];
  frame[0] = MB_SLAVE_ID;
  memcpy(frame + 1, resp, rlen);
  uint16_t c = mbCrc16(frame, rlen + 1);
  frame[rlen + 1] = (uint8_t)(c & 0xFF);
  frame[rlen + 2] = (uint8_t)(c >> 8);

  digitalWrite(PIN_485_DE, HIGH);
  Serial1.write(frame, rlen + 3);
  Serial1.flush();
  digitalWrite(PIN_485_DE, LOW);
}
