/* 数据层：模拟点位 + 采集趋势
   真实固件里这一层换成 Modbus/ADC 读取，其余代码不用改。 */

const AHU = {
  mode: 'OFF',                       // OFF | STANDBY | RUN | SANITIZE | PURGE | FAULT（首次上电=停机待命，断电恢复才进值班）
  comm: true,
  sp: { temp: 20, rh: 50, dp: 10, vfdStandby: 25 },

  pv: {
    supplyTemp: 22.4, supplyRH: 51.8,
    returnTemp: 26.1, returnRH: 56.4,
    roomTemp: 22.4, roomRH: 51.8,
    roomDP: 0, staticP: 0, airflow: 0, ach: 0,
    coilTemp: 22.4,
    ozonePpm: 0.0,
    outdoorTemp: 32.6
  },

  out: { coolValve: 0, heatValve: 0, humidValve: 0, vfd: 0, freshDamper: 0, returnDamper: 0, exhaustDamper: 0 },

  /* 冷热源（厂务侧，非本机组产生）：冷冻水 7/12 ℃、热水 60/50 ℃、干蒸汽 0.4 MPa、电再热 64.5 kW 三级 */
  /* 现场实际：夏季 3 台冷水机组（1 台热泵）供 7/12 ℃；冬季市政供热；纯蒸汽加湿；电再热 64.5 kW 三级 */
  source: { chwSupply: 7.0, chwReturn: 7.2, hwSupply: 62.0, hwReturn: 62.0,
            steam: 0, flow: false, reheatKw: 0, reheatFrom: 'electric',
            chillerOn: 0, hpMode: 'cool' },

  /* ===== 采集层（只读边界）· ds 裁决第1/2条 =====
     AHU.hw / AHU.ai 只有「采集层」和「演示注入」可以写；业务层一律用 DI()/AI() 读，永不赋值。
     生产固件：hw 由光耦隔离输入填、ai 由 Modbus/ADC 填；注入函数与界面 data-inject 按钮编译剔除。 */
  hw: {
    FS201: true,          /* 冷冻水流开关（DI 独立通道；点表 DI-04 的 FS-101 是加湿器故障，两者不许混） */
    FRZ101: true,         /* 防冻开关（常闭，断开=防冻） */
    LS101: true,          /* 检修门（常闭） */
    FD101: false,         /* 消防（常开，闭合=火警） */
    VFD101_FAULT: false,  /* 变频器故障辅助触点 */
    EDM: true,            /* 安全继电器 EDM 反馈（接触器辅助常闭） */
    CH_RUN: [1, 1, 0],    /* 冷机 01~03 运行干接点 */
    HP_MODE: 'cool',      /* 热泵模式反馈 cool | heat */
    SG_READY: true        /* 纯蒸汽发生器就绪干接点 */
  },
  /* AI 实测值：null = 断线（<3.6 mA / >21 mA），禁止沿上次值，禁止用推导值顶替 */
  ai: { supplyTemp: 22.4, supplyRH: 51.8, returnTemp: 26.1, returnRH: 56.4,
        coilTemp: 14.9, chwSupply: 7.0, chwReturn: 7.2, hwSupply: 62.0, hwReturn: 62.0,
        roomDP: 0, steamPressure: 0.4, ozone: 0.0 },
  aiFault: {},            /* { coilTemp: true } —— 演示注入的断线位 */
  sim: { sourceStop: false },        /* 源侧应答模拟（厂务停泵这一现场动作，不是 DI 写） */
  pos: { cool: 0, heat: 0, humid: 0 },   /* 阀门关到位反馈（0~100），状态机只认它，不认指令值 */
  nv: { hpLock: null, hpLastSwitch: 0, hpMode: null },   /* 掉电保持区：演示用内存，固件用 RTC+Flash */

  /* L-39 切季六态状态机：idle | close | stopSrc | flowOff | tempFall | done */
  seasonSwitch: { phase: 'idle', t: 0, target: null },

  season: 'summer',                 // summer | winter | transition（控制用的实际工况）
  seasonMode: 'auto',               // auto | summer | winter（用户选择）
  seasonPending: null,              // 自动判定出的建议工况，等工程师确认
  seasonHold: 0,
  ozone: { on: false, remain: 0, hold: 0, phase: 'idle', totalMin: 0 },  // phase: idle | sanitize | purge；remain=排残秒，hold=达标维持累计秒
  dehumid: false,                            // 当前是否处于除湿+再热工况

  filters: [
    { id: 'G4',  name: '初效', grade: 'G4',  dp: 68,  alarm: 150, init: 62,  life: 0.12 },
    { id: 'F8',  name: '中效', grade: 'F8',  dp: 312, alarm: 300, init: 118, life: 0.86 },
    { id: 'H13', name: '高效', grade: 'H13', dp: 236, alarm: 450, init: 220, life: 0.34 }
  ],

  alarms: [
    { code: 'E-302', name: '中效过滤器堵塞', level: 3, time: '20:31:04', acked: false, active: true },
    { code: 'E-202', name: '送风温度超限',   level: 2, time: '19:02:47', acked: true,  active: false },
    { code: 'E-401', name: '检修门未关',     level: 3, time: '18:44:12', acked: true,  active: false }
  ],

  history: { temp: [], rh: [], dp: [] },
  bootAt: Date.now()
};

/* ===== 只读入口（业务层唯一合法的读取方式）=====
   写 AHU.hw / AHU.ai 的只有 simSensors()（演示采集层）和注入函数；业务函数一律不赋值。 */
