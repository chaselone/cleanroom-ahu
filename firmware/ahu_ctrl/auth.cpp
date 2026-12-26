#include "auth.h"
#include "mb.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_random.h>

static void authFlush();            /* 前置声明：下面几个函数都要往寄存器区同步 */

static Preferences prefs;
static uint8_t  role    = ROLE_NONE;
static uint16_t token   = 0;
static uint16_t remain  = 0;
static uint32_t pinOp   = 0;
static uint32_t pinEng  = 0;

/* 审计环 */
struct Aud { uint16_t tLow; uint8_t role; uint8_t ev; };
static Aud aud[AUTH_AUDIT_N];
static uint8_t audHead = 0;      /* 下一条写入位置 */
static uint8_t audCnt  = 0;

static uint32_t hashPin(uint16_t pin) {
  /* FNV-1a 32 + 固定盐，避免串口一读就是明文 PIN */
  uint32_t h = 2166136261u;
  uint8_t b[4] = { (uint8_t)(pin >> 8), (uint8_t)pin, 0xA5, 0x5A };
  for (uint8_t i = 0; i < 4; i++) { h ^= b[i]; h *= 16777619u; }
  return h;
}

void authBegin() {
  prefs.begin("ahu-auth", false);
  pinOp  = prefs.getUInt("pinop", 0);
  pinEng = prefs.getUInt("pineng", 0);
  if (pinOp == 0)  { pinOp  = hashPin(AUTH_PIN_OP_DEF);  prefs.putUInt("pinop",  pinOp);  }
  if (pinEng == 0) { pinEng = hashPin(AUTH_PIN_ENG_DEF); prefs.putUInt("pineng", pinEng); }

  role = ROLE_NONE; token = 0; remain = 0;
  mbSetHr(404, 0);   /* HR-90410 登录入口，读回恒 0 */
  mbSetHr(405, 0);   /* HR-90411 剩余秒 */
  authFlush();
}

/* 把角色/令牌/剩余秒同步进寄存器区 */
static void authFlush() {
  mbSetHr(400, role);                    /* HR-90400 角色 */
  mbSetHr(401, token);                   /* HR-90401 令牌 */
  mbSetHr(402, role == ROLE_NONE ? 1 : 0);  /* HR-90402 1 = 锁定 */
  mbSetHr(405, remain);                  /* HR-90411 剩余秒 */
}

void authPoll() {
  if (role != ROLE_NONE) {
    if (remain > 0) remain--;
    if (remain == 0) {
      /* 超时：静默降级，记一条审计，方便事后查"谁忘了退出" */
      authAudit(AUD_LOGOUT, role);
      role = ROLE_NONE; token = 0;
    }
  }
  authFlush();
}

uint8_t  authRole()   { return role; }
uint16_t authToken()  { return token; }
uint16_t authRemain() { return remain; }

static void startSession(uint8_t r) {
  token  = (uint16_t)(esp_random() & 0xFFFF);
  while (token == 0) token = (uint16_t)(esp_random() & 0xFFFF);
  role   = r;
  remain = AUTH_SESSION_S;
  authFlush();
}

uint8_t authLogin(uint16_t pin) {
  uint32_t h = hashPin(pin);
  if (h == pinEng) { startSession(ROLE_ENG); authAudit(AUD_LOGIN_OK, ROLE_ENG); return ROLE_ENG; }
  if (h == pinOp)  { startSession(ROLE_OP);  authAudit(AUD_LOGIN_OK, ROLE_OP);  return ROLE_OP;  }
  authAudit(AUD_LOGIN_FAIL, ROLE_NONE);
  return ROLE_NONE;
}

void authLogout() {
  if (role != ROLE_NONE) authAudit(AUD_LOGOUT, role);
  role = ROLE_NONE; token = 0; remain = 0;
  authFlush();
}

bool authPresentToken(uint16_t t) {
  if (t == 0) { authLogout(); return false; }
  if (t == token && role != ROLE_NONE) { remain = AUTH_SESSION_S; return true; }
  /* 令牌不对：不改现有会话，只记一条，防止有人用错令牌把在线的人踢掉 */
  authAudit(AUD_DENIED, role);
  return false;
}

bool authAllow(uint8_t need) {
  if (role == ROLE_NONE) { authAudit(AUD_DENIED, ROLE_NONE); return false; }
  if (role < need)       { authAudit(AUD_DENIED, role);      return false; }
  remain = AUTH_SESSION_S;   /* 续期 */
  return true;
}

bool authSetPin(uint8_t r, uint16_t pin) {
  if (role != ROLE_ENG) return false;
  if (pin < 1000) return false;            /* 至少 4 位 */
  if (r == ROLE_ENG) { pinEng = hashPin(pin); prefs.putUInt("pineng", pinEng); }
  else if (r == ROLE_OP) { pinOp = hashPin(pin); prefs.putUInt("pinop", pinOp); }
  else return false;
  authAudit(AUD_PIN, role);
  return true;
}

void authTouch() { if (role != ROLE_NONE) remain = AUTH_SESSION_S; }

/* ---------- 审计 ---------- */
void authAudit(uint8_t ev, uint8_t r) {
  aud[audHead].tLow = (uint16_t)(millis() / 1000UL);
  aud[audHead].role = r;
  aud[audHead].ev   = ev;
  audHead = (audHead + 1) % AUTH_AUDIT_N;
  if (audCnt < AUTH_AUDIT_N) audCnt++;

  /* 同步到 HR-90430 起，每条 2 字：高字节事件码 + 低字节角色，另一字是秒低 16。
     0 = 空槽。 */
  uint8_t i = audHead;   /* 最新一条在 audHead-1 */
  for (uint8_t k = 0; k < AUTH_AUDIT_N; k++) {
    uint8_t idx = (audHead + AUTH_AUDIT_N - 1 - k) % AUTH_AUDIT_N;
    uint16_t base = 460 + k * 2;                     /* 90460 + k*2 */
    if (k < audCnt) {
      mbSetHr(base, aud[idx].tLow);
      mbSetHr(base + 1, (uint16_t)((aud[idx].ev << 8) | aud[idx].role));
    } else {
      mbSetHr(base, 0);
      mbSetHr(base + 1, 0);
    }
  }
  (void)i;
}

uint8_t authAuditGet(uint8_t i, uint16_t* tLow, uint16_t* roleOut) {
  if (i >= audCnt) return 0;
  uint8_t idx = (audHead + AUTH_AUDIT_N - 1 - i) % AUTH_AUDIT_N;
  if (tLow)    *tLow    = aud[idx].tLow;
  if (roleOut) *roleOut = aud[idx].role;
  return aud[idx].ev;
}
