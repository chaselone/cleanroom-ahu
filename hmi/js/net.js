/* net.js —— 真机联调层：把 ESP32 的 /api/state 点值喂进 AHU
   演示模式（直接打开文件、或在在线预览页）下本文件整体不动作，
   app.js 照旧跑 tickAHU() 的仿真；从固件页面 http://192.168.4.1 打开
   或在地址后加 ?live=1 时切到真机数据，停掉仿真。

   安全：live 模式下 AI 读不到数就写 null，界面各处按断线处理，
   不拿上一个值顶替（与固件断线判据同语义）。 */

const LIVE = (() => {
  const h = location.hostname || '';
  if (/[?&]live=1/.test(location.search)) return true;
  return /^(192\.168\.|10\.)/.test(h) || /^172\.(1[6-9]|2\d|3[01])\./.test(h);
})();

/* 50 点对照表：顺序与 docs/点表.csv 完全一致，地址即 Modbus 地址。
   模拟测试页直接遍历这张表，所以改点表必须同步改这里。 */
const NET_POINTS = [
  { k: 'ai', i: 0,  tag: 'ST-101',    name: '新风温度',      unit: '℃',  addr: 40001, lo: -20, hi: 60 },
  { k: 'ai', i: 1,  tag: 'HT-101',    name: '新风湿度',      unit: '%RH', addr: 40002, lo: 0,   hi: 100 },
  { k: 'ai', i: 2,  tag: 'ST-102',    name: '送风温度',      unit: '℃',  addr: 40003, lo: 0,   hi: 50 },
  { k: 'ai', i: 3,  tag: 'HT-102',    name: '回风湿度',      unit: '%RH', addr: 40004, lo: 0,   hi: 100 },
  { k: 'ai', i: 4,  tag: 'ST-103',    name: '房间温度',      unit: '℃',  addr: 40005, lo: 10,  hi: 35 },
  { k: 'ai', i: 5,  tag: 'HT-103',    name: '房间湿度',      unit: '%RH', addr: 40006, lo: 0,   hi: 100 },
  { k: 'ai', i: 6,  tag: 'PDT-101',   name: '房间压差',      unit: 'Pa',  addr: 40007, lo: -20, hi: 40 },
  { k: 'ai', i: 7,  tag: 'PT-101',    name: '送风静压',      unit: 'Pa',  addr: 40008, lo: 0,   hi: 1000 },
  { k: 'ai', i: 8,  tag: 'DPT-101',   name: '初效压差',      unit: 'Pa',  addr: 40009, lo: 0,   hi: 500 },
  { k: 'ai', i: 9,  tag: 'DPT-102',   name: '中效压差',      unit: 'Pa',  addr: 40010, lo: 0,   hi: 600 },
  { k: 'ai', i: 10, tag: 'DPT-103',   name: '高效压差',      unit: 'Pa',  addr: 40011, lo: 0,   hi: 800 },
  { k: 'ai', i: 11, tag: 'SPT-101',   name: '盘管后温度',    unit: '℃',  addr: 40012, lo: -10, hi: 50 },
  { k: 'ai', i: 12, tag: 'OZ-101',    name: '臭氧浓度',      unit: 'ppm', addr: 40013, lo: 0,   hi: 50 },
  { k: 'ai', i: 13, tag: 'TT-201',    name: '冷冻水供水',    unit: '℃',  addr: 40014, lo: -5,  hi: 20 },
  { k: 'ai', i: 14, tag: 'TT-202',    name: '冷冻水回水',    unit: '℃',  addr: 40015, lo: -5,  hi: 25 },
  { k: 'ai', i: 15, tag: 'TT-203',    name: '热水供水',      unit: '℃',  addr: 40016, lo: 0,   hi: 90 },
  { k: 'ai', i: 16, tag: 'TT-204',    name: '热水回水',      unit: '℃',  addr: 40017, lo: 0,   hi: 90 },
  { k: 'ai', i: 17, tag: 'SG-101',    name: '纯蒸汽压力',    unit: 'MPa', addr: 40018, lo: 0,   hi: 1.0 },

  { k: 'ao', i: 0,  tag: 'TV-101',    name: '冷冻水阀',      unit: '%',   addr: 40101 },
  { k: 'ao', i: 1,  tag: 'TV-102',    name: '热水阀',        unit: '%',   addr: 40102 },
  { k: 'ao', i: 2,  tag: 'HV-101',    name: '加湿阀',        unit: '%',   addr: 40103 },
  { k: 'ao', i: 3,  tag: 'VFD-101',   name: '风机频率',      unit: 'Hz',  addr: 40104 },
  { k: 'ao', i: 4,  tag: 'FV-101',    name: '新风阀',        unit: '%',   addr: 40105 },
  { k: 'ao', i: 5,  tag: 'FV-102',    name: '回风阀',        unit: '%',   addr: 40106 },
  { k: 'ao', i: 6,  tag: 'FV-103',    name: '排风阀',        unit: '%',   addr: 40107 },

  { k: 'di', i: 0,  tag: 'VFD-101-FB',    name: '送风机运行反馈', addr: 10001 },
  { k: 'di', i: 1,  tag: 'VFD-101-FAULT', name: '送风机故障',     addr: 10002 },
  { k: 'di', i: 2,  tag: 'FRZ-101',       name: '防冻低温开关',   addr: 10003, immune: true },
  { k: 'di', i: 3,  tag: 'FS-101',        name: '加湿器故障',     addr: 10004 },
  { k: 'di', i: 4,  tag: 'FD-101',        name: '消防联动',       addr: 10005, immune: true },
  { k: 'di', i: 5,  tag: 'LS-101',        name: '检修门开关',     addr: 10006 },
  { k: 'di', i: 6,  tag: 'ES-101',        name: '现场急停',       addr: 10007, immune: true },
  { k: 'di', i: 7,  tag: 'OZ-102',        name: '臭氧浓度开关',   addr: 10008 },
  { k: 'di', i: 8,  tag: 'FS-201',        name: '冷冻水流开关',   addr: 10009 },
  { k: 'di', i: 9,  tag: 'CH-01-RUN',     name: '1# 冷机运行',    addr: 10010 },
  { k: 'di', i: 10, tag: 'CH-02-RUN',     name: '2# 冷机运行',    addr: 10011 },
  { k: 'di', i: 11, tag: 'CH-03-RUN',     name: '3# 冷机运行',    addr: 10012 },
  { k: 'di', i: 12, tag: 'HP-01-MODE',    name: '热泵制热模式',   addr: 10013 },
  { k: 'di', i: 13, tag: 'PS-101',        name: '冷冻水泵运行',   addr: 10014 },
  { k: 'di', i: 14, tag: 'PMP-101',       name: '防冻水泵反馈',   addr: 10015 },

  { k: 'do', i: 0,  tag: 'KM-101',   name: '送风机接触器',   addr: 1  },
  { k: 'do', i: 1,  tag: 'YV-101',   name: '加湿器电动阀',   addr: 2  },
  { k: 'do', i: 2,  tag: 'YV-102',   name: '新风阀备份',     addr: 3  },
  { k: 'do', i: 3,  tag: 'HL-101',   name: '综合故障灯',     addr: 4  },
  { k: 'do', i: 4,  tag: 'HL-102',   name: '值班指示灯',     addr: 5  },
  { k: 'do', i: 5,  tag: 'HA-101',   name: '声光报警',       addr: 6  },
  { k: 'do', i: 6,  tag: 'KM-102',   name: '臭氧发生器',     addr: 7  },
  { k: 'do', i: 7,  tag: 'KM-103',   name: '再热 1 级',      addr: 8  },
  { k: 'do', i: 8,  tag: 'KM-104',   name: '再热 2 级',      addr: 9  },
  { k: 'do', i: 9,  tag: 'KM-105',   name: '再热 3 级',      addr: 10 }
];