function DI(k) { return AHU.hw[k]; }
function AI(k) { return AHU.aiFault[k] ? null : AHU.ai[k]; }
/* 报警结构：active（条件成立）/ latched（已锁存，需人工复位）/ acked（已确认）
   去重一律按 code + active；条件消失只清 active，不清 latched。 */
function raiseAlarm(code, name, level, opts) {
  const o = opts || {};
  const now = new Date().toTimeString().slice(0, 8);
  /* 去重键：默认 code+name —— 同一个 code 可能对应不同事件（E-108 就有"对打判据不完整""风侧对打""热泵禁除湿"三种文案），
     只按 code 合并会把不同故障揉成一条。聚合型（opts.agg，如 E-304 把多路断线收在一条里）才按 code 覆盖 name。 */
  /* ds r2-Q2：去重键必须是稳定的事件键（code + 原因枚举），不能拿 name 当键 ——
     文案一改就会找不到旧条、另起一条，而旧条仍 active，报警条被同一起故障刷屏。
     opts.key 由调用方给稳定枚举（如 'E-108|air'），没给才退回 name。 */
  const key = o.key || (code + '|' + name);
  const same = AHU.alarms.filter((a) => a.code === code);
  const old = o.agg ? same[0] : same.find((a) => (a.key || (a.code + '|' + a.name)) === key);
  if (old) {
    if (!old.active) old.count = (old.count || 1) + 1;   /* wb r2 P1-2：count 记次数，不记秒数 */
    old.last = now;
    if (o.agg) {
      old.detail = o.detail || old.detail;       /* 聚合型：保留当前集合明细，名字跟着它走 */
      old.name = name;
    }
    if (old.active) return false;
    old.active = true;
    old.acked = false;
    old.latched = old.latched || (o.latched !== false);   /* wb r2 P1-2：人工复位过的条目不被重新锁存 */
    old.manual = !!(o.manual || old.manual);
    AHU.alarms.unshift(...AHU.alarms.splice(AHU.alarms.indexOf(old), 1));   /* 提到最前 */
    return true;
  }
  AHU.alarms.unshift({ code, name, key, detail: o.detail, level, time: now, last: now, count: 1,
    acked: false, active: true, latched: o.latched !== false, manual: !!o.manual });
  return true;
}
/* 条件消失：清 active，保留 latched（等待复位） */
function clearAlarmActive(code, key) {
  AHU.alarms.forEach((a) => {
    if (a.code !== code) return;
    if (key && a.key !== key) return;    /* wb r2 P1-13-2：按事件键清，别把同 code 的其它语义一起清掉 */
    a.active = false;
  });
}
/* 人工复位单条：条件已消失的才允许移除；条件仍在的只做确认 */
function resetAlarm(code) {
  AHU.alarms.forEach((a) => {
    if (a.code !== code) return;
    a.acked = true;
    if (!a.active) a.latched = false;
  });
  AHU.alarms = AHU.alarms.filter((a) => a.active || a.latched);
  leaveFaultIfClear();
}
/* 故障退出只能发生在「没有任何 active 报警」时；且必须由人操作复位触发，不自动 */
function leaveFaultIfClear() {
  if (AHU.mode === 'FAULT' && !AHU.alarms.some((a) => a.active)) {
    AHU.mode = 'OFF'; AHU.ozone.phase = 'idle'; AHU.ozone.okT = 0; AHU.ozone.hold = 0;
    return true;
  }
  return false;
}
/* 全复位：只清「条件已消失」的，条件仍成立的一条都不许清 */
function resetAllAlarms() {
  AHU.alarms.forEach((a) => { if (!a.active) { a.latched = false; a.acked = true; } });
  AHU.alarms = AHU.alarms.filter((a) => a.active || a.latched);
  /* ds r2-Q3：FAULT 只有在「报警全清」之后才允许退回停机，否则故障态没有出口 */
  leaveFaultIfClear();
}



/* 生成 60 个历史点，让首屏趋势图不是空的 */
(function seedHistory() {
  const base = { temp: 20.2, rh: 49.5, dp: 10.4 };
  ['temp', 'rh', 'dp'].forEach((k) => {
    let v = base[k];
    for (let i = 0; i < 60; i++) {
      v += (Math.random() - 0.5) * (k === 'temp' ? 0.35 : k === 'rh' ? 1.1 : 0.5);
      v += (base[k] - v) * 0.08;
      AHU.history[k].push(+v.toFixed(2));
    }
  });
})();

/* 只读预判：不弹窗、不动作，仅给按钮算提示（ds r2-Q3「按钮未展示拒因」） */
function startBlockReason() {
  if (DI('FD101')) return '消防联动闭合（FD-101），禁止启动';
  const coilM = AI('coilTemp');
  if (DI('FRZ101') === false || (coilM != null && coilM < 2)) return '防冻保护动作（盘管 <2 ℃ 或 FRZ-101 断开），禁止启动';
  if (DI('LS101') === false) return '检修门未关（LS-101 断开），禁止启动';
  return '';
}

/* 唯一的模式迁移表：界面按钮与 setMode() 共用同一张，不许各写一套（ds r2-Q3） */
function allowedFrom(mode, key) {
  if (mode === 'FAULT') return false;                        /* 故障态只走报警页复位 */
  /* wb r2 P0-13-1：消毒/排残不许「锁死到只能按急停」——受控退出必须留一条门：
     消毒中按停止 = 立即关臭氧转排残（不是直接停机）；排残中按停止 = 实测达标才真停。 */
  if (mode === 'SANITIZE' || mode === 'PURGE') return key === 'stop';
  if (key === 'start') return mode === 'OFF' || mode === 'STANDBY';
  if (key === 'standby') return mode === 'OFF' || mode === 'RUN';
  if (key === 'stop') return mode === 'RUN' || mode === 'STANDBY';
  if (key === 'ozone') return mode === 'OFF';
  return false;
}

