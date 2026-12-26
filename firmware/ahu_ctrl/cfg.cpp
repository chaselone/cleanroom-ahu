#include "cfg.h"
#include "mb.h"
#include "auth.h"
#include <Preferences.h>

/* 寄存器区（0-based offset，与 mb.h 的 slot 对应）
     HR-90420 ver
     HR-90421..90436  dim[0..15]
     HR-90440/90441   caps lo / hi
     HR-90450         固化请求（写 1）
     HR-90451         固化结果码（CFG_OK / CFG_E_*，只读回显） */
#define R_VER     420
#define R_DIM     421
#define R_CAPLO   440
#define R_CAPHI   441
#define R_COMMIT  450
#define R_RESULT  451

static Preferences prefs;
static uint8_t  dim[CFG_DIM_N];
static uint16_t capsLo = 0, capsHi = 0;
static uint16_t ver = 1;
static uint8_t  curState = 1;   /* 默认按停机算 */
static uint8_t  lastErr = CFG_OK;

/* NVS 魔数与版本：读到魔数不对就说明 flash 损坏或旧格式，不能把全 0 当有效组态 */
#define CFG_MAGIC 0xA5C30001u

/* 出厂默认（与 hmi/js/config.js 的 default:true 项一致）：
   集中冷冻水、市政热水、蒸汽加湿、电再热、无除湿、变频 PID、冷机通讯、
   Modbus 上位、门禁联锁、过滤器压差、有臭氧、三级权限、防冻、无热回收、中型、单区 */
static const uint8_t  DEF_DIM[CFG_DIM_N] = {0,0,0,0,0,0,0,0,0,0,0,1,0,1,1,0};
static const uint16_t DEF_CAPLO =
    CAP_REHEAT | CAP_STEAM_HUM | CAP_ZONE_DP | CAP_FILTER_DP | CAP_ACCESS |
    CAP_VFD_MODBUS | CAP_BMS_MODBUS | CAP_CHILLER_COM | CAP_ROLES_3 | CAP_OZONE;
static const uint16_t DEF_CAPHI = CAP_COLD_CHW | CAP_HEAT_MUNI;

static uint16_t cfgCrc() {
  uint16_t c = 0;
  for (uint8_t i = 0; i < CFG_DIM_N; i++) c ^= ((uint16_t)dim[i] << 8);
  c ^= capsLo; c ^= capsHi;
  return c;
}

static void pushToRegs() {
  mbSetHr(R_VER, ver);
  for (uint8_t i = 0; i < CFG_DIM_N; i++) mbSetHr(R_DIM + i, dim[i]);
  mbSetHr(R_CAPLO, capsLo);
  mbSetHr(R_CAPHI, capsHi);
  mbSetHr(R_RESULT, lastErr);
}

static void writeNvs() {
  prefs.putUInt("magic", CFG_MAGIC);
  prefs.putBytes("dim", dim, CFG_DIM_N);
  prefs.putUShort("caplo", capsLo);
  prefs.putUShort("caphi", capsHi);
  prefs.putUShort("ver", ver);
  prefs.putUShort("crc", cfgCrc());
}

void cfgBegin() {
  prefs.begin("ahu-cfg", false);
  bool valid = false;
  if (prefs.getUInt("magic", 0) == CFG_MAGIC) {
    size_t n = prefs.getBytesLength("dim");
    if (n == CFG_DIM_N) {
      prefs.getBytes("dim", dim, CFG_DIM_N);
      capsLo = prefs.getUShort("caplo", DEF_CAPLO);
      capsHi = prefs.getUShort("caphi", DEF_CAPHI);
      ver    = prefs.getUShort("ver", 1);
      if (prefs.getUShort("crc", 0) == cfgCrc()) valid = true;
    }
  }
  if (!valid) {
    memcpy(dim, DEF_DIM, CFG_DIM_N);
    capsLo = DEF_CAPLO;
    capsHi = DEF_CAPHI;
    ver = 1;
    writeNvs();      /* 魔数/CRC 不对：回出厂默认并落盘，不把全 0 当有效组态运行 */
  }
  pushToRegs();
}

bool cfgCommit() {
  if (mbHr(R_COMMIT) == 0) return false;

  /* 先校验，全部通过再清请求、写 NVS。
     原来先清请求再判据，被拒时界面无法区分「被拒」和「没收到」。 */

  /* 1. 鉴权：会话有效 + 工程师 + 令牌匹配 */
  if (!authAllow(ROLE_ENG) || authToken() == 0) {
    lastErr = CFG_E_AUTH; goto reject;
  }
  /* 2. 停机态 */
  if (curState != 1) { lastErr = CFG_E_STATE; goto reject; }

  capsLo = mbHr(R_CAPLO);
  capsHi = mbHr(R_CAPHI);

  /* 3. 冷源：CHW / MODULE 不能同时；也不能一个都没选（含 NONE 位未置） */
  uint8_t coldReal = __builtin_popcount(capsHi & (CAP_COLD_CHW | CAP_COLD_MODULE));
  if (coldReal > 1) { lastErr = CFG_E_MULTI_COLD; goto reject; }
  if (coldReal == 0 && !(capsHi & CAP_COLD_NONE)) { lastErr = CFG_E_NONE_COLD; goto reject; }

  /* 4. 热源：MUNI / HP / ELEC 不能同时；也不能一个都没选 */
  uint8_t heatReal = __builtin_popcount(capsHi & (CAP_HEAT_MUNI | CAP_HEAT_HP | CAP_HEAT_ELEC));
  if (heatReal > 1) { lastErr = CFG_E_MULTI_HEAT; goto reject; }
  if (heatReal == 0 && !(capsHi & CAP_HEAT_NONE)) { lastErr = CFG_E_NONE_HEAT; goto reject; }

  /* 5. 16 维序号范围：每维选项不超过 8 项，超过 7 视为非法 */
  for (uint8_t i = 0; i < CFG_DIM_N; i++) {
    uint16_t d = mbHr(R_DIM + i);
    if (d > 7) { lastErr = CFG_E_DIM; goto reject; }
    dim[i] = (uint8_t)d;
  }

  /* 6. 落盘 + 读回比对 */
  writeNvs();
  uint8_t back[CFG_DIM_N];
  prefs.getBytes("dim", back, CFG_DIM_N);
  if (memcmp(dim, back, CFG_DIM_N) != 0) { lastErr = CFG_E_NVS; goto reject; }
  if (prefs.getUShort("crc", 0) != cfgCrc()) { lastErr = CFG_E_NVS; goto reject; }

  ver++;
  prefs.putUShort("ver", ver);
  lastErr = CFG_OK;
  mbSetHr(R_COMMIT, 0);
  pushToRegs();
  authAudit(AUD_CONFIG, authRole());
  return true;

reject:
  mbSetHr(R_COMMIT, 0);
  mbSetHr(R_RESULT, lastErr);
  return false;
}

uint16_t cfgVer()     { return ver; }
uint16_t cfgCapsLo()  { return capsLo; }
uint16_t cfgCapsHi()  { return capsHi; }
bool cfgHas(uint16_t cap) { return (capsLo & cap) != 0; }
bool cfgLocked()      { return curState != 1; }
void cfgSetState(uint8_t s) { curState = s; }
uint8_t cfgLastError() { return lastErr; }
