/* 应用层：路由、刷新、交互 */

const ROUTES = {
  overview: { title: '主控', render: () => V.overview() },
  flow:     { title: '主控', render: () => V.overview() },
  process:  { title: '主控', render: () => V.overview() },
  climate:  { title: '温湿度', render: () => V.climate(), after: drawClimate },
  airflow:  { title: '风量与压差', render: () => V.airflow(), after: drawAirflow },
  filters:  { title: '过滤器', render: () => V.filters() },
  alarms:   { title: '报警', render: () => V.alarms() },
  config:   { title: '机组组态', render: () => V.config() },
  settings: { title: '参数设置', render: () => V.settings() },
  sim:      { title: '模拟测试', render: () => V.sim() }
};

let current = 'overview';

function route() {
  const key = (location.hash.replace('#/', '') || 'overview').split('?')[0];
  current = ROUTES[key] ? key : 'overview';
  render();

  document.querySelectorAll('.nav-item').forEach((el) => {
    el.classList.toggle('active', el.getAttribute('href') === '#/' + current);
  });
}

function render() {
  const view = document.getElementById('view');
  const r = ROUTES[current];
  const scrollTop = view.scrollTop;
  view.innerHTML = r.render();
  view.scrollTop = scrollTop;
  if (r.after) r.after();
  bindView();
  if (current === 'sim') bindSim();
}

/* ---- 画布 ---- */
function drawClimate() {
  /* 量程固定：温度 16~26 ℃、湿度 30~70 %RH（与设定可调范围一致），带设定线。
     原来按当段极值自动缩放，°C 级噪声会被画成剧烈波动（评审 P1-12） */
  const t = AHU.history.temp, rh = AHU.history.rh;
  C.line(document.getElementById('c-temp'), [t], { min: 16, max: 26, colors: ['var(--cyan)'], sp: AHU.sp.temp, unit: '℃' });
  C.line(document.getElementById('c-rh'), [rh], { min: 30, max: 70, colors: ['var(--violet)'], sp: AHU.sp.rh, unit: '%' });
}
function drawAirflow() {
  const d = AHU.history.dp;
  C.line(document.getElementById('c-dp'), [d], { min: -20, max: 40, colors: ['var(--ok)'], sp: AHU.sp.dp, unit: 'Pa' });
}