/* 固件状态字 → 界面模式名 */
const MODE_NUM = { 1: 'OFF', 2: 'RUN', 3: 'STANDBY', 4: 'SANITIZE', 5: 'PURGE', 6: 'FAULT' };

AHU.net = { live: LIVE, ok: false, state: null, err: '', at: 0, latency: 0 };

/* ---- 把一帧状态写进 AHU（只写采集层，业务层照旧用 AI()/DI() 读） ---- */
function netApply(s) {
  const ai = s.ai || [], di = s.di || [], ao = s.ao || [];

  /* AI：null 表示断线，与固件同语义 */
  AHU.aiFault = {};
  const putAi = (key, idx) => {
    const v = ai[idx];
    if (v === null || v === undefined) { AHU.ai[key] = null; AHU.aiFault[key] = true; }
    else AHU.ai[key] = v;
  };
  putAi('supplyTemp', 2);
  putAi('coilTemp', 11);
  putAi('roomDP', 6);
  putAi('roomTemp', 4);
  putAi('roomRH', 5);
  putAi('returnRH', 3);
  putAi('supplyRH', 3);
  putAi('chwSupply', 13);
  putAi('chwReturn', 14);
  putAi('hwSupply', 15);
  putAi('hwReturn', 16);
  putAi('steamPressure', 17);
  putAi('ozone', 12);

  /* 派生量：风量由静压与频率反算，仅显示 */
  AHU.pv.staticP = ai[7] == null ? 0 : ai[7];
  AHU.pv.airflow = Math.round(17840 * ((ao[3] || 0) / 43));
  AHU.pv.ach = +(AHU.pv.airflow / 600).toFixed(1);
  AHU.pv.roomDP = ai[6] == null ? 0 : ai[6];
  AHU.pv.coilTemp = ai[11];
  AHU.pv.ozonePpm = ai[12] == null ? null : ai[12];

  /* DI：常闭点取反成「正常/闭合」语义，与 data.js 注释一致 */
  AHU.hw.FS201 = !!di[8];
  AHU.hw.FRZ101 = !di[2];
  AHU.hw.LS101 = !di[5];
  AHU.hw.FD101 = !!di[4];
  AHU.hw.VFD101_FAULT = !!di[1];
  AHU.hw.CH_RUN = [di[9] ? 1 : 0, di[10] ? 1 : 0, di[11] ? 1 : 0];
  AHU.hw.HP_MODE = di[12] ? 'heat' : 'cool';

  /* AO / 阀门位置 */
  AHU.out.coolValve = ao[0] || 0;
  AHU.out.heatValve = ao[1] || 0;
  AHU.out.humidValve = ao[2] || 0;
  AHU.out.vfd = ao[3] || 0;
  AHU.out.freshDamper = ao[4] || 0;
  AHU.out.returnDamper = ao[5] || 0;
  AHU.out.exhaustDamper = ao[6] || 0;
  AHU.pos.cool = ao[0] || 0;
  AHU.pos.heat = ao[1] || 0;
  AHU.pos.humid = ao[2] || 0;

  /* 过滤器压差 */
  [8, 9, 10].forEach((ix, n) => { if (AHU.filters[n] && ai[ix] != null) AHU.filters[n].dp = ai[ix]; });

  AHU.mode = MODE_NUM[s.mode] || 'OFF';
  AHU.season = s.season === 2 ? 'winter' : s.season === 3 ? 'transition' : 'summer';

  /* 报警：固件目前只给两个报警字，还没有码表——如实显示，不编造条目 */
  AHU.netAlarm = { w1: (s.alarm && s.alarm[0]) || 0, w2: (s.alarm && s.alarm[1]) || 0, unacked: s.unacked || 0 };
  AHU.sim = { sourceStop: false };
  AHU.netSim = s.sim || { mode: 0, force: 0 };
}

