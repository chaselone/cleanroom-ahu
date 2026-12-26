/* sim.cpp —— 模拟测试层实现 */
#include "sim.h"

static bool    modeOn  = false;   /* HR-40320 */
static bool    forceOn = false;   /* HR-40321 */

static uint16_t aiRaw[AI_COUNT];  /* 工程值×10，0x8000 = 未设 */
static uint8_t  diRaw[DI_COUNT];
static bool     doRaw[DO_COUNT];
static float    aoRaw[AO_COUNT];

/* 不受仿真影响的点：急停、消防、防冻、变频器故障反馈。
   这几个是安全链条上的，联调时也要看真值，否则测不出问题。 */
static bool simImmune(uint8_t di) {
  return di == DI_ES101 || di == DI_FD101 || di == DI_FRZ101 || di == DI_VFD_FAULT;
}

void simBegin() {
  simClearAll();
  modeOn = false;
  forceOn = false;
}

void simClearAll() {
  for (uint8_t i = 0; i < AI_COUNT; i++) aiRaw[i] = 0x8000;
  for (uint8_t i = 0; i < DI_COUNT; i++) diRaw[i] = 0;
  for (uint8_t i = 0; i < DO_COUNT; i++) doRaw[i] = false;
  for (uint8_t i = 0; i < AO_COUNT; i++) aoRaw[i] = -1.0f;
}

void simPoll() { /* 目前无周期动作，留给以后做趋势回放 */ }

bool simModeOn()  { return modeOn; }
bool simForceOn() { return forceOn; }
void simSetMode(bool on)  { modeOn = on; }
void simSetForce(bool en) { forceOn = en; }

/* ---------- 读 ---------- */
bool simAiGet(uint8_t idx, float* out) {
  if (idx >= AI_COUNT || !forceOn) return false;
  if (aiRaw[idx] == 0x8000) return false;          /* 该路没设过，仍走实采 */
  *out = ((int16_t)aiRaw[idx]) / 10.0f;
  return true;
}

bool simDiGet(uint8_t idx, bool* out) {
  if (idx >= DI_COUNT || !forceOn) return false;
  if (simImmune(idx)) return false;                /* 安全点永远实采 */
  *out = (diRaw[idx] != 0);
  return true;
}

/* ---------- 写 ---------- */
void simNoteDo(uint8_t idx, bool on) { if (idx < DO_COUNT) doRaw[idx] = on; }
void simNoteAo(uint8_t idx, float v) { if (idx < AO_COUNT) aoRaw[idx] = v; }

/* ---------- 寄存器视图 ---------- */
uint16_t simAiRaw(uint8_t idx) { return idx < AI_COUNT ? aiRaw[idx] : 0x8000; }
void simPutAiRaw(uint8_t idx, uint16_t raw) { if (idx < AI_COUNT) aiRaw[idx] = raw; }

uint8_t simDiRaw(uint8_t idx) { return idx < DI_COUNT ? diRaw[idx] : 0; }
void simPutDiRaw(uint8_t idx, uint8_t v) { if (idx < DI_COUNT) diRaw[idx] = v ? 1 : 0; }

bool  simDoRaw(uint8_t idx) { return idx < DO_COUNT ? doRaw[idx] : false; }
float simAoRaw(uint8_t idx) { return idx < AO_COUNT ? aoRaw[idx] : -1.0f; }