/* ---- 顶栏与报警条 ---- */
function renderChrome() {
  const st = document.getElementById('run-state');
  const map = { RUN: ['运行', ''], STANDBY: ['值班', 'state-standby'], OFF: ['停机', 'state-off'],
    SANITIZE: ['消毒中', 'state-sanitize'], PURGE: ['排残中', 'state-purge'], FAULT: ['故障', 'state-fault'] };
  const [txt, cls] = map[AHU.mode];
  st.className = 'run-state ' + cls;
  st.querySelector('.state-txt').textContent = txt;

  const act = stripAlarms();
  const activeN = activeAlarms().length;
  const badge = document.getElementById('nav-badge');
  badge.textContent = activeN;
  badge.hidden = activeN === 0;

  /* 报警条：未确认的单独标出来并闪烁，避免"看见了但以为是旧的"；worst 从未确认里挑，别拿已确认的旧报警占位 */
  const strip = document.getElementById('alarm-strip');
  if (act.length) {
    const unackedList = act.filter((a) => !a.acked);
    const worst = (unackedList.length ? unackedList : act).slice().sort((a, b) => a.level - b.level)[0];
    const unacked = unackedList.length;
    strip.hidden = false;
    strip.className = 'alarm-strip lv-' + worst.level + (unacked ? ' unacked' : '');
    strip.innerHTML = `<span class="lv">${lvlName(worst.level)}</span>
      <span>${worst.name}（${worst.code}）</span>
      ${unacked ? `<span class="unack">${unacked} 条待确认</span>` : ''}
      <span class="more">共 ${act.length} 条 · 点击查看 →</span>`;
  } else {
    strip.hidden = true;
  }

  /* 臭氧 / 门禁：只要浓度可能不为 0 就必须常驻，不能因为切了模式就消失（评审 P0-2） */
  const oz = document.getElementById('oz-strip');
  const ozppm = AI('ozone');
  const inGas = AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE';
  const stillGas = ozppm == null ? inGas : ozppm >= 0.1;
  /* 断线时不能因为「不在消毒/排残」就把条藏起来：可能仍有残臭氧，此时必须常驻「浓度未知 · 禁止进入」（ds r2-Q5） */
  const ozFitted = (loadConfig().ozone === 'yes');
  if (inGas || stillGas || (ozppm == null && ozFitted)) {
    const closing = AHU.mode === 'SANITIZE' && AHU.ozone.phase === 'closing';
    const mm = String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0');
    const ss = String(AHU.ozone.remain % 60).padStart(2, '0');
    const ppmTxt = ozppm == null ? '<b style="color:#f87171">浓度未知</b>' : `<b>${ozppm.toFixed(2)} ppm</b>`;
    let gate;
    if (ozppm == null) gate = '臭氧浓度未知 · <b>禁止进入</b>';
    else if (inGas) gate = '门禁应锁定 · 未退出消毒/排残，不得进入';
    else if (ozppm >= 0.1) gate = '门禁应锁定 · &lt;0.1 ppm 才解锁';
    else gate = '浓度已达标 · 门禁可解除';
    oz.hidden = false;
    oz.className = 'oz-strip' + (ozppm == null || ozppm >= 0.1 ? ' danger' : ' ok');
    const lvTxt = ozppm == null ? '传感器断线 · 浓度未知'
      : inGas ? (closing ? '关阀密闭中（未投臭氧）' : AHU.mode === 'SANITIZE' ? '臭氧消毒中' : '排残中 · 风机 50 Hz')
      : '残留臭氧未散尽';
    oz.innerHTML = `<span class="lv">${lvTxt}</span>
      ${inGas ? `<span>剩余 <b>${mm}:${ss}</b></span>` : '<span>已退出消毒，等待浓度回落</span>'}
      <span>浓度 ${ppmTxt}</span>
      <span class="more">${gate}</span>`;
  } else {
    oz.hidden = true;
  }

  /* 切季六态：提到顶部常驻，不再只藏在冷热源卡里的 12 px 小字（评审 P1-17） */
  const ss2 = document.getElementById('season-strip');
  if (ss2) {
    const sw = AHU.seasonSwitch;
    if (sw && sw.phase !== 'idle') {
      const name = { close: '关闭冷热阀', stopSrc: '等待源侧停泵', flowOff: '确认水流已断', tempFall: '等水温回落', done: '复位并切工况' }[sw.phase] || sw.phase;
      ss2.hidden = false;
      ss2.innerHTML = `<span class="lv">切季进行中 → ${seasonName(sw.target)}</span>
        <span>当前阶段 <b>${name}</b> · ${sw.t}s</span>
        <span class="more">切季进行中 · 期间禁止改热泵模式</span>`;
    } else {
      ss2.hidden = true;
    }
  }

  /* 页脚：通讯、控制来源、数据新鲜度必须是真状态，不能写死（评审 P0-7） */
  const ctrl = document.getElementById('sb-ctrl');
  if (ctrl) ctrl.innerHTML = AHU.comm === false
    ? '<i class="bad"></i>通讯中断 · 本地保持'
    : '<i></i>本地控制 · 正常';
  const bms = document.getElementById('sb-bms');
  if (bms) bms.textContent = 'BMS 通讯：' + (AHU.comm === false ? '已断开' : '已连接');
  const scan = document.getElementById('sb-scan');
  if (scan) {
    const age = Math.round((Date.now() - (AHU.lastTick || Date.now())) / 1000);
    scan.textContent = AHU.comm === false ? '数据未刷新 ' + age + ' s' : '采样 1 s';
    scan.className = age > 3 ? 'stale' : '';
  }

  document.getElementById('clock').textContent = new Date().toTimeString().slice(0, 8);
}

