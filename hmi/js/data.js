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

  /* 演示用硬接线 DI 注入（默认正常态；真实固件改为 Modbus/ADC 读取） */
  di: { FS101: true, FRZ101: true, LS101: true, FD101: false, VFD101_FAULT: false },
  /* L-39 切季六态状态机：idle | close | stopSrc | flowOff | tempFall | done */
  seasonSwitch: { phase: 'idle', t: 0, target: null },

  season: 'summer',                 // summer | winter | transition（控制用的实际工况）
  seasonMode: 'auto',               // auto | summer | winter（用户选择）
  seasonPending: null,              // 自动判定出的建议工况，等工程师确认
  seasonHold: 0,
  ozone: { on: false, remain: 0, phase: 'idle', totalMin: 0 },  // phase: idle | sanitize | purge；remain 单位秒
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

/* 一个采样周期（1 s）的推演
   这块是假数据，但动力学按真机逻辑走：
   温度靠阀门调节、压差靠变频、过滤器压差只增不减 */
/* 含湿量 g/kg（Magnus 式估算），除湿工况用它做被控量，不再用送风相对湿度 */
function humidityRatio(t, rh) {
  const psat = 610.94 * Math.exp(17.625 * t / (t + 243.04));
  const pv = (rh / 100) * psat;
  return (0.622 * pv / (101325 - pv)) * 1000;
}

