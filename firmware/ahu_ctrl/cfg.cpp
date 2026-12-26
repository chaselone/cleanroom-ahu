#include "cfg.h"
#include "mb.h"
#include "auth.h"
#include <Preferences.h>

/* 寄存器区（0-based offset，与 mb.h 的 slot 对应）
     HR-90420 ver
     HR-90421..90436  dim[0..15]
     HR-90440/90441   caps lo / hi
     HR-90450         固化请求（写 1） */
#define R_VER    420
#define R_DIM    421
#define R_CAPLO  440
#define R_CAPHI  441
#define R_COMMIT 450

static Preferences prefs;
static uint8_t  dim[CFG_DIM_N];
static uint16_t capsLo = 0, capsHi = 0;
static uint16_t ver = 1;
static uint8_t  curState = 1;   /* 默认按停机算 */

/* 出厂默认（与 hmi/js/config.js 的 default:true 项一致）：
   集中冷冻水、市政热水、蒸汽加湿、电再热、无除湿、变频 PID、冷机通讯、
   Modbus 上位、门禁联锁、过滤器压差、有臭氧、三级权限、防冻、无热回收、中型、单区 */
static const uint8_t  DEF_DIM[CFG_DIM_N] = {0,0,0,0,0,0,0,0,0,0,0,1,0,1,1,0};
static const uint16_t DEF_CAPLO =
    CAP_REHEAT | CAP_STEAM_HUM | CAP_ZONE_DP | CAP_FILTER_DP | CAP_ACCESS |
    CAP_VFD_MODBUS | CAP_BMS_MODBUS | CAP_CHILLER_COM | CAP_ROLES_3 | CAP_OZONE;
static const uint16_t DEF_CAPHI = CAP_COLD_CHW | CAP_HEAT_MUNI;

static void pushToRegs() {
  mbSetHr(R_VER, ver);
  for (uint8_t i = 0; i < CFG_DIM_N; i++) mbSetHr(R_DIM + i, dim[i]);
  mbSetHr(R_CAPLO, capsLo);
  mbSetHr(R_CAPHI, capsHi);
}

void cfgBegin() {
  prefs.begin("ahu-cfg", false);
  size_t n = prefs.getBytesLength("dim");
  if (n == CFG_DIM_N) {
    prefs.getBytes("dim", dim, CFG_DIM_N);
    capsLo = prefs.getUShort("caplo", DEF_CAPLO);
    capsHi = prefs.getUShort("caphi", DEF_CAPHI);
    ver    = prefs.getUShort("ver", 1);
  } else {
    memcpy(dim, DEF_DIM, CFG_DIM_N);
    capsLo = DEF_CAPLO;
    capsHi = DEF_CAPHI;
    ver = 1;
    prefs.putBytes("dim", dim, CFG_DIM_N);
    prefs.putUShort("caplo", capsLo);
    prefs.putUShort("caphi", capsHi);
    prefs.putUShort("ver", ver);
  }
  pushToRegs();
}

bool cfgCommit() {
  if (mbHr(R_COMMIT) == 0) return false;          /* 没人请求 */
  mbSetHr(R_COMMIT, 0);

  if (!authAllow(ROLE_ENG)) return false;         /* 工程师权限 */
  if (curState != 1) return false;                /* 只有停机态（ST_OFF = 1）允许 */

  /* 冷源与热源必须有且只有一个 */
  uint16_t cold = capsHi & (CAP_COLD_CHW | CAP_COLD_MODULE);
  uint16_t heat = capsHi & (CAP_HEAT_MUNI | CAP_HEAT_HP | CAP_HEAT_ELEC);
  uint8_t coldN = (cold == CAP_COLD_CHW) + (cold == CAP_COLD_MODULE);
  uint8_t heatN = (heat == CAP_HEAT_MUNI) + (heat == CAP_HEAT_HP) + (heat == CAP_HEAT_ELEC);
  if (coldN > 1 || heatN > 1) return false;       /* 多选 = 非法组合，当场拒 */

  for (uint8_t i = 0; i < CFG_DIM_N; i++) dim[i] = (uint8_t)mbHr(R_DIM + i);
  prefs.putBytes("dim", dim, CFG_DIM_N);
  prefs.putUShort("caplo", capsLo);
  prefs.putUShort("caphi", capsHi);
  ver++;
  prefs.putUShort("ver", ver);

  pushToRegs();
  authAudit(AUD_CONFIG, authRole());
  return true;
}

uint16_t cfgVer()     { return ver; }
uint16_t cfgCapsLo()  { return capsLo; }
uint16_t cfgCapsHi()  { return capsHi; }
bool cfgHas(uint16_t cap) { return (capsLo & cap) != 0; }
bool cfgLocked()      { return curState != 1; }
void cfgSetState(uint8_t s) { curState = s; }