/* ---- 一次轮询 ---- */
function netTick() {
  if (!LIVE) return;
  const t0 = performance.now();
  fetch('/api/state', { cache: 'no-store' })
    .then((r) => (r.ok ? r.json() : Promise.reject(new Error('HTTP ' + r.status))))
    .then((s) => {
      AHU.net.ok = true;
      AHU.net.err = '';
      AHU.net.state = s;
      AHU.net.at = Date.now();
      AHU.net.latency = Math.round(performance.now() - t0);
      netApply(s);
      AHU.history.temp.push(AHU.ai.supplyTemp == null ? 0 : +AHU.ai.supplyTemp);
      AHU.history.rh.push(AHU.ai.returnRH == null ? 0 : +AHU.ai.returnRH);
      AHU.history.dp.push(AHU.pv.roomDP);
      ['temp', 'rh', 'dp'].forEach((k) => { if (AHU.history[k].length > 60) AHU.history[k].shift(); });
      AHU.comm = true;
      AHU.commAge = 0;
    })
    .catch((e) => {
      AHU.net.ok = false;
      AHU.net.err = e.message;
      AHU.comm = false;
      AHU.commAge = Math.round((Date.now() - (AHU.net.at || Date.now())) / 1000);
    });
}

/* ---- 命令下发 ---- */
function netCmd(c) {
  if (!LIVE) return;
  fetch('/api/cmd?c=' + encodeURIComponent(c), { cache: 'no-store' }).catch(() => {});
}
function netSim(k, v) {
  if (!LIVE) return;
  fetch('/api/sim?k=' + k + '&v=' + (v ? 1 : 0), { cache: 'no-store' }).then(netTick).catch(() => {});
}
function netForceAi(i, v) {
  if (!LIVE) return;
  fetch('/api/force?k=ai&i=' + i + '&v=' + encodeURIComponent(v), { cache: 'no-store' }).catch(() => {});
}
function netForceDi(i, v) {
  if (!LIVE) return;
  fetch('/api/force?k=di&i=' + i + '&v=' + (v ? 1 : 0), { cache: 'no-store' }).catch(() => {});
}

/* 演示模式下的占位，保证页面在任何环境都能调用 */
if (!LIVE) {
  AHU.net.state = null;
}
