#include "auth.h"
#include "mb.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_random.h>

static void authFlush();            /* 前置声明 */

static Preferences prefs;
static uint8_t  role    = ROLE_NONE;
static uint16_t token   = 0;
static uint16_t remain  = 0;
static uint32_t pinOp   = 0;
static uint32_t pinEng  = 0;

static uint8_t  failCnt  = 0;          /* 连续错误令牌/PIN 次数 */
static uint32_t lockUntil = 0;          /* 锁定截止毫秒 */
static uint32_t lastDeniedMs = 0;      /* 失败审计节流：避免批量写把 10 条审计环刷满 */

/* 审计环 */
struct Aud { uint16_t tLow; uint8_t role; uint8_t ev; };
static Aud aud[AUTH_AUDIT_N];
static uint8_t audHead = 0;
static uint8_t audCnt  = 0;

static uint32_t hashPin(uint16_t pin) {
  /* FNV-1a 32 + 固定盐，避免串口一读就是明文 PIN */
  uint32_t h = 2166136261u;
  uint8_t b[4] = { (uint8_t)(pin >> 8), (uint8_t)pin, 0xA5, 0x5A };
  for (uint8_t i = 0; i < 4; i++) { h ^= b[i]; h *= 16777619u; }
  return h;
}

static bool locked() { return millis() < lockUntil; }

static void failHit() {
  failCnt++;
  if (failCnt >= AUTH_FAIL_LOCK_N) {
    lockUntil = millis() + AUTH_FAIL_LOCK_MS;
    authAudit(AUD_LOCK, ROLE_NONE);
  }
}

void authBegin() {
  prefs.begin("ahu-auth", false);
  pinOp  = prefs.getUInt("pinop", 0);
  pinEng = prefs.getUInt("pineng", 0);
  if (pinOp == 0)  { pinOp  = hashPin(AUTH_PIN_OP_DEF);  prefs.putUInt("pinop",  pinOp);  }
  if (pinEng == 0) { pinEng = hashPin(AUTH_PIN_ENG_DEF); prefs.putUInt("pineng", pinEng); }

  role = ROLE_NONE; token = 0; remain = 0; failCnt = 0; lockUntil = 0;
  mbSetHr(404, 0);
  mbSetHr(405, 0);
  authFlush();
}

static void authFlush() {
  mbSetHr(400, role);
  mbSetHr(401, token);
  mbSetHr(402, role == ROLE_NONE ? 1 : 0);
  mbSetHr(405, remain);
}

void authPoll() {
  if (role != ROLE_NONE) {
    if (remain > 0) remain--;
    if (remain == 0) {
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
  if (role != ROLE_NONE) authAudit(AUD_TAKEOVER, role);   /* 单会话：新登录覆盖旧会话，留痕 */
  token  = (uint16_t)(esp_random() & 0xFFFF);
  while (token == 0) token = (uint16_t)(esp_random() & 0xFFFF);
  role   = r;
  remain = AUTH_SESSION_S;
  authFlush();
}

uint8_t authLogin(uint16_t pin) {
  if (locked()) { authAudit(AUD_LOGIN_FAIL, ROLE_NONE); return ROLE_NONE; }
  uint32_t h = hashPin(pin);
  if (h == pinEng) { startSession(ROLE_ENG); failCnt = 0; authAudit(AUD_LOGIN_OK, ROLE_ENG); return ROLE_ENG; }
  if (h == pinOp)  { startSession(ROLE_OP);  failCnt = 0; authAudit(AUD_LOGIN_OK, ROLE_OP);  return ROLE_OP;  }
  failHit();
  authAudit(AUD_LOGIN_FAIL, ROLE_NONE);
  return ROLE_NONE;
}

void authLogout() {
  if (role != ROLE_NONE) authAudit(AUD_LOGOUT, role);
  role = ROLE_NONE; token = 0; remain = 0;
  authFlush();
}

bool authPresentToken(uint16_t t) {
  if (t == 0) return false;              /* 不再把 0 当登出指令：未授权踢会话就是 DoS */
  if (locked()) return false;
  if (t == token && role != ROLE_NONE) { remain = AUTH_SESSION_S; return true; }
  failHit();
  return false;
}

bool authAllow(uint8_t need) {
  /* 会话三要素都要在：角色非 0、令牌非 0、剩余时间非 0。
     原来只判 role，会话已登出但 role 残留时仍可写。 */
  if (role == ROLE_NONE || token == 0 || remain == 0) {
    authAuditThrottled(AUD_DENIED, ROLE_NONE);
    return false;
  }
  if (role < need) {
    authAuditThrottled(AUD_DENIED, role);
    return false;
  }
  remain = AUTH_SESSION_S;
  return true;
}

bool authSetPin(uint8_t r, uint16_t pin) {
  if (role != ROLE_ENG) return false;
  if (pin < 1000) return false;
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

  for (uint8_t k = 0; k < AUTH_AUDIT_N; k++) {
    uint8_t idx = (audHead + AUTH_AUDIT_N - 1 - k) % AUTH_AUDIT_N;
    uint16_t base = 460 + k * 2;
    if (k < audCnt) {
      mbSetHr(base, aud[idx].tLow);
      mbSetHr(base + 1, (uint16_t)((aud[idx].ev << 8) | aud[idx].role));
    } else {
      mbSetHr(base, 0);
      mbSetHr(base + 1, 0);
    }
  }
}

/* 失败类审计节流：30 s 内重复被拒只记一条，否则一次批量写会把 10 条环刷满 */
void authAuditThrottled(uint8_t ev, uint8_t r) {
  uint32_t now = millis();
  if (now - lastDeniedMs > 30000) {
    authAudit(ev, r);
    lastDeniedMs = now;
  }
}

uint8_t authAuditGet(uint8_t i, uint16_t* tLow, uint16_t* roleOut) {
  if (i >= audCnt) return 0;
  uint8_t idx = (audHead + AUTH_AUDIT_N - 1 - i) % AUTH_AUDIT_N;
  if (tLow)    *tLow    = aud[idx].tLow;
  if (roleOut) *roleOut = aud[idx].role;
  return aud[idx].ev;
}