function tickAHU() {
  const pv = AHU.pv, out = AHU.out, sp = AHU.sp;
  const running = AHU.mode === 'RUN';
  const standby = AHU.mode === 'STANDBY';
  const sanitize = AHU.mode === 'SANITIZE';
  const purgingNow = AHU.mode === 'PURGE';

  /* --- 风机：恒定送风量，不再承担压差；排残必须 50 Hz 才有动力换气（L-18） --- */
  const targetVfd = purgingNow ? 50.0 : standby ? sp.vfdStandby : running ? 43.0 : 0;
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
  if (running && AHU.season === 'summer') {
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
    /* L-07 防冻例外：防冻动作期间不得关断热水阀，否则盘管冻裂 */
    if (AHU.di.FRZ101 !== false && pv.coilTemp >= 2) out.heatValve = Math.max(0, out.heatValve - 4);
  }

  /* L-38(c) 风侧对打实证：除湿工况下双阀同开且送风温度斜率几乎不动（两路互相抵消） */
  AHU.dtslope = AHU.dtslope == null ? 0 : AHU.dtslope * 0.9 + (pv.supplyTemp - (AHU.lastSupplyTemp == null ? pv.supplyTemp : AHU.lastSupplyTemp)) * 0.1;
  AHU.lastSupplyTemp = pv.supplyTemp;
  AHU.pvpvpv = out.coolValve > 20 && out.heatValve > 20;
  AHU.pvpvpvT = AHU.pvpvpv ? (AHU.pvpvpvT || 0) + 1 : 0;
  if (AHU.pvpvpvT >= 60 && Math.abs(AHU.dtslope) < 0.05) {
    out.heatValve = 0; AHU.dehumid = false;
    if (!AHU.alarms.some((a) => a.code === 'E-108' && a.active)) {
      AHU.alarms.unshift({ code: 'E-108', name: '风侧冷热对打 · 已关热侧并退除湿', level: 2,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    }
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
  pv.coilTemp = AHU.di.SPT101_INJECT != null ? AHU.di.SPT101_INJECT : +(pv.supplyTemp - 7.5).toFixed(1);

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
  /* L-38 补充硬约束：过渡季进入除湿时，热泵不得供热（否则 L-02 的 4 h 豁免会放行风侧冷热对打） */
  if (AHU.season !== 'summer' && AHU.dehumid && (AHU.hpTransition || 'cool') === 'heat') {
    AHU.hpTransition = 'cool';
    if (!AHU.alarms.some((a) => a.code === 'E-108' && a.active)) {
      AHU.alarms.unshift({ code: 'E-108', name: '除湿工况逼迫热泵转供冷 · 当日锁定', level: 2,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    }
  }

  /* 纯蒸汽：本机不控发生器本体，只看就绪接点；阀组开度决定实际加湿量 */
  AHU.source.sgReady = AHU.season !== 'summer' && (AHU.mode === 'RUN' || AHU.mode === 'STANDBY');
  AHU.source.steam = AHU.source.sgReady ? 0.32 + out.humidValve / 100 * 0.06 : 0;
  AHU.source.chwReturn = 7.2 + out.coolValve / 100 * 5.4 + (Math.random() - 0.5) * 0.15;
  AHU.source.hwReturn = 62.0 - out.heatValve / 100 * 11.2 + (Math.random() - 0.5) * 0.3;
  /* 水流只认 FS-201 冷冻水流开关硬接点。
     v0.5 曾写"由冷机运行推导"，但冷机台数本身由阀位反推，等于 coolValve→chillerOn→flow 两跳自证。
     现在 flow 与阀位、冷机台数全部解耦：断流就是开关断，不靠任何推导。 */
  AHU.source.flow = AHU.di.FS101 === true;

  /* --- L-31 冷源不可用禁表冷：FS-201 断，或回水温度 >13 ℃ 持续 60 s --- */
  AHU.source.chwHighT = AHU.source.chwReturn > 13 ? (AHU.source.chwHighT || 0) + 1 : 0;
  const chwFail = AHU.di.FS101 !== true || AHU.source.chwHighT >= 60;
  if (chwFail && (out.coolValve > 0 || AHU.dehumid)) {
    out.coolValve = 0;
    AHU.dehumid = false;
    if (!AHU.alarms.some((a) => a.code === 'E-106' && a.active)) {
      AHU.alarms.unshift({ code: 'E-106', name: '冷源不可用 · 表冷已禁', level: 2,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    }
  }

  /* --- 臭氧消毒 60 min → 自动进排残 30 min → 浓度达标回值班 --- */
  const purging = purgingNow;
  if (sanitize) {
    /* 第一步密闭：三阀逐步关到 0，风机降到停（L-16） */
    out.freshDamper = Math.max(0, out.freshDamper - 6);
    out.returnDamper = Math.max(0, out.returnDamper - 6);
    out.exhaustDamper = Math.max(0, out.exhaustDamper - 6);
    const sealed = out.freshDamper === 0 && out.returnDamper === 0 &&
                   out.exhaustDamper === 0 && out.vfd < 1.0;
    if (AHU.ozone.phase === 'closing') {
      AHU.ozone.on = false;              /* 阀门没关严之前绝不投臭氧 */
      AHU.ozone.remain = 60 * 60;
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
      AHU.ozone.on = true;
      AHU.ozone.remain = Math.max(0, AHU.ozone.remain - 1);
      pv.ozonePpm = Math.min(21.5, pv.ozonePpm + 0.06);
      AHU.ozone.totalMin = (AHU.ozone.totalMin || 0) + 1 / 60;
      if (AHU.ozone.remain === 0) {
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
    if (AHU.ozone.remain === 0 && pv.ozonePpm < 0.1) { AHU.mode = 'STANDBY'; AHU.ozone.phase = 'idle'; }
  } else {
    AHU.ozone.on = false;
    AHU.ozone.phase = 'idle';
    AHU.ozone.remain = 0;
    pv.ozonePpm = Math.max(0, pv.ozonePpm - 0.05);
  }

  /* --- L-39 切季断流互锁：六态状态机，每态 120 s 超时回退 --- */
  const SS = AHU.seasonSwitch;
  if (SS && SS.phase !== 'idle') {
    SS.t += 1;
    const toAlarm = (code, name) => {
      if (!AHU.alarms.some((a) => a.code === code && a.active)) {
        AHU.alarms.unshift({ code, name, level: 2,
          time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
      }
    };
    if (SS.phase === 'close') {
      if (out.coolValve === 0 && out.heatValve === 0) { SS.phase = 'stopSrc'; SS.t = 0; }
    } else if (SS.phase === 'stopSrc') {
      if (SS.t === 4) AHU.di.FS101 = false;          /* 模拟源侧响应：4 s 后断流 */
      if (AHU.di.FS101 === false) { SS.phase = 'flowOff'; SS.t = 0; }
    } else if (SS.phase === 'flowOff') {
      if (AHU.di.FS101 === false) { SS.phase = 'tempFall'; SS.t = 0; }
    } else if (SS.phase === 'tempFall') {
      if (AHU.source.chwReturn < 9.5 || SS.t >= 6) {
        AHU.season = SS.target; AHU.seasonMode = SS.target === 'summer' ? 'summer' : SS.target === 'winter' ? 'winter' : 'auto';
        AHU.seasonHold = 0; AHU.seasonPending = null;
        SS.phase = 'done'; SS.t = 0;
        toAlarm('E-510', `切季完成 · 已进${SS.target === 'winter' ? '冬季' : SS.target === 'summer' ? '夏季' : '过渡季'}`);
      }
    } else if (SS.phase === 'done') {
      if (SS.t >= 3) { AHU.di.FS101 = true; SS.phase = 'idle'; SS.t = 0; SS.target = null; }
    }
    if (SS.t > 120 && SS.phase !== 'done') {
      toAlarm('E-512', '切季断流超时 · 已回退，季节未切换');
      AHU.di.FS101 = true; SS.phase = 'idle'; SS.t = 0; SS.target = null;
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

  /* --- L-07 防冻（演示层执行体）：SPT-101 <2 ℃ 或 FRZ-101 断 → 不停热水阀、投循环泵、关新风、60 s 后停风机 --- */
  const freezeActive = AHU.di.FRZ101 === false || pv.coilTemp < 2;
  AHU.out.freezePump = freezeActive ? 1 : 0;
  if (freezeActive) {
    if (AHU.mode !== 'OFF' || out.heatValve > 0) out.freshDamper = Math.max(0, out.freshDamper - 20);
    AHU.freezeT = (AHU.freezeT || 0) + 1;
    if (!AHU.alarms.some((a) => a.code === 'E-102')) {
      AHU.alarms.unshift({ code: 'E-102', name: '防冻保护动作 · 热水阀保持、投循环泵', level: 1,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    }
    if (AHU.freezeT >= 60 && AHU.mode !== 'OFF') AHU.mode = 'FAULT';
  } else { AHU.freezeT = 0; }

  /* --- L-23 消防：FD-101 闭合 → 停机、关新风/回风、开排风 --- */
  if (AHU.di.FD101) {
    AHU.mode = 'FAULT';
    out.freshDamper = 0; out.returnDamper = 0; out.exhaustDamper = 100;
    if (!AHU.alarms.some((a) => a.code === 'E-103')) {
      AHU.alarms.unshift({ code: 'E-103', name: '消防联动 · 停机排烟', level: 1,
        time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
    }
  }

  /* --- L-09 风机故障（演示层只报警，停机留固件）：VFD-101-FAULT 闭合 --- */
  if (AHU.di.VFD101_FAULT && !AHU.alarms.some((a) => a.code === 'E-101')) {
    AHU.alarms.unshift({ code: 'E-101', name: '送风机故障（演示层仅报警）', level: 1,
      time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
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

/* 报警判定：返回新增的报警 */
function evaluateAlarms() {
  const pv = AHU.pv, sp = AHU.sp;
  const hit = [];
  const now = new Date().toTimeString().slice(0, 8);

  const raise = (code, name, level) => {
    if (AHU.alarms.some((a) => a.code === code && a.active)) return;
    AHU.alarms.unshift({ code, name, level, time: now, acked: false, active: true });
    hit.push(code);
  };

  const clear = (code) => {
    AHU.alarms = AHU.alarms.filter((a) => !(a.code === code && a.active));
  };

  if (Math.abs(pv.supplyTemp - sp.temp) > 3) raise('E-202', '送风温度超限', 2); else clear('E-202');
  if (Math.abs(pv.supplyRH - sp.rh) > 10) raise('E-303', '送风湿度超限', 3); else clear('E-303');
  if (pv.roomDP < 2) raise('E-201', '房间压差过低', 2); else if (pv.roomDP > 5) clear('E-201');
  if (pv.ach < 25 && AHU.mode === 'RUN') raise('E-305', '换气次数不足', 2); else clear('E-305');

  AHU.filters.forEach((f) => {
    const map = { G4: ['E-301', '初效过滤器堵塞', 3], F8: ['E-302', '中效过滤器堵塞', 3], H13: ['E-203', '高效过滤器阻力高', 2] };
    const [code, name, lv] = map[f.id];
    if (f.dp > f.alarm || f.dp >= f.init * 1.5) raise(code, name, lv);
  });

  return hit;
}

function activeAlarms() { return AHU.alarms.filter((a) => a.active); }
