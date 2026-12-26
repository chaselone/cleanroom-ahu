/* io.cpp —— ADS1115 采集 + DI 去抖 + DO/AO 输出 */
#include "io.h"
#include "sim.h"
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <Adafruit_MCP4728.h>

static Adafruit_ADS1115 adcA, adcB, adcC;
static Adafruit_MCP4728 dacA, dacB;

static bool adcOk[3]  = { false, false, false };
static bool dacOk[2]  = { false, false };

static bool  diRaw[DI_COUNT];
static bool  diStable[DI_COUNT];
static uint8_t diCnt[DI_COUNT];
static uint32_t diLastMs = 0;

static float aiMa[AI_COUNT];
static bool  aiBad[AI_COUNT];
/* RS485 来的工程值（AI_TABLE 里 addr==0 的 5 路），由 mb485 轮询写入 */
static float ai485[AI_COUNT];
static bool  ai485Ok[AI_COUNT];
static uint8_t aiCursor = 0;
static uint32_t aiLastMs = 0;

static uint16_t dacCache[2][4];

static bool  doState[DO_COUNT];
static float aoState[AO_COUNT];
static bool  aoDirty[AO_COUNT];

static uint32_t posTimer[AO_COUNT];
static uint8_t  posVal[AO_COUNT];

/* 点表语义：DI 里有两类「断开有效」的常闭点，读入后统一转成「闭合」语义 */
static bool invertDi(uint8_t idx) {
  switch (idx) {
    case DI_FRZ101: return true;   /* 断开 = 低温动作 */
    case DI_LS101:  return true;   /* 断开 = 开门 */
    case DI_ES101:  return true;   /* 断开 = 急停 */
    default:        return false;
  }
}

void ioBegin() {
  Wire.begin(PIN_SDA, PIN_SCL);

  /* DI：光耦输出经上拉，闭合拉低 */
  for (uint8_t i = 0; i < DI_COUNT; i++) {
    pinMode(DI_PIN[i], INPUT_PULLUP);
    bool closed = (digitalRead(DI_PIN[i]) == LOW);
    diRaw[i] = closed;
    diStable[i] = closed;
    diCnt[i] = 0;
  }

  /* DO：先全部断开，避免上电瞬间误动 */
  for (uint8_t i = 0; i < DO_COUNT; i++) {
    pinMode(DO_PIN[i], OUTPUT);
    digitalWrite(DO_PIN[i], LOW);
    doState[i] = false;
  }

  for (uint8_t i = 0; i < AO_COUNT; i++) { aoState[i] = -1.0f; aoDirty[i] = true; posVal[i] = 0; posTimer[i] = 0; }

  adcOk[0] = adcA.begin(ADS_A);
  adcOk[1] = adcB.begin(ADS_B);
  adcOk[2] = adcC.begin(ADS_C);
  for (uint8_t i = 0; i < 3; i++) {
    if (adcOk[i]) {
      /* ±4.096 V 量程：165Ω 下 20 mA = 3.3 V，留足余量 */
      Adafruit_ADS1115* d = (i == 0 ? &adcA : i == 1 ? &adcB : &adcC);
      d->setGain(GAIN_ONE);
      d->setDataRate(RATE_ADS1115_128SPS);
    }
  }

  /* MCP4728 用出厂默认 VREF=VDD(5V)、GAIN=1，输出 0~5 V 再由外部运放 ×2 得 0~10 V。
     不用内部 2.048 V 参考：那样必须写 EEPROM 配置，而 EEPROM 有寿命，不值得为固定配置去写。 */
  dacOk[0] = dacA.begin(DAC_A);
  dacOk[1] = dacB.begin(DAC_B);
  for (uint8_t i = 0; i < 2; i++) {
    Adafruit_MCP4728* d = (i == 0 ? &dacA : &dacB);
    if (!dacOk[i]) continue;
    /* 上电全部写 0，防止误开阀；setChannelValue 只写 DAC 寄存器，不落 EEPROM */
    for (uint8_t ch = 0; ch < 4; ch++) d->setChannelValue((MCP4728_channel_t)ch, 0);
  }
  dacCache[0][0]=dacCache[0][1]=dacCache[0][2]=dacCache[0][3]=0;
  dacCache[1][0]=dacCache[1][1]=dacCache[1][2]=dacCache[1][3]=0;

  for (uint8_t i = 0; i < AI_COUNT; i++) { aiMa[i] = NAN; aiBad[i] = true; ai485[i] = NAN; ai485Ok[i] = false; }

  simBegin();
}