/* ---- 事件绑定 ---- */
function bindView() {
  /* 页内跳转：每次重绘后重新绑定（视图被整段替换，旧监听会丢） */
  document.querySelectorAll('[data-jump]').forEach((a) => {
    a.onclick = (e) => {
      e.preventDefault();
      const t = document.querySelector(a.getAttribute('data-jump'));
      if (t) t.scrollIntoView({ behavior: 'smooth', block: 'start' });
    };
  });

  document.querySelectorAll('[data-ack]').forEach((b) => {
    b.onclick = () => {
      const code = b.dataset.ack;
      const a = AHU.alarms.find((x) => x.code === code && x.active);
      if (a) { a.acked = true; render(); renderChrome(); }
    };
  });

  /* 报警复位：只清「条件已消失」的；条件仍在的只做确认，不许清（ds 裁决第3条） */
  document.querySelectorAll('[data-ack-all]').forEach((b) => {
    b.onclick = () => { AHU.alarms.forEach((a) => { a.acked = true; }); render(); renderChrome(); };
  });
  document.querySelectorAll('[data-reset-all]').forEach((b) => {
    b.onclick = () => {
      resetAllAlarms();
      render(); renderChrome();
      if (AHU.mode !== 'FAULT') modal('已复位', '条件已消失的报警已清除；条件仍成立的一条都没动。', '知道了', null);
      else modal('仍有条件成立的报警', '这些故障还没消失，机组保持故障态。先处理现场（复位变频器、关门、等盘管回升），再回来复位。', '知道了', null);
    };
  });
  document.querySelectorAll('[data-reset]').forEach((b) => {
    b.onclick = () => { resetAlarm(b.dataset.reset); render(); renderChrome(); };
  });

  /* 组态选择：只改草稿，不落盘；点「应用并生效」才写（评审 P0-6） */
  document.querySelectorAll('[data-cfg]').forEach((b) => {
    b.onclick = () => {
      const [key, id] = b.dataset.cfg.split(':');
      const dim = CONFIG_SCHEMA.find((d) => d.key === key);
      if (dim && !dim.hot && AHU.mode !== 'OFF') {
        modal('运行中不能改组态', `当前<b>${modeName(AHU.mode)}</b>，结构性组态已锁定。<br>组态改的是 I/O 分配与安全联锁集合，运行中修改会在阀门动作过程中抽走保护。<br><br>请先切到「停机」并确认无消毒、无排残，再调整。`, '知道了', null);
        return;
      }
      if (!CFG_DRAFT) CFG_DRAFT = { ...loadConfig() };
      if (CFG_DRAFT[key] === id) return;
      CFG_DRAFT[key] = id;
      render();
    };
  });

  /* 应用草稿：先查组合冲突，阻断级冲突不许应用 */
  const applyBtn = document.querySelector('[data-cfg-apply]');
  if (applyBtn) applyBtn.onclick = () => {
    if (!CFG_DRAFT) return;
    if (AHU.mode !== 'OFF') {
      modal('运行中不能应用组态', `当前 <b>${{ RUN: '运行', STANDBY: '值班', SANITIZE: '消毒', PURGE: '排残', FAULT: '故障' }[AHU.mode] || AHU.mode}</b>。改 I/O 分配与安全联锁必须在停机状态生效——运行中落盘等于带电改线。<br><br>先停止机组（或走完排残），再回来点「应用并生效」；草稿会一直留着。`, '知道了', null);
      return;
    }
    const conf = configConflicts(CFG_DRAFT);
    const block = conf.filter((x) => x.level === 'block');
    if (block.length) {
      modal('组合冲突，不能应用', block.map((x) => `<b>✕ ${x.text}</b><br>${x.why}`).join('<br><br>'), '回去改', null);
      return;
    }
    const before = computeConfig(loadConfig());
    const next = { ...CFG_DRAFT };
    const after = computeConfig(next);
    const labels = CONFIG_SCHEMA.map((d) => {
      const a = optionOf(d.key, loadConfig()[d.key]);
      const bb = optionOf(d.key, next[d.key]);
      return a && bb && a.id !== bb.id ? `${d.name}：${a.label} → <b>${bb.label}</b>` : '';
    }).filter(Boolean);
    saveConfig(next);
    CFG_DRAFT = null;
    AHU.alarms.unshift({ code: 'E-510', name: '组态变更已应用', level: 3,
      time: new Date().toTimeString().slice(0, 8), last: '', count: 1, acked: false, active: false, latched: false });
    render(); renderChrome();
    modal('组态已应用', `${labels.join('<br>')}<br><br>点位数 ${before.io.total} → <b>${after.io.total}</b>；启用联锁 ${before.on.length} → <b>${after.on.length}</b> 条。<br>施工前请把「施工对接清单」交底。`, '知道了', null);
  };
  const discBtn = document.querySelector('[data-cfg-discard]');
  if (discBtn) discBtn.onclick = () => { CFG_DRAFT = null; render(); };

  const cp = document.querySelector('[data-cfg-copy]');
  if (cp) cp.onclick = () => {
    if (CFG_DRAFT && cfgDirty()) {
      modal('先处理草稿', `现在有 <b>${cfgDirty()} 项改动尚未生效</b>。摘要必须对应实际生效的组态——先点「应用并生效」或「放弃改动」，再复制。`, '知道了', null);
      return;
    }
    const txt = configSummaryText(loadConfig());
    const ta = document.createElement('textarea');
    ta.value = txt; document.body.appendChild(ta); ta.select();
    try { document.execCommand('copy'); } catch (e) {}
    document.body.removeChild(ta);
    modal('组态摘要已复制', '可直接粘贴给施工单位或自控报价方。', '知道了', null);
  };
  const rs = document.querySelector('[data-cfg-reset]');
  if (rs) rs.onclick = () => {
    if (AHU.mode !== 'OFF') {
      modal('运行中不能改回默认组态', `当前<b>${modeName(AHU.mode)}</b>。恢复默认会改动结构性组态，等同于在线更换冷热源配置。<br>请先切到「停机」。`, '知道了', null);
      return;
    }
    saveConfig({ ...DEFAULT_CONFIG }); CFG_DRAFT = null; render();
    modal('已恢复默认组态', '恢复为当前现场配置（集中冷冻水 + 市政供热 + 纯蒸汽 + 电再热）。', '知道了', null);
  };

  document.querySelectorAll('[data-season]').forEach((b) => {
    b.onclick = () => setSeason(b.dataset.season);
  });
  const conf = document.querySelector('[data-season-confirm]');
  if (conf) conf.onclick = () => { requestSeason(AHU.seasonPending); };

  document.querySelectorAll('[data-hpmode]').forEach((b) => {
    b.onclick = () => {
      const next = b.dataset.hpmode;
      if ((AHU.source.hpMode || 'cool') === next) return;
      if (AHU.mode !== 'OFF' && AHU.mode !== 'STANDBY') {
        modal('热泵模式需停机切换', '热泵同一时刻只能一种模式，换向要等压缩机停机 ≥3 min 并确认旧侧水流已断（L-38）。<br>请先切到「停机」。', '知道了', null);
        return;
      }
      if (AHU.seasonSwitch && AHU.seasonSwitch.phase !== 'idle') {
        modal('切季进行中，禁止换向', '切季过程正在推进（断流/降温确认），此时改热泵模式会让判据失效。<br>等切季完成或超时回退后再改。', '知道了', null);
        return;
      }
      const today = new Date().toISOString().slice(0, 10);
      const lock = AHU.nv.hpLock;          /* 掉电保持区；固件用 RTC+Flash，演示用内存 */
      const now = Date.now();
      if (lock && lock.date === today && lock.mode !== next) {
        modal('当日已锁定，不能再改', `今天已经把热泵锁为<b>${lock.mode === 'heat' ? '供热' : '供冷'}</b>（${lock.at}）。<br>过渡季模式当日锁定是为了防止日内来回换向把压缩机拉伤。<br>跨日或工程师复位后才可再改。`, '知道了', null);
        return;
      }
      if (now - (AHU.nv.hpLastSwitch || 0) < 180000) {
        const left = Math.ceil((180000 - (now - (AHU.nv.hpLastSwitch || 0))) / 1000);
        modal('热泵换向保护中', `距上次换向不足 3 min（还需 ${left} s）。<br>压缩机最小停机时间不够就换向，会把高低压拉到保护值。`, '知道了', null);
        return;
      }
      AHU.nv.hpLastSwitch = now;
      AHU.nv.hpMode = next;
      AHU.nv.hpLock = { date: today, mode: next, at: new Date().toTimeString().slice(0, 5) };
      AHU.hpTransition = next;
      AHU.alarms.unshift({ code: 'E-108', name: `热泵模式改为${next === 'heat' ? '制热' : '制冷'} · 当日锁定`, level: 3,
        time: new Date().toTimeString().slice(0, 8), acked: true, active: false, latched: false });
      render(); renderChrome();
      modal('热泵模式已改', `过渡季热泵改为<b>${next === 'heat' ? '供热' : '供冷'}</b>，当日锁定，跨日或人工复位后才可再改。`, '知道了', null);
    };
  });

  /* 安全链注入（采集层模拟）：只写 AHU.hw / AHU.aiFault / AHU.sim，绝不写业务状态。
     生产固件里这一段与界面按钮一并编译剔除（ds 裁决第1条）。 */
  document.querySelectorAll('[data-inject]').forEach((b) => {
    b.onclick = () => {
      const k = b.dataset.inject;
      if (k === 'coilTemp') AHU.aiFault.coilTemp = !AHU.aiFault.coilTemp;
      else if (k === 'chwReturn') AHU.aiFault.chwReturn = !AHU.aiFault.chwReturn;
      else if (k === 'srcStop') AHU.sim.sourceStop = !AHU.sim.sourceStop;
      else if (k === 'FRZ101') AHU.hw.FRZ101 = AHU.hw.FRZ101 === false;
      else if (k === 'LS101') AHU.hw.LS101 = AHU.hw.LS101 === false;
      else AHU.hw[k] = !AHU.hw[k];
      render(); renderChrome();
    };
  });

  document.querySelectorAll('[data-mode]').forEach((b) => {
    b.onclick = () => setMode(b.dataset.mode);
  });

  document.querySelectorAll('[data-estop]').forEach((b) => bindLongPress(b, 900));

  document.querySelectorAll('[data-edit]').forEach((b) => {
    b.onclick = () => editParam(b.dataset.edit, b.dataset.label, b.dataset.unit);
  });
}