/* 一个采样周期（1 s）的推演
   这块是假数据，但动力学按真机逻辑走：
   温度靠阀门调节、压差靠变频、过滤器压差只增不减 */
/* 含湿量 g/kg（Magnus 式估算），除湿工况用它做被控量，不再用送风相对湿度 */
function humidityRatio(t, rh) {
  const psat = 610.94 * Math.exp(17.625 * t / (t + 243.04));
  const pv = (rh / 100) * psat;
  return (0.622 * pv / (101325 - pv)) * 1000;
}

/* ===== 采集层（演示实现）=====
   生产固件里这一整段换成 Modbus/ADC 读取 + 光耦隔离 DI，业务代码一行不用改。
   铁律：断线（<3.6 mA / >21 mA）时这里不写值，AI() 返回 null，业务侧必须走安全默认，
   不许沿上次值，也不许拿推导值顶替（ds 裁决第3条）。 */
function simSensors(pv, out) {
  const put = (k, v) => { if (!AHU.aiFault[k]) AHU.ai[k] = +v; };
  put('supplyTemp', pv.supplyTemp); put('supplyRH', pv.supplyRH);
  put('returnTemp', pv.returnTemp); put('returnRH', pv.returnRH);
  put('roomDP', pv.roomDP);
  /* SPT-101 盘管后温度：这里是"传感器读数"的物理仿真，不是控制环推导 */
  if (AHU.aiInject && AHU.aiInject.coilTemp != null) put('coilTemp', AHU.aiInject.coilTemp);
  else put('coilTemp', pv.supplyTemp - 7.5 + out.heatValve / 100 * 6.2);
  put('chwSupply', AHU.source.chwSupply);
  put('chwReturn', AHU.source.chwReturnM != null ? AHU.source.chwReturnM : 7.2 + out.coolValve / 100 * 5.4);
  put('hwSupply', AHU.source.hwSupply);
  put('hwReturn', AHU.source.hwReturnM != null ? AHU.source.hwReturnM : 62.0 - out.heatValve / 100 * 11.2);
  put('steamPressure', AHU.source.steamPressure != null ? AHU.source.steamPressure : 0.4);
  /* OZ-101 臭氧浓度变送器：0~50 ppm，4~20 mA；断线时 AI() 返回 null → 界面显示"浓度未知，禁止进入" */
  { const raw = pv.ozonePpm + (Math.random() - 0.5) * 0.04; put('ozone', Math.max(0, raw)); }   /* wb r2 P2-2：判据与写值用同一个随机量 */
  /* 阀门关到位反馈（限速跟随，状态机只认它） */
  const slew = (cur, tgt) => Math.abs(tgt - cur) <= 2 ? tgt : cur + Math.sign(tgt - cur) * 2;
  AHU.pos.cool = slew(AHU.pos.cool, out.coolValve);
  AHU.pos.heat = slew(AHU.pos.heat, out.heatValve);
  AHU.pos.humid = slew(AHU.pos.humid, out.humidValve);
}

function assessComm() {
  /* 采集心跳超 3 s 即判通讯失效；页脚与整屏提示都读它（wb r2 P2-1） */
  const age = (Date.now() - (AHU.lastTick || 0)) / 1000;
  AHU.commAge = +age.toFixed(0);
  AHU.comm = age <= 3;
}