/* ---------- DI 去抖 ---------- */
static void pollDi() {
  uint32_t now = millis();
  if (now - diLastMs < DI_DEBOUNCE_MS) return;
  diLastMs = now;

  for (uint8_t i = 0; i < DI_COUNT; i++) {
    bool closed = (digitalRead(DI_PIN[i]) == LOW);
    if (closed == diRaw[i]) {
      if (diCnt[i] < DI_STABLE_CNT) diCnt[i]++;
      if (diCnt[i] >= DI_STABLE_CNT) diStable[i] = closed;
    } else {
      diRaw[i] = closed;
      diCnt[i] = 0;
    }
  }
}

/* ---------- AI 轮转采样 ---------- */
static void sampleOneAi() {
  const AiPoint& p = AI_TABLE[aiCursor];
  if (p.addr == 0) {                     /* RS485 通道，不归 ADC 管 */
    aiCursor = (aiCursor + 1) % AI_COUNT;
    return;
  }
  Adafruit_ADS1115* d = (p.addr == ADS_A) ? &adcA : (p.addr == ADS_B) ? &adcB : &adcC;
  uint8_t slot = (p.addr == ADS_A) ? 0 : (p.addr == ADS_B) ? 1 : 2;

  if (!adcOk[slot]) {
    aiMa[aiCursor] = NAN; aiBad[aiCursor] = true;
    aiCursor = (aiCursor + 1) % AI_COUNT;
    return;
  }

  /* 单端读，取 4 次平均压噪声 */
  float sum = 0; uint8_t ok = 0;
  for (uint8_t k = 0; k < 4; k++) {
    int16_t raw = d->readADC_SingleEnded(p.ch);
    float v = d->computeVolts(raw);
    if (!isnan(v) && !isinf(v)) { sum += v; ok++; }
  }

  if (ok == 0) {
    aiMa[aiCursor] = NAN; aiBad[aiCursor] = true;
  } else {
    float volts = sum / ok;
    if (volts < 0) volts = 0;
    float ma = (volts / AI_SHUNT_OHM) * 1000.0f;
    aiMa[aiCursor] = ma;
    /* 断线判据：<3.6 mA（断线/仪表没上电）或 >21 mA（短路/超量程）—��律判坏，不猜值 */
    aiBad[aiCursor] = (ma < AI_MA_BREAK_LO) || (ma > AI_MA_BREAK_HI);
  }

  aiCursor = (aiCursor + 1) % AI_COUNT;
}

/* ---------- AO 下发 ---------- */
static void flushAo() {
  bool need[2] = { false, false };
  for (uint8_t i = 0; i < AO_COUNT; i++) {
    if (!aoDirty[i]) continue;
    const AoPoint& p = AO_TABLE[i];
    float pct = (aoState[i] - p.engMin) / (p.engMax - p.engMin);
    if (pct < 0) pct = 0;
    if (pct > 1) pct = 1;
    uint8_t slot = (p.addr == DAC_A) ? 0 : 1;
    uint16_t code = (uint16_t)(pct * 4095.0f);
    if (dacCache[slot][p.ch] != code) {
      dacCache[slot][p.ch] = code;
      need[slot] = true;
    }
    aoDirty[i] = false;
  }
  /* 只调用 setChannelValue（单通道写 DAC 寄存器），不调 saveToEEPROM：
     EEPROM 擦写寿命有限，而这里的值每秒都可能变，绝不能落盘。 */
  for (uint8_t ch = 0; ch < 4; ch++) {
    if (need[0] && dacOk[0]) dacA.setChannelValue((MCP4728_channel_t)ch, dacCache[0][ch]);
    if (need[1] && dacOk[1]) dacB.setChannelValue((MCP4728_channel_t)ch, dacCache[1][ch]);
  }
}

/* ---------- 阀门位置推定（只用于流程显示，不进联锁） ---------- */
static void updatePos() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < AO_COUNT; i++) {
    uint8_t target = (uint8_t)round(constrain(aoState[i] < 0 ? 0 : aoState[i], 0, 100));
    if (target == posVal[i]) { posTimer[i] = now; continue; }
    /* 电动阀约 60 s 走完全程 → 每 600 ms 走 1 % */
    if (now - posTimer[i] >= 600) {
      posTimer[i] = now;
      if (posVal[i] < target) posVal[i]++;
      else if (posVal[i] > target) posVal[i]--;
    }
  }
}

void ioPoll() {
  simPoll();
  pollDi();

  uint32_t now = millis();
  if (now - aiLastMs >= AI_SAMPLE_MS) {
    aiLastMs = now;
    sampleOneAi();
  }

  flushAo();
  updatePos();
}