/* ---- 重绘守卫：手指还按着的时候不许重绘 ----
   1 s 定时器整页重写 innerHTML 会把按下的按钮换掉，click 丢失、长按失效。
   按下置忙（覆盖长按时长），抬手后 300 ms 恢复。 */
let busyUntil = 0;
/* ds r2-Q1：抬手必须把忙窗「收回」到 300 ms，不能 Math.max 叠在 4 s 上，
   否则一次轻点也会让整页停更 4 s；pointerleave 不进解除（手指划过元素就会触发 leave）。 */
document.addEventListener('pointerdown', () => { busyUntil = Date.now() + 4000; }, true);
['pointerup', 'pointercancel'].forEach((ev) =>
  document.addEventListener(ev, () => { busyUntil = Date.now() + 300; }, true));
function uiBusy() { return Date.now() < busyUntil; }

/* ---- 交互：切模式 ---- */
/* 消毒/排残的受控退出（wb r2 P0-13-1：不能只剩硬急停一条路，那会连排风动力一起断掉） */
function exitOzoneMode() {
  if (AHU.mode === 'SANITIZE') {
    modal('中止消毒并转排残？', '立即关闭臭氧发生器，转入强制排残：新风与排风全开、风机 50 Hz，<b>门禁保持锁定</b>，直到实测浓度 <0.1 ppm。洁净区可能仍有残留臭氧，不得进入。', '中止并排残', () => {
      AHU.ozone.on = false; AHU.ozone.phase = 'purge'; AHU.mode = 'PURGE';
      AHU.ozone.remain = 30 * 60; AHU.ozone.okT = 0; AHU.ozone.overT = 0;
      raiseAlarm('E-105', '消毒被人工中止 · 转强制排残（门禁保持锁定）', 2, { key: 'E-105|abort', manual: true });
      render(); renderChrome();
    });
    return;
  }
  const oz = AI('ozone');
  if (oz == null || oz >= 0.1) {
    modal('浓度未达标，不能停排风', `排残风机关掉就没人换气了。当前实测 ${oz == null ? '<b style="color:#f87171">断线</b>' : '<b>' + oz.toFixed(2) + ' ppm</b>'}，未达 0.1 ppm。<br><br>可以继续排残；若传感器本身有问题，由工程师持便携仪复测并在报警页签认后方可解除门禁。`, '继续排残', null);
    return;
  }
  modal('结束排残并停机？', `实测 ${oz.toFixed(2)} ppm 已达标，停机后门禁解除。`, '确认停机', () => {
    /* 弹窗停留期间浓度回升或断线，回调里必须重读，不能拿开弹窗时的读数（Claude r2 P0-3） */
    const oz2 = AI('ozone');
    if (oz2 == null || oz2 >= 0.1) {
      modal('浓度又变了，不能停机', `当前实测 ${oz2 == null ? '断线' : oz2.toFixed(2) + ' ppm'}，仍未达标。请继续排残，或由工程师持便携仪复测签认。`, '继续排残', null);
      return;
    }
    AHU.mode = 'OFF'; AHU.ozone.phase = 'idle'; clearAlarmActive('E-105');
    render(); renderChrome();
  });
}