function tickAHU() {
  AHU.lastTick = Date.now();
  const pv = AHU.pv, out = AHU.out, sp = AHU.sp;
  const running = AHU.mode === 'RUN';
  const standby = AHU.mode === 'STANDBY';
  const sanitize = AHU.mode === 'SANITIZE';
  const purgingNow = AHU.mode === 'PURGE';

  /* --- 风机：恒定送风量，不再承担压差；排残必须 50 Hz 才有动力换气（L-18）；
         消毒保持 35 Hz 循环——臭氧靠风机送到房间再经回风回来，停了就只在发生器附近打转 --- */
  const targetVfd = sanitize ? 35.0 : purgingNow ? 50.0 : standby ? sp.vfdStandby : running ? 43.0 : 0;
  /* 加/减速不对称：启停与密闭要求风机快速到位，否则密闭判据要等几分钟 */
  const k = targetVfd > out.vfd ? 0.14 : (targetVfd === 0 ? 0.28 : 0.16);
  out.vfd += (targetVfd - out.vfd) * k;
  if (Math.abs(targetVfd - out.vfd) < 0.3) out.vfd = targetVfd;
  pv.airflow = Math.round(17840 * (out.vfd / 43.0) * (1 + (Math.random() - 0.5) * 0.008));
  pv.staticP = Math.round(618 * (out.vfd / 43.0) * (1 + (Math.random() - 0.5) * 0.005));
  pv.ach = +(pv.airflow / 600).toFixed(1);

  /* --- 温度 / 除湿 --- */
  const dt = pv.supplyTemp - sp.temp;
  /* 除湿被控量 = 回风含湿量（目标 8.3 g/kg，对应 22 ℃/50 %RH），带 0.5/0.2 死区
     用送风 RH 做判据是正反馈：气温降低时 RH 反而升高 */
  const dRet = humidityRatio(pv.returnTemp, pv.returnRH);
  /* 原写法只在 summer 允许除湿 → 过渡季的「热泵供热时禁除湿」(L-38) 永远不可能触发，是死条件。
     冬季不做除湿（靠加湿），过渡季按含湿量需求请求除湿，再由下面对热泵供热做互锁。 */
  if (running && AHU.season !== 'winter') {
    if (dRet > 8.8) AHU.dehumid = true;
    else if (dRet < 8.5) AHU.dehumid = false;
  } else {
    AHU.dehumid = false;
  }
  const needDehum = AHU.dehumid;

  if (AHU.seasonSwitch && AHU.seasonSwitch.phase !== 'idle') {
    /* L-39 切季过程中控制器让位：先关两侧阀，不许 PID 把阀又开回去 */
    out.coolValve = Math.max(0, out.coolValve - 12);
    out.heatValve = Math.max(0, out.heatValve - 12);
  } else if (running) {
    if (needDehum) {
      // 表冷压到露点以下除湿，同时用加热再热，把送风温度拉回设定
      out.coolValve = Math.min(100, out.coolValve + 1.0);
      if (pv.supplyTemp < sp.temp - 0.3) out.heatValve = Math.min(100, out.heatValve + 1.2);
      else if (pv.supplyTemp > sp.temp + 0.5) out.heatValve = Math.max(0, out.heatValve - 1.0);
    } else if (dt > 0.3) {
      out.coolValve = Math.min(100, out.coolValve + 0.9); out.heatValve = 0;
    } else if (dt < -0.3) {
      out.heatValve = Math.min(100, out.heatValve + 0.9); out.coolValve = 0;
    } else {
      out.coolValve = Math.max(0, out.coolValve - 0.3); out.heatValve = Math.max(0, out.heatValve - 0.3);
    }
  } else {
    out.coolValve = Math.max(0, out.coolValve - 4);
    /* L-07 防冻例外：防冻动作期间不得关断热水阀，否则盘管冻裂
       判据只认实测（AI 返回 null 时按断线处理，见下方 E-304） */
    const coilForOff = AI('coilTemp');
    if (DI('FRZ101') !== false && coilForOff != null && coilForOff >= 2) out.heatValve = Math.max(0, out.heatValve - 4);
  }

  /* L-38(c) 风侧对打实证 —— 三层判据，缺一层不许判（ds 裁决第3条：斜率单独成立会误杀合法除湿）
     (a) 冷侧在供冷：TT-201 ≤10 ℃ 且 CH-0x-RUN 至少 1 台（实测干接点）
     (b) 热侧在供热：TT-203 ≥50 ℃ 或 HP-01-MODE = heat（实测）
     (c) 30 s 窗口斜率 |ΔT/Δt| < 0.05 ℃/s 且温度既没降也没升（两路互抵） */
  AHU.lastSupplyTemp = AHU.supplyTempHist && AHU.supplyTempHist.length ? AHU.supplyTempHist[0] : pv.supplyTemp;
  AHU.supplyTempHist = AHU.supplyTempHist || [];
  AHU.supplyTempHist.push(pv.supplyTemp);
  if (AHU.supplyTempHist.length > 31) AHU.supplyTempHist.shift();
  const win = AHU.supplyTempHist;
  AHU.dtslope = win.length >= 31 ? (win[win.length - 1] - win[0]) / 30 : 0;   /* ℃/s，30 s 窗口 */
  AHU.dualValve = out.coolValve > 20 && out.heatValve > 20;
  AHU.dualValveTicks = AHU.dualValve ? (AHU.dualValveTicks || 0) + 1 : 0;
  const chwT = AI('chwSupply'), hwT = AI('hwSupply');
  const aSide = chwT != null && chwT <= 10 && (DI('CH_RUN') || []).some((x) => x === 1);
  const bSide = (hwT != null && hwT >= 50) || DI('HP_MODE') === 'heat';
  if (AHU.dualValveTicks >= 60 && Math.abs(AHU.dtslope) < 0.05) {
    if (!aSide || !bSide) {
      /* 三层不齐：不许判对打，只报警提示"判据不完整"，不动阀门 */
      raiseAlarm('E-108', '冷热对打判据不完整 · 未判（缺冷侧或热侧实测）', 3, { key: 'E-108|blind' });
    } else {
      out.heatValve = 0; AHU.dehumid = false;
      raiseAlarm('E-108', '风侧冷热对打 · 已关热侧并退除湿', 2, { key: 'E-108|air' });
    }
  } else if (AHU.dualValveTicks < 60) {
    clearAlarmActive('E-108', 'E-108|blind');
  }

  const cooling = out.coolValve / 100 * 0.9;
  const heating = out.heatValve / 100 * 0.7;
  pv.supplyTemp += (26.1 - pv.supplyTemp) * 0.012 - cooling * 0.06 + heating * 0.05 + (Math.random() - 0.5) * 0.04;
  pv.supplyTemp = +Math.max(-5, Math.min(45, pv.supplyTemp)).toFixed(2);

  /* --- 湿度：夏季不投加湿（除湿工况），冬季与过渡季才加湿 --- */
  if (running && AHU.season !== 'summer') {
    const rhErr = sp.rh - pv.supplyRH;
    out.humidValve = rhErr > 0 ? Math.max(0, Math.min(100, out.humidValve + rhErr * 0.35)) : 0;
    if (out.heatValve > 70) out.humidValve = 0;
  } else {
    out.humidValve = Math.max(0, out.humidValve - 4);
  }
  pv.supplyRH += (out.humidValve - pv.supplyRH) * 0.02 - cooling * 0.10 + (Math.random() - 0.5) * 0.3;
  pv.supplyRH = +Math.max(10, Math.min(95, pv.supplyRH)).toFixed(1);

  /* --- 房间 --- */
  pv.roomTemp += ((pv.supplyTemp + 2.2) - pv.roomTemp) * 0.01 + (Math.random() - 0.5) * 0.02;
  pv.roomRH += ((pv.supplyRH + 2.5) - pv.roomRH) * 0.01 + (Math.random() - 0.5) * 0.2;
  pv.roomTemp = +pv.roomTemp.toFixed(2);
  pv.roomRH = +pv.roomRH.toFixed(1);
  pv.returnTemp = +(pv.roomTemp + 3.6).toFixed(2);
  pv.returnRH = +(pv.roomRH + 4.4).toFixed(1);
  /* 盘管温度不再在这里推导：由采集层 simSensors() 写 AHU.ai.coilTemp，业务侧只经 AI() 读 */
  simSensors(pv, out);   /* 采集层更新（固件里这段换成 Modbus/ADC 读取） */

  /* --- 压差：回风阀主控，排风阀辅控 --- */
  /* e > 0 表示压差偏低、需要升压：回风阀【关小】→ 回风减少 → 正压回升
     排风阀方向相反，且只在 |e| > 3 Pa 时动作，避免两阀互相追 */
  const dpErr = sp.dp - pv.roomDP;
  const dz = dpErr > 3 ? dpErr - 3 : (dpErr < -3 ? dpErr + 3 : 0);
  if (running) {
    out.returnDamper = Math.max(20, Math.min(95, out.returnDamper - dpErr * 2.2));
    out.exhaustDamper = Math.max(5, Math.min(60, out.exhaustDamper - dz * 0.8));
  } else if (standby) {
    out.returnDamper = Math.max(20, Math.min(95, out.returnDamper - (sp.dp * 0.5 - pv.roomDP) * 2.0));
  }
  pv.roomDP = +(pv.roomDP + dpErr * 0.05 + (Math.random() - 0.5) * 0.1).toFixed(1);

  /* --- 停机：关加湿与冷热阀、关三阀（§5 停机顺序） --- */
  if (AHU.mode === 'OFF' || AHU.mode === 'FAULT') {
    out.freshDamper = Math.max(0, out.freshDamper - 10);
    out.returnDamper = Math.max(0, out.returnDamper - 10);
    out.exhaustDamper = Math.max(0, out.exhaustDamper - 10);
  }

  /* --- 冬季禁止表冷（L-37）：立即归零，不留衰减期 --- */
  if (AHU.season === 'winter') out.coolValve = 0;

  /* --- 冷热源侧：由阀位与水流推导，供界面显示 --- */
  AHU.source.reheatKw = AHU.dehumid ? Math.round(out.heatValve / 100 * 645) / 10 : 0;
  AHU.source.reheatFrom = AHU.season === 'summer' && AHU.dehumid ? 'hp' : 'electric';
  /* 冷机台数随负荷：夏季满负荷 3 台，过渡季 1~2 台，冬季全停 */
  AHU.source.chillerOn = AHU.season === 'winter' ? 0
    : AHU.mode === 'OFF' || AHU.mode === 'FAULT' ? 0
    : AHU.season === 'summer' ? (out.coolValve > 30 ? 3 : out.coolValve > 5 ? 2 : 1) : 1;
  /* 热泵：夏季制冷；冬季市政供热、热泵可停；过渡季可制热也可供冷，日内锁定（hpTransition 由工程师设定） */
  AHU.source.hpMode = AHU.season === 'summer' ? 'cool'
    : AHU.season === 'winter' ? (AHU.source.chillerOn > 0 ? 'heat' : 'idle')
    : (AHU.hpTransition || 'cool');
  /* L-38 补充硬约束：过渡季进入除湿时，热泵不得供热（否则 L-02 的 4 h 豁免会放行风侧冷热对打）
     不许绕过当日锁定直接改 hpTransition（ds 裁决：3 min/当日锁必须由 nv 保持）；
     真需要换向时把请求交给工程师，界面给"已锁定，需停机换向"，不自动写。 */
  if (AHU.season !== 'summer' && AHU.dehumid && (AHU.nv.hpMode || 'cool') === 'heat') {
    AHU.dehumid = false;                       /* 先禁除湿，不改热泵模式 */
    raiseAlarm('E-108', '热泵在供热 · 本时段禁除湿（当日锁定，需停机换向后人工放行）', 2, { key: 'E-108|hp' });
    AHU.hpHoldTicks = 0;
  } else {
    /* wb r2 P1-13-2：热泵改回制冷/退出除湿后必须能清，否则这条报警永久粘在活动列表里 */
    if (AHU.alarms.some((a) => a.key === 'E-108|hp' && a.active)) clearAlarmActive('E-108', 'E-108|hp');
  }

  /* 纯蒸汽：本机不控发生器本体，只看就绪接点；阀组开度决定实际加湿量 */
  AHU.source.sgReady = AHU.season !== 'summer' && (AHU.mode === 'RUN' || AHU.mode === 'STANDBY');
  AHU.source.steam = AHU.source.sgReady ? 0.32 + out.humidValve / 100 * 0.06 : 0;
  AHU.source.chwReturn = 7.2 + out.coolValve / 100 * 5.4 + (Math.random() - 0.5) * 0.15;
  AHU.source.hwReturn = 62.0 - out.heatValve / 100 * 11.2 + (Math.random() - 0.5) * 0.3;
  AHU.source.chwReturnM = AHU.source.chwReturn;   /* 采集层读到的实测值（供 simSensors 使用） */
  AHU.source.hwReturnM = AHU.source.hwReturn;
  /* 水流只认 FS-201 冷冻水流开关硬接点（独立 DI 通道，与 DI-04 的 FS-101 加湿器故障无关）。
     v0.5 曾写"由冷机运行推导"，但冷机台数本身由阀位反推，等于 coolValve→chillerOn→flow 两跳自证。
     现在 flow 与阀位、冷机台数全部解耦：断流就是开关断，不靠任何推导。不许业务代码改写该接点。 */
  AHU.source.flow = DI('FS201') === true && !AHU.sim.sourceStop;

  /* --- L-31 冷源不可用禁表冷：FS-201 断，或回水温度 >13 ℃ 持续 60 s，或回水温度断线 --- */
  const chwRetM = AI('chwReturn');
  AHU.source.chwHighT = chwRetM != null && chwRetM > 13 ? (AHU.source.chwHighT || 0) + 1 : 0;
  const chwFail = DI('FS201') !== true || AHU.sim.sourceStop || chwRetM == null || AHU.source.chwHighT >= 60;

  if (chwFail && (out.coolValve > 0 || AHU.dehumid)) {
    out.coolValve = 0;
    AHU.dehumid = false;
    raiseAlarm('E-106', '冷源不可用 · 表冷已禁', 2);
  }

  /* --- 臭氧消毒 60 min → 自动进排残 30 min → 浓度达标回值班 --- */
  const purging = purgingNow;
  if (sanitize) {
    /* 第一步密闭：新风/排风关、回风全开、风机 35 Hz 内循环（L-16）。
       风机不能停——臭氧要靠它送到房间再经回风回来，停了房间拿不到臭氧。 */
    out.freshDamper = Math.max(0, out.freshDamper - 6);
    out.exhaustDamper = Math.max(0, out.exhaustDamper - 6);
    out.returnDamper = Math.min(100, out.returnDamper + 6);
    const sealed = out.freshDamper === 0 && out.exhaustDamper === 0 &&
                   out.returnDamper >= 90 && out.vfd >= 34.5;
    if (AHU.ozone.phase === 'closing') {
      AHU.ozone.on = false;              /* 阀门没关严之前绝不投臭氧 */
      AHU.ozone.hold = 0;                /* 达标维持累计从 0 开始 */
      AHU.ozone.closingT = (AHU.ozone.closingT || 0) + 1;
      if (sealed) { AHU.ozone.phase = 'sanitize'; AHU.ozone.on = true; AHU.ozone.closingT = 0; }
      else if (AHU.ozone.closingT > 60) {
        /* 密闭失败出口：60 s 关不严就转故障，不允许无限停在 closing */
        AHU.ozone.closingT = 0;
        AHU.mode = 'FAULT';
        AHU.alarms.unshift({ code: 'E-110', name: '消毒密闭失败 · 阀门未关严', level: 1,
          time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
      }
    } else {
      /* 按实测浓度闭环，不按时间开环投：50 g/h 照旧定时会冲到 30 ppm 以上，
         滤材与密封胶受不了。滞环 18~22 ppm 之间补投 / 停投。 */
      const oz = pv.ozonePpm;
      if (oz < 18) AHU.ozone.on = true;
      else if (oz >= 22) AHU.ozone.on = false;      /* 带内保持上一拍 */
      pv.ozonePpm = Math.max(0, Math.min(26, oz + (AHU.ozone.on ? 0.3 : -0.06)));
      AHU.ozone.totalMin = (AHU.ozone.totalMin || 0) + 1 / 60;
      /* 达标（>=18 ppm）才累计维持时间；掉出去只暂停，不清零 */
      if (pv.ozonePpm >= 18) AHU.ozone.hold = Math.min(3600, (AHU.ozone.hold || 0) + 1);
      if ((AHU.ozone.hold || 0) >= 3600) {
        AHU.mode = 'PURGE'; AHU.ozone.phase = 'purge'; AHU.ozone.on = false;
        AHU.ozone.remain = 30 * 60;
      }
    }
  } else if (purging) {
    /* 排残：新风全开 + 排风全开 + 风机 50 Hz（L-18） */
    out.freshDamper = Math.min(100, out.freshDamper + 8);
    out.exhaustDamper = Math.min(100, out.exhaustDamper + 8);
    out.returnDamper = Math.max(0, out.returnDamper - 8);
    AHU.ozone.on = false;
    AHU.ozone.remain = Math.max(0, AHU.ozone.remain - 1);
    /* 换气稀释：C(t) = C0·e^(-Q·t/V)，与当前浓度成正比，而不是固定速率 */
    pv.ozonePpm = Math.max(0, pv.ozonePpm * (1 - 0.055 * (out.vfd / 50)));
    /* 解除判据只认实测 AI('ozone')，连续 5 拍（5 s）达标才放行；传感器断线一律不放行（ds r2-Q5）。
       pv.ozonePpm 只用来画演示趋势，不进解除逻辑。 */
    const ozM = AI('ozone');
    if (ozM != null && ozM < 0.1) AHU.ozone.okT = (AHU.ozone.okT || 0) + 1;
    else AHU.ozone.okT = 0;
    if (AHU.ozone.remain === 0) {
      if (AHU.ozone.okT >= 5) {
        AHU.mode = 'STANDBY'; AHU.ozone.phase = 'idle'; AHU.ozone.okT = 0; AHU.ozone.overT = 0;
        clearAlarmActive('E-105');
      } else {
        /* wb r2 第2问：传感器漂移（0.11~0.12 ppm 徘徊）会让机组无限期卡在排残，
           给延长排残 + 超时报警，但绝不按模型值放行（ds r1「安全判据只用实测值」）。 */
        AHU.ozone.overT = (AHU.ozone.overT || 0) + 1;
        if (AHU.ozone.overT % 300 === 1) {
          raiseAlarm('E-105', `排残超时 · 实测 ${ozM == null ? '断线' : ozM.toFixed(2) + ' ppm'} 未达 0.1ppm · 继续排残`, 2, { key: 'E-105|over', manual: true });
        }
        if (AHU.ozone.overT > 7200) {
          AHU.mode = 'FAULT';
          raiseAlarm('E-105', '排残 2 h 仍未达标 · 转故障并保持门禁锁定', 1, { key: 'E-105|fail', manual: true });
        }
      }
    }
  } else {
    AHU.ozone.on = false;
    AHU.ozone.phase = 'idle';
    AHU.ozone.remain = 0;
    AHU.ozone.hold = 0;
    pv.ozonePpm = Math.max(0, pv.ozonePpm - 0.05);
  }

  /* --- L-39 切季断流互锁：六态状态机，每态 120 s 超时回退 ---
     铁律（ds 裁决第2条）：状态机不许写任何 DI，也不许用指令值冒充关到位；
     close 只认阀门关到位反馈 AHU.pos，stopSrc/flowOff 只认 FS-201 硬接点。 */
  const SS = AHU.seasonSwitch;
  if (SS && SS.phase !== 'idle') {
    SS.t += 1;
    const toAlarm = (code, name) => raiseAlarm(code, name, 2);
    if (SS.phase === 'close') {
      if (AHU.pos.cool === 0 && AHU.pos.heat === 0) { SS.phase = 'stopSrc'; SS.t = 0; }
    } else if (SS.phase === 'stopSrc') {
      /* 源侧停泵是现场动作：演示由 sim.sourceStop 模拟，固件由冷机通讯回执确认 */
      if (AHU.source.flow === false) { SS.phase = 'flowOff'; SS.t = 0; }
    } else if (SS.phase === 'flowOff') {
      /* 断流必须真实存在（FS-201 断），不许靠 SS.t 计时器自证 */
      if (DI('FS201') !== true || AHU.sim.sourceStop) { SS.phase = 'tempFall'; SS.t = 0; }
    } else if (SS.phase === 'tempFall') {
      const retM = AI('chwReturn'), supM = AI('chwSupply');
      const dT = (retM != null && supM != null) ? Math.abs(retM - supM) : null;
      /* 只认实测温差 <2 K；无 SS.t 兜底放行，超时走 120 s 回退 */
      if (dT != null && dT < 2) {
        AHU.season = SS.target; AHU.seasonMode = SS.target === 'summer' ? 'summer' : SS.target === 'winter' ? 'winter' : 'auto';
        AHU.seasonHold = 0; AHU.seasonPending = null;
        SS.phase = 'done'; SS.t = 0;
        toAlarm('E-510', `切季完成 · 已进${SS.target === 'winter' ? '冬季' : SS.target === 'summer' ? '夏季' : '过渡季'}`);
      }
    } else if (SS.phase === 'done') {
      if (SS.t >= 3) { SS.phase = 'idle'; SS.t = 0; SS.target = null; }
    }
    if (SS.t > 120 && SS.phase !== 'done') {
      toAlarm('E-512', '切季断流超时 · 已回退，季节未切换');
      SS.phase = 'idle'; SS.t = 0; SS.target = null;
    }
  }

  /* --- 季节工况：室外温度决定；自动模式需连续确认才给建议，切换必须人工点头 --- */
  pv.outdoorTemp = +(pv.outdoorTemp + (Math.random() - 0.5) * 0.06).toFixed(1);
  const tOut = pv.outdoorTemp;
  const suggest = tOut >= 20 ? 'summer' : tOut <= 10 ? 'winter' : 'transition';
  if (AHU.seasonSwitch && AHU.seasonSwitch.phase !== 'idle') {
    /* 切季过程中由状态机掌管 season，自动判定暂停 */
  } else if (AHU.seasonMode !== 'auto') {
    AHU.season = AHU.seasonMode;
    AHU.seasonPending = null;
    AHU.seasonHold = 0;
  } else if (suggest !== AHU.season) {
    AHU.seasonHold += 1;
    if (AHU.seasonHold >= 8) AHU.seasonPending = suggest;   // 演示压缩为 8 s，实际为连续 7 天日均
  } else {
    AHU.seasonHold = 0;
    AHU.seasonPending = null;
  }

  /* --- L-07 防冻（执行体）：FRZ-101 断 或 SPT-101 <2 ℃ → 不停热水阀、投循环泵、关新风、60 s 后停风机
     判据只认实测；SPT-101 断线按 E-304 处理，此时冷热阀全部归零（安全默认） --- */
  const coilM = AI('coilTemp');
  const coilFault = coilM == null;
  const freezeActive = DI('FRZ101') === false || (coilM != null && coilM < 2);
  AHU.out.freezePump = freezeActive ? 1 : 0;
  if (coilFault) {
    /* 断线 → 该回路安全默认：冷 0 / 热 0 / 湿 0，禁止保持上次输出 */
    out.coolValve = 0; out.heatValve = 0; out.humidValve = 0;
    raiseAlarm('E-304', 'SPT-101 断线（<3.6 mA / >21 mA）· 冷/热/湿已切安全默认', 2);
    AHU.freezeT = 0;
  } else if (freezeActive) {
    if (AHU.mode !== 'OFF' || out.heatValve > 0) out.freshDamper = Math.max(0, out.freshDamper - 20);
    AHU.freezeT = (AHU.freezeT || 0) + 1;
    raiseAlarm('E-102', '防冻保护动作 · 热水阀保持、投循环泵', 1, { manual: true });
    if (AHU.freezeT >= 60 && AHU.mode !== 'OFF') AHU.mode = 'FAULT';
  } else {
    AHU.freezeT = 0;
    clearAlarmActive('E-102');
  }

  /* --- L-23 消防：FD-101 闭合 → 停机、关新风/回风、开排风（硬接线由安全继电器直切，软件只跟随） --- */
  if (DI('FD101')) {
    AHU.mode = 'FAULT';
    out.freshDamper = 0; out.returnDamper = 0; out.exhaustDamper = 100;
    out.coolValve = 0; out.heatValve = 0; out.humidValve = 0;
    raiseAlarm('E-103', '消防联动 · 停机排烟', 1, { manual: true });
  } else {
    clearAlarmActive('E-103');
  }

  /* --- L-09 风机故障：VFD-101-FAULT 闭合 → 停加热/加湿、关冷热阀、转 FAULT（L-09 执行体） --- */
  /* wb r2 第3问：瞬态抖动不要来回跳 FAULT，连续 3 拍（3 s）确认才算 */
  AHU.vfdFaultT = DI('VFD101_FAULT') ? (AHU.vfdFaultT || 0) + 1 : 0;
  if (AHU.vfdFaultT >= 3) {
    out.coolValve = 0; out.heatValve = 0; out.humidValve = 0;
    out.vfd = Math.max(0, out.vfd - 20);
    AHU.mode = 'FAULT';
    raiseAlarm('E-101', '送风机故障 · 已停加热加湿、关冷热阀', 1, { manual: true });
  } else {
    clearAlarmActive('E-101');
  }

  /* --- 负压倒灌：无条件立即报警，正负分开计数 --- */
  const negAlarm = AHU.alarms.find((a) => a.code === 'E-307');
  if (pv.roomDP < 0) {
    if (!negAlarm) {
      AHU.alarms.unshift({ code: 'E-307', name: '房间负压（外部空气倒灌）', level: 1,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    } else negAlarm.active = true;
  } else if (negAlarm) negAlarm.active = false;

  /* --- 过滤器阻力 --- */
  AHU.filters.forEach((f) => { f.dp = +(f.dp + Math.random() * 0.02).toFixed(0); });

  pushHistory('temp', pv.supplyTemp);
  pushHistory('rh', pv.supplyRH);
  pushHistory('dp', pv.roomDP);
}

function pushHistory(k, v) {
  const arr = AHU.history[k];
  arr.push(v);
  if (arr.length > 120) arr.shift();
}

/* 报警判定：返回新增的报警
   去重按 code+active；条件消失清 active、保留 latched 等人工复位（ds 裁决第3条） */
function evaluateAlarms() {
  const pv = AHU.pv, sp = AHU.sp;
  const hit = [];

  const raise = (code, name, level, opts) => { if (raiseAlarm(code, name, level, opts)) hit.push(code); };
  const clear = (code) => clearAlarmActive(code);

  /* --- E-304 传感器断线：每路 AI 独立判据，断线即输出安全默认，不许沿上次值 --- */
  const AI_KEYS = ['supplyTemp', 'supplyRH', 'returnTemp', 'returnRH', 'coilTemp',
                   'chwSupply', 'chwReturn', 'hwSupply', 'hwReturn', 'roomDP', 'steamPressure',
                   'ozone'];   /* ds r2-Q5：臭氧必须进断线监视，否则断线时会被当成 0 ppm 放行 */
  const broken = AI_KEYS.filter((k) => AI(k) == null);
  if (broken.length) {
    raise('E-304', `传感器断线：${broken.join('/')} · 对应回路已切安全默认`, 2,
      { manual: true, agg: true, detail: broken.join('/') });
    /* 冷/热/湿回路断线 → 全部归零，禁止保持 */
    /* 臭氧断线只锁门禁、不牵连冷热湿回路（其余回路断线才归零） */
    const wet = broken.filter((k) => k !== 'ozone');
    if (wet.includes('supplyTemp') || wet.includes('coilTemp') || wet.includes('chwReturn')) out_cool() ;
    if (wet.includes('supplyRH') || wet.includes('coilTemp')) out_humid();
  } else {
    clear('E-304');
  }
  function out_cool() { AHU.out.coolValve = 0; AHU.out.heatValve = 0; }
  function out_humid() { AHU.out.humidValve = 0; }

  const st = AI('supplyTemp'), srh = AI('supplyRH'), dp = AI('roomDP');
  if (st != null && Math.abs(st - sp.temp) > 3) raise('E-202', '送风温度超限', 2); else clear('E-202');
  if (srh != null && Math.abs(srh - sp.rh) > 10) raise('E-303', '送风湿度超限', 3); else clear('E-303');
  if (dp != null && dp < 2) raise('E-201', '房间压差过低', 2); else if (dp != null && dp > 5) clear('E-201');
  if (pv.ach < 25 && AHU.mode === 'RUN') raise('E-305', '换气次数不足', 2); else clear('E-305');

  AHU.filters.forEach((f) => {
    const map = { G4: ['E-301', '初效过滤器堵塞', 3], F8: ['E-302', '中效过滤器堵塞', 3], H13: ['E-203', '高效过滤器阻力高', 2] };
    const [code, name, lv] = map[f.id];
    if (f.dp > f.alarm || f.dp >= f.init * 1.5) raise(code, name, lv); else clear(code);
  });

  return hit;
}

function activeAlarms() { return AHU.alarms.filter((a) => a.active); }
/* 顶栏报警条/角标的展示集合：活动 + 锁存待复位；只取 active 会让条件消失未复位的条目消失（Claude r2 P1-12） */
function stripAlarms() { return AHU.alarms.filter((a) => a.active || a.latched); }

/* 臭氧浓度统一格式化：断线一律「未知」，不许拿仿真值顶替（Claude r2 P0-4） */
function fmtOzone() {
  const v = AI('ozone');
  return v == null ? '未知' : v.toFixed(2) + ' ppm';
}