/* ---------- 业务层读接口 ---------- */
bool DI(uint8_t idx) {
  if (idx >= DI_COUNT) return false;
  bool sv;
  if (simDiGet(idx, &sv)) return sv;          /* 强制优先，安全点已在 sim 内部排除 */
  bool closed = diStable[idx];
  return invertDi(idx) ? !closed : closed;
}

float AI(uint8_t idx) {
  if (idx >= AI_COUNT) return NAN;

  float sv;
  if (simAiGet(idx, &sv)) return sv;          /* 仿真值优先 */

  if (AI_TABLE[idx].addr == 0) return ai485Ok[idx] ? ai485[idx] : NAN;   /* RS485 来源 */

  if (aiBad[idx]) return NAN;
  float ma = aiMa[idx];
  const AiPoint& p = AI_TABLE[idx];
  float k = (ma - AI_MA_MIN) / (AI_MA_MAX - AI_MA_MIN);
  if (k < 0) k = 0; if (k > 1) k = 1;
  return p.engMin + k * (p.engMax - p.engMin);
}

/* RS485 采集回调：ok=false 时该路读 NAN，不保留旧值（通讯断了就是没数） */
void ioSetAi485(uint8_t idx, float v, bool ok) {
  if (idx >= AI_COUNT) return;
  ai485[idx] = ok ? v : NAN;
  ai485Ok[idx] = ok;
}

bool aiBroken(uint8_t idx) { return idx < AI_COUNT ? aiBad[idx] : true; }
float aiMilliAmp(uint8_t idx) { return idx < AI_COUNT ? aiMa[idx] : NAN; }

void DO(uint8_t idx, bool on) {
  if (idx >= DO_COUNT) return;
  doState[idx] = on;
  if (simModeOn()) {           /* 仿真：只记账，不动继电器 */
    simNoteDo(idx, on);
    return;
  }
  digitalWrite(DO_PIN[idx], on ? HIGH : LOW);
}
bool DOState(uint8_t idx) { return idx < DO_COUNT ? doState[idx] : false; }

void AO(uint8_t idx, float v) {
  if (idx >= AO_COUNT) return;
  const AoPoint& p = AO_TABLE[idx];
  float clamped = constrain(v, p.engMin, p.engMax);
  if (fabs(clamped - aoState[idx]) < 0.05f) return;
  aoState[idx] = clamped;
  if (simModeOn()) { simNoteAo(idx, clamped); return; }   /* 仿真：不动 DAC */
  aoDirty[idx] = true;
}
float AOState(uint8_t idx) { return idx < AO_COUNT ? aoState[idx] : -1.0f; }

uint8_t posOf(uint8_t aoIdx) { return aoIdx < AO_COUNT ? posVal[aoIdx] : 0; }

/* ---------- 自检 ---------- */
void ioSelfTest() {
  Serial.println(F("\n=== AHU-01 IO 自检 ==="));

  Serial.print(F("ADS1115: "));
  Serial.printf("0x48=%s 0x49=%s 0x4A=%s\n",
    adcOk[0] ? "OK" : "缺失", adcOk[1] ? "OK" : "缺失", adcOk[2] ? "OK" : "缺失");
  Serial.printf("MCP4728: 0x60=%s 0x61=%s\n", dacOk[0] ? "OK" : "缺失", dacOk[1] ? "OK" : "缺失");

  Serial.printf("模拟: 输出仿真=%s 输入强制=%s\n",
    simModeOn() ? "开" : "关", simForceOn() ? "开" : "关");

  Serial.println(F("--- DI（闭合语义，已按常闭点取反） ---"));
  /* 顺序必须与 DiIdx 枚举一致（不是点表顺序！点表顺序的映射在 mb.cpp 的 MB_DI_MAP） */
  const char* dn[DI_COUNT] = { "VFD-FB", "VFD-FAULT", "FRZ-101", "FS-101", "FS-201",
                               "FD-101", "LS-101", "ES-101", "OZ-102",
                               "CH1-RUN", "CH2-RUN", "CH3-RUN", "HP-MODE", "PS-101", "PMP-101" };
  for (uint8_t i = 0; i < DI_COUNT; i++) {
    Serial.printf("  %-10s %s\n", dn[i], DI(i) ? "动作/闭合" : "释放");
  }

  Serial.println(F("--- AI（等首轮采样完成后打印，约 1.6 s 一轮） ---"));
  Serial.println(F("（轮转采样中，稍后由主循环每秒打印一次汇总）"));
}