function setMode(mode) {
  if (mode === AHU.mode) return;
  if (mode === 'OFF' && (AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE')) { exitOzoneMode(); return; }
  /* 逻辑层与界面同表拦截：FAULT 只允许去报警页复位后再启 */
  const key = mode === 'RUN' ? 'start' : mode === 'STANDBY' ? 'standby' : mode === 'OFF' ? 'stop' : mode === 'SANITIZE' ? 'ozone' : '';
  if (key && !allowedFrom(AHU.mode, key) && mode !== 'OFF') {
    modal('当前状态不允许这一步', `机组在「${{OFF:'停机',RUN:'运行',STANDBY:'值班',SANITIZE:'消毒',PURGE:'排残',FAULT:'故障'}[AHU.mode]}」，不允许切到「${{RUN:'运行',STANDBY:'值班',OFF:'停机',SANITIZE:'消毒'}[mode]}」。<br>${AHU.mode === 'FAULT' ? '先到「报警」页确认并复位全部报警，机组退回停机后再启。' : AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE' ? '等消毒与排残走完、浓度降到 0.1 ppm 以下由系统放行。' : '按当前状态允许的按钮操作。'}`, '知道了', null);
    return;
  }
  /* 消毒进行中禁止切模式（L-17）：臭氧发生器还在产气，切走就把残臭氧送进洁净区 */
  if (AHU.mode === 'SANITIZE' && mode !== 'OFF') {
    modal(AHU.ozone.phase === 'closing' ? '正在关阀密闭，不能切换模式' : '消毒进行中，不能切换模式', `${AHU.ozone.phase === 'closing' ? '三阀正在关闭、风机正在降速，臭氧尚未投入。此时切走会中断密闭过程。' : '臭氧发生器仍在运行，任何模式切换都会把残臭氧送进洁净区或走廊。'}<br>当前浓度 <b>${AHU.pv.ozonePpm.toFixed(2)} ppm</b>，消毒剩余 ${String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0')}:${String(AHU.ozone.remain % 60).padStart(2, '0')}。<br><br>必须等消毒结束，走完 30 min 排残，浓度降到 0.1 ppm 以下由系统自动放行。`, '知道了', null);
    return;
  }
  /* 排残未完成不允许切任何模式（E-105） */
  if (AHU.mode === 'PURGE' && mode !== 'OFF') {
    modal('消毒进行中，不能切换模式', `消毒尚未结束后，必须先走完排残流程（消毒 60 min → 排残 30 min → 浓度达标）。<br>当前浓度 ${AHU.pv.ozonePpm.toFixed(2)} ppm，剩余 ${String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0')}:${String(AHU.ozone.remain % 60).padStart(2, '0')}。`, '知道了', null);
    return;
  }
  /* 消毒只能从「停机」进：运行中直接进消毒会在风机未停、风阀未关严时把臭氧送进洁净区 */
  if (mode === 'SANITIZE' && AHU.mode !== 'OFF') {
    modal('需先停机', '消毒只允许从「停机」状态启动。<br>运行 → 消毒必须经过：停止 → 30 s 吹扫 → 风机停、风阀全关 → 才能启臭氧。<br>直接切换会在风机仍在送风、风阀未关严时把臭氧送进洁净区或排向走廊。<br><br>请先按「停止」，等吹扫结束后再进消毒。', '知道了', null);
    return;
  }
  if (mode === 'SANITIZE') {
    modal('确认进入臭氧消毒？', '进入后：新风阀与排风阀关、回风阀全开、风机 35 Hz 内循环、臭氧发生器启动，浓度逐步升高。<br>风机必须转——臭氧要靠它送到房间再经回风回来；停风只会在机组里积浓，房间拿不到臭氧。<b style="color:#f87171">臭氧有毒，消毒期间任何人不得进入洁净区。</b>结束后自动进入排残 30 分钟，浓度降至 0.1 ppm 以下才能解除门禁。', '确认消毒', () => {
      AHU.mode = 'SANITIZE';
      AHU.ozone.phase = 'closing';   /* 先关阀密闭，阀到位且风机转稳才投臭氧（L-16） */
      AHU.alarms.unshift({ code: 'E-000', name: '进入消毒模式', level: 3, time: new Date().toTimeString().slice(0, 8), acked: false, active: false });
      render(); renderChrome();
    }, { check: '我已确认洁净区无人、门禁已锁定' });
    return;
  }
  if ((mode === 'RUN' || mode === 'STANDBY') && blockStart(mode)) return;
  const label = { RUN: '运行', STANDBY: '值班', OFF: '停止' }[mode];
  modal(`切换到「${label}」？`, mode === 'RUN'
    ? '启动顺序：开新风阀 → 延时 10 s → 启风机 → 延时 15 s → 投入温湿度控制。防冻开关断开时禁止启动。'
    : mode === 'OFF' ? '停止顺序：关加湿与冷热阀 → 延时 30 s 吹扫 → 停风机 → 关新风阀。' : '值班模式维持 +5 Pa 正压，不控温湿度。',
    '确认切换', () => { AHU.mode = mode; render(); renderChrome(); });
}

/* ---- 启动前 P0 拦截（只拦启动，停止/消毒/排残永远放行）：消防 > 防冻 > 检修门
   判据一律经 DI()/AI() 读采集层，不再直接摸 AHU.di ---- */
function raiseP0(code, name, level) {
  raiseAlarm(code, name, level, { manual: true });
}
function blockStart(mode) {
  /* wb r2 第5问：判据只留 startBlockReason() 一处，这里只负责按原因弹窗并转故障，
     避免「提示说能启、点击被拒」两套判据各自漂移。 */
  const why = startBlockReason();
  if (!why) return false;
  if (why.indexOf('消防') >= 0) {
    raiseP0('E-103', '消防联动 · 禁止启动', 1);
    AHU.mode = 'FAULT';
    modal('消防联动，禁止启动', 'FD-101 闭合（火警）。机组转故障：新风阀与回风阀关闭、排风阀全开。<br>消防信号消失后需手动复位。', '知道了', null);
  } else if (why.indexOf('防冻') >= 0) {
    raiseP0('E-102', '防冻保护动作 · 禁止启动', 1);
    const coilM = AI('coilTemp');
    const shown = coilM == null ? '--' : coilM.toFixed(1);
    modal('防冻保护动作，禁止启动', `盘管表面温度 <b>${shown} ℃</b>（或 FRZ-101 断开）。<br>此时启动会把 0 ℃ 以下新风送进盘管，直接冻裂。<br>已投循环泵 PMP-101、保持热水阀不关断。等盘管温度回到 2 ℃ 以上再启。`, '知道了', null);
  } else {
    raiseP0('E-401', '检修门打开 · 禁止启动', 1);
    modal('检修门未关，禁止启动', 'LS-101 断开（检修门打开）。启动风机可能把人员衣物/工具吸入，或造成压差失控。<br>关门后报警自动清除。', '知道了', null);
  }
  render(); renderChrome(); return true;
}

/* ---- 交互：季节工况 ---- */
function setSeason(v) {
  if (v === 'auto') {
    AHU.seasonMode = 'auto';
    AHU.seasonHold = 0;
    modal('切换为自动判定？', '自动模式按室外温度判定工况：<b>日均 ≥20 ℃ 判夏季、≤10 ℃ 判冬季、其间为过渡季</b>。<br>判定结果只作建议，实际切换仍需工程师确认，防止天气反复导致工况来回跳。', '确认', () => { render(); renderChrome(); });
    return;
  }
  const label = { summer: '夏季', winter: '冬季' }[v];
  modal(`强制切到${label}工况？`, v === 'summer'
    ? '夏季工况：表冷除湿 + 加热再热，加湿阀强制关闭，湿度按回风含湿量控制。'
    : '冬季工况：加热 + 干蒸汽加湿，表冷不参与除湿，室外低温时新风比按下限运行。',
    '确认切换', () => requestSeason(v));
}

/* 切季请求：进 L-39 六态状态机，不直接改 season */
function requestSeason(target) {
  if (AHU.seasonSwitch && AHU.seasonSwitch.phase !== 'idle') {
    modal('正在切季', '上次切季还没走完断流流程，等它结束再切。', '知道了', null);
    return;
  }
  AHU.seasonSwitch = { phase: 'close', t: 0, target };
  render(); renderChrome();
}

/* ---- 交互：改参数（范围校验 + 角色校验 + 本机流水）---- */
const PARAM_RANGE = { temp: [16, 26], rh: [30, 70], dp: [5, 20], vfdStandby: [20, 35] };
const PARAM_ROLE  = { temp: '操作员', rh: '操作员', dp: '操作员', vfdStandby: '工程师' };
const ROLE_RANK   = { '查看': 1, '操作员': 2, '工程师': 3 };
const ROLE = '工程师';   // 登录态占位，固件里由后端令牌校验（见 控制方案 §9 HR-900 区）

function editParam(key, label, unit) {
  const [lo, hi] = PARAM_RANGE[key] || [NaN, NaN];
  const need = PARAM_ROLE[key] || '工程师';
  if (ROLE_RANK[ROLE] < ROLE_RANK[need]) {
    modal('权限不足', `「${label}」需要 <b>${need}</b> 及以上权限，当前登录角色为 <b>${ROLE}</b>。`, '知道了', null);
    return;
  }
  modal(`修改「${label}」`, `当前值 ${AHU.sp[key]} ${unit}。允许范围 <b>${lo}~${hi} ${unit}</b>，越界将拒绝保存。`, '保存', (val) => {
    const n = parseFloat(val);
    if (Number.isNaN(n)) return modalErr('请输入数字');
    if (n < lo || n > hi) return modalErr(`超出范围：允许 ${lo}~${hi} ${unit}`);
    AHU.oplog = AHU.oplog || [];
    AHU.oplog.unshift({ t: new Date().toTimeString().slice(0, 8), who: ROLE, key, from: AHU.sp[key], to: n });
    AHU.sp[key] = n;
    render();
  }, { input: true, value: AHU.sp[key] });
}

function modalErr(msg) {
  const e = document.querySelector('.modal-err');
  if (e) { e.hidden = false; e.textContent = msg; }
  return false;
}

/* ---- 弹窗 ---- */
function modal(title, body, okText, onOk, opts = {}) {
  const mask = document.createElement('div');
  mask.className = 'modal-mask';
  mask.innerHTML = `
    <div class="modal">
      <h3>${title}</h3>
      <p>${body}</p>
      <p class="modal-err" hidden></p>
      ${opts.check ? `<label class="check"><input type="checkbox" id="modal-check"> ${opts.check}</label>` : ''}
      ${opts.input ? `<input id="modal-input" type="number" step="0.5" value="${opts.value ?? ''}"
        style="height:44px;border-radius:8px;border:1px solid var(--line);background:var(--panel-2);color:var(--txt);padding:0 12px;font-size:16px">` : ''}
      <div class="btn-row">
        <button class="btn ghost" data-cancel>取消</button>
        <button class="btn primary" data-ok>${okText}</button>
      </div>
    </div>`;
  document.body.appendChild(mask);
  const input = mask.querySelector('#modal-input');
  if (input) { input.focus(); input.select(); }
  mask.querySelector('[data-cancel]').onclick = () => mask.remove();
  const okBtn = mask.querySelector('[data-ok]');
  const chk = mask.querySelector('#modal-check');
  if (chk) {
    okBtn.disabled = true;
    chk.onchange = () => { okBtn.disabled = !chk.checked; };
  }
  okBtn.onclick = () => {
    const r = onOk ? onOk(input ? input.value : null) : true;
    if (r === false) return;          // 校验失败时保持弹窗
    mask.remove();
  };
  mask.onclick = (e) => { if (e.target === mask) mask.remove(); };
}

/* ---- 启动 ---- */
window.addEventListener('hashchange', route);
window.addEventListener('resize', () => { if (ROUTES[current].after) ROUTES[current].after(); });
document.getElementById('alarm-strip').onclick = () => { location.hash = '#/alarms'; };

/* 急停（演示层）：只负责界面状态与臭氧安全处置。
   ⚠ 真机切断由安全继电器执行：ES-101 双常闭串 S11/S12·S21/S22，强制导向 13/14 直断 KM-101 线圈，
   MCU 只做状态显示与报警，不承担切断（ds 裁决第3条）。长按 1 s 只是防误触的界面确认，不是安全功能。 */
function doEstop() {
  const bail = (code, name, mode) => {
    AHU.mode = mode;
    raiseAlarm(code, name, 1, { manual: true });
  };
  /* 关阀密闭阶段急停：还没投过臭氧，直接回停机，不做空排（F-04 修复） */
  if (AHU.mode === 'SANITIZE' && AHU.ozone.phase === 'closing') {
    AHU.ozone.on = false; AHU.ozone.phase = 'idle'; AHU.ozone.remain = 0; AHU.ozone.closingT = 0;
    bail('E-104', '现场急停（密闭中，未投臭氧）', 'OFF');
    render(); renderChrome();
    return;
  }
  /* 已投臭氧或排残中急停：臭氧已在外，不能直接回停机清零，强制转排残（L-25） */
  if (AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE') {
    AHU.ozone.phase = 'purge';
    AHU.ozone.on = false;
    const left = AHU.ozone.remain > 0 ? AHU.ozone.remain : 30 * 60;
    AHU.ozone.remain = Math.min(left, 30 * 60);
    bail('E-104', '现场急停 · 转排残', 'PURGE');
    render(); renderChrome();
    return;
  }
  bail('E-104', '现场急停', 'OFF');
  AHU.out.coolValve = 0; AHU.out.heatValve = 0; AHU.out.humidValve = 0;
  render(); renderChrome();
}
/* 模拟测试页：开关、强制值、DI 强切 */
function bindSim() {
  document.querySelectorAll('[data-sim]').forEach((b) => {
    b.onclick = () => {
      const k = b.dataset.sim;
      netSim(k, b.dataset.v === '1');
      setTimeout(render, 220);
    };
  });
  document.querySelectorAll('[data-force-ai]').forEach((inp) => {
    inp.onchange = () => {
      const v = parseFloat(inp.value);
      if (isNaN(v)) return;
      netForceAi(+inp.dataset.forceAi, v);
    };
  });
  document.querySelectorAll('[data-force-di]').forEach((b) => {
    b.onclick = () => {
      netForceDi(+b.dataset.forceDi, b.dataset.v === '1');
      setTimeout(render, 200);
    };
  });
}

function bindLongPress(el, ms) {
  let hold = null;
  /* wb r2 P0-3：手指在按键上轻微滑出边界会触发 pointerleave，长按就被取消。
     用 setPointerCapture 把指针锁在这个元素上，删除 pointerleave 解除。 */
  el.addEventListener('pointerdown', (e) => {
    try { el.setPointerCapture(e.pointerId); } catch (_) {}
    clearTimeout(hold); hold = setTimeout(doEstop, ms);
  });
  ['pointerup', 'pointercancel'].forEach((ev) => el.addEventListener(ev, () => clearTimeout(hold)));
}
bindLongPress(document.getElementById('estop'), 1000);

route();
renderChrome();

setInterval(() => {
  /* LIVE：拉固件真值，仿真停跑；演示：跑原有仿真 */
  if (LIVE) { netTick(); } else { tickAHU(); }
  evaluateAlarms();
  assessComm();
  renderChrome();
  /* 手指按着时不重绘，避免点击/长按被换掉 */
  if (uiBusy()) return;
  if (['overview', 'process', 'climate', 'airflow', 'filters'].includes(current)) render();
}, 1000);
