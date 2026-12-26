/* 数据层：模拟点位 + 采集趋势
   真实固件里这一层换成 Modbus/ADC 读取，其余代码不用改。 */

const AHU = {
  mode: 'RUN',                       // OFF | STANDBY | RUN | SANITIZE | FAULT
  comm: true,
  sp: { temp: 20, rh: 50, dp: 10, vfdStandby: 25 },

  pv: {
    supplyTemp: 20.3, supplyRH: 49.2,
    returnTemp: 26.1, returnRH: 56.4,
    roomTemp: 22.4, roomRH: 51.8,
    roomDP: 10.6, staticP: 618, airflow: 17840, ach: 29.7,
    coilTemp: 12.5
  },

  out: { coolValve: 41, heatValve: 0, humidValve: 16, vfd: 43.0, freshDamper: 34, returnDamper: 66, exhaustDamper: 18 },

  ozone: { on: false, remain: 0 },          // 臭氧消毒：运行中 / 剩余分钟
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
function tickAHU() {
  const pv = AHU.pv, out = AHU.out, sp = AHU.sp;
  const running = AHU.mode === 'RUN';
  const standby = AHU.mode === 'STANDBY';
  const sanitize = AHU.mode === 'SANITIZE';

  /* --- 风机：恒定送风量，不再承担压差 --- */
  const targetVfd = standby ? sp.vfdStandby : running ? 43.0 : 0;
  out.vfd += (targetVfd - out.vfd) * 0.06;
  pv.airflow = Math.round(17840 * (out.vfd / 43.0) * (1 + (Math.random() - 0.5) * 0.008));
  pv.staticP = Math.round(618 * (out.vfd / 43.0) * (1 + (Math.random() - 0.5) * 0.005));
  pv.ach = +(pv.airflow / 600).toFixed(1);

  /* --- 温度 / 除湿 --- */
  const dt = pv.supplyTemp - sp.temp;
  const needDehum = running && pv.supplyRH > sp.rh + 2;   // 湿度超上限 2 %RH 触发除湿
  AHU.dehumid = needDehum;

  if (running) {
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
    out.heatValve = Math.max(0, out.heatValve - 4);
  }

  const cooling = out.coolValve / 100 * 0.9;
  const heating = out.heatValve / 100 * 0.7;
  pv.supplyTemp += (26.1 - pv.supplyTemp) * 0.012 - cooling * 0.06 + heating * 0.05 + (Math.random() - 0.5) * 0.04;
  pv.supplyTemp = +Math.max(-5, Math.min(45, pv.supplyTemp)).toFixed(2);

  /* --- 湿度 --- */
  if (running) {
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
  pv.coilTemp = +(pv.supplyTemp - 7.5).toFixed(1);

  /* --- 压差：回风阀主控，排风阀辅控 --- */
  const dpErr = sp.dp - pv.roomDP;
  if (running) {
    out.returnDamper = Math.max(20, Math.min(95, out.returnDamper + dpErr * 2.2));
    out.exhaustDamper = Math.max(5, Math.min(60, out.exhaustDamper + dpErr * 0.8));
  } else if (standby) {
    out.returnDamper = Math.max(20, Math.min(95, out.returnDamper + (sp.dp * 0.5 - pv.roomDP) * 2.0));
  }
  pv.roomDP = +(pv.roomDP + dpErr * 0.05 + (Math.random() - 0.5) * 0.1).toFixed(1);

  /* --- 臭氧消毒 --- */
  if (sanitize) {
    out.freshDamper = Math.max(0, out.freshDamper - 6);
    out.returnDamper = Math.max(0, out.returnDamper - 6);
    out.exhaustDamper = 0;
    AHU.ozone.on = true;
    AHU.ozone.remain = AHU.ozone.remain || 60;
  } else {
    AHU.ozone.on = false;
    AHU.ozone.remain = 0;
  }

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
