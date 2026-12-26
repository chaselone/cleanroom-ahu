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
  settings: { title: '参数设置', render: () => V.settings() }
};

let current = 'overview';

function route() {
  const key = (location.hash.replace('#/', '') || 'overview').split('?')[0];
  current = ROUTES[key] ? key : 'overview';
  render();
  /* 主控 / 流程图 / 组态 同屏：区块内平滑跳转，不重载页面 */
  document.querySelectorAll('[data-jump]').forEach((a) => a.addEventListener('click', (e) => {
    e.preventDefault();
    const t = document.querySelector(a.getAttribute('data-jump'));
    if (t) t.scrollIntoView({ behavior: 'smooth', block: 'start' });
  }));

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
}

/* ---- 画布 ---- */
function drawClimate() {
  const t = AHU.history.temp, rh = AHU.history.rh;
  C.line(document.getElementById('c-temp'), [t], { min: Math.min(...t) - 1, max: Math.max(...t) + 1, colors: ['var(--cyan)'] });
  C.line(document.getElementById('c-rh'), [rh], { min: Math.min(...rh) - 4, max: Math.max(...rh) + 4, colors: ['var(--violet)'] });
}
function drawAirflow() {
  const d = AHU.history.dp;
  C.line(document.getElementById('c-dp'), [d], { min: -20, max: 40, colors: ['var(--ok)'] });
}

/* ---- 顶栏与报警条 ---- */
function renderChrome() {
  const st = document.getElementById('run-state');
  const map = { RUN: ['运行', ''], STANDBY: ['值班', 'state-standby'], OFF: ['停止', 'state-off'], SANITIZE: ['消毒中', 'state-sanitize'], PURGE: ['排残中', 'state-sanitize'], FAULT: ['故障', 'state-fault'] };
  const [txt, cls] = map[AHU.mode];
  st.className = 'run-state ' + cls;
  st.querySelector('.state-txt').textContent = txt;

  const act = activeAlarms();
  const badge = document.getElementById('nav-badge');
  badge.textContent = act.length;
  badge.hidden = act.length === 0;

  const strip = document.getElementById('alarm-strip');
  if (act.length) {
    const worst = act.slice().sort((a, b) => a.level - b.level)[0];
    strip.hidden = false;
    strip.className = 'alarm-strip lv-' + worst.level;
    strip.innerHTML = `<span class="lv">${lvlName(worst.level)}</span>
      <span>${worst.name}（${worst.code}）</span>
      <span class="more">共 ${act.length} 条 · 点击查看 →</span>`;
  } else {
    strip.hidden = true;
  }

  /* 消毒 / 排残阶段条：剩余时间、浓度、门禁状态必须常驻（W-14） */
  const oz = document.getElementById('oz-strip');
  if (AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE') {
    const closing = AHU.mode === 'SANITIZE' && AHU.ozone.phase === 'closing';
    const mm = String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0');
    const ss = String(AHU.ozone.remain % 60).padStart(2, '0');
    oz.hidden = false;
    oz.innerHTML = `<span class="lv">${closing ? '关阀密闭中（未投臭氧）' : AHU.mode === 'SANITIZE' ? '臭氧消毒中' : '排残中 · 风机 50 Hz'}</span>
      <span>剩余 <b>${mm}:${ss}</b></span>
      <span>浓度 <b>${AHU.pv.ozonePpm.toFixed(2)} ppm</b></span>
      <span class="more">门禁已锁定 · &lt;0.1 ppm 才解锁</span>`;
  } else {
    oz.hidden = true;
  }

  document.getElementById('clock').textContent = new Date().toTimeString().slice(0, 8);
}

/* ---- 事件绑定 ---- */
function bindView() {
  document.querySelectorAll('[data-ack]').forEach((b) => {
    b.onclick = () => {
      const code = b.dataset.ack;
      const a = AHU.alarms.find((x) => x.code === code && x.active);
      if (a) { a.acked = true; render(); renderChrome(); }
    };
  });

  /* 报警复位：只清「条件已消失」的；条件仍在的只做确认，不许清（ds 裁决第3条） */
  document.querySelectorAll('[data-reset]').forEach((b) => {
    b.onclick = () => { resetAlarm(b.dataset.reset); render(); renderChrome(); };
  });

  /* 组态选择：选完立刻重算点位/联锁/通讯，并落盘 */
  document.querySelectorAll('[data-cfg]').forEach((b) => {
    b.onclick = () => {
      const [key, id] = b.dataset.cfg.split(':');
      /* 双保险：界面已锁定，逻辑层再拦一次 —— 运行中改结构性组态等于抽走安全联锁 */
      const dim = CONFIG_SCHEMA.find((d) => d.key === key);
      if (dim && !dim.hot && AHU.mode !== 'OFF') {
        modal('运行中不能改组态', `当前<b>${modeName(AHU.mode)}</b>，结构性组态已锁定。<br>组态改的是 I/O 分配与安全联锁集合，运行中修改会在阀门动作过程中抽走保护。<br><br>请先切到「停机」并确认无消毒、无排残，再调整。`, '知道了', null);
        return;
      }
      const cfg = loadConfig();
      if (cfg[key] === id) return;
      const before = computeConfig(cfg);
      cfg[key] = id;
      saveConfig(cfg);
      const after = computeConfig(cfg);
      const dIO = after.io.total - before.io.total;
      AHU.alarms.unshift({ code: 'E-510', name: `组态变更：${b.dataset.name}`,
        level: 3, time: new Date().toTimeString().slice(0, 8), acked: false, active: false });
      render(); renderChrome();
      modal('组态已变更', `已切换为「${b.dataset.name}」。<br>点位数 ${before.io.total} → <b>${after.io.total}</b>（${dIO >= 0 ? '+' : ''}${dIO}）。<br>启用联锁 ${before.on.length} → <b>${after.on.length}</b> 条，因组态取消 ${after.off.length} 条。<br><br>变更已写入组态记录，施工前请把「施工对接清单」交底。`, '知道了', null);
    };
  });
  const cp = document.querySelector('[data-cfg-copy]');
  if (cp) cp.onclick = () => {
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
    saveConfig({ ...DEFAULT_CONFIG }); render();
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
        modal('切季进行中，禁止换向', 'L-39 六态状态机正在推进（断流/降温确认），此时改热泵模式会让状态机判据失效。<br>等切季完成或超时回退后再改。', '知道了', null);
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

/* ---- 交互：切模式 ---- */
function setMode(mode) {
  if (mode === AHU.mode) return;
  /* 消毒进行中禁止切模式（L-17）：臭氧发生器还在产气，切走就把残臭氧送进洁净区 */
  if (AHU.mode === 'SANITIZE') {
    modal(AHU.ozone.phase === 'closing' ? '正在关阀密闭，不能切换模式' : '消毒进行中，不能切换模式', `${AHU.ozone.phase === 'closing' ? '三阀正在关闭、风机正在降速，臭氧尚未投入。此时切走会中断密闭过程。' : '臭氧发生器仍在运行，任何模式切换都会把残臭氧送进洁净区或走廊。'}<br>当前浓度 <b>${AHU.pv.ozonePpm.toFixed(2)} ppm</b>，消毒剩余 ${String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0')}:${String(AHU.ozone.remain % 60).padStart(2, '0')}。<br><br>必须等消毒结束，走完 30 min 排残，浓度降到 0.1 ppm 以下由系统自动放行。`, '知道了', null);
    return;
  }
  /* 排残未完成不允许切任何模式（E-105） */
  if (AHU.mode === 'PURGE') {
    modal('消毒进行中，不能切换模式', `消毒尚未结束后，必须先走完排残流程（消毒 60 min → 排残 30 min → 浓度达标）。<br>当前浓度 ${AHU.pv.ozonePpm.toFixed(2)} ppm，剩余 ${String(Math.floor(AHU.ozone.remain / 60)).padStart(2, '0')}:${String(AHU.ozone.remain % 60).padStart(2, '0')}。`, '知道了', null);
    return;
  }
  /* 消毒只能从「停机」进：运行中直接进消毒会在风机未停、风阀未关严时把臭氧送进洁净区 */
  if (mode === 'SANITIZE' && AHU.mode !== 'OFF') {
    modal('需先停机', '消毒只允许从「停机」状态启动。<br>运行 → 消毒必须经过：停止 → 30 s 吹扫 → 风机停、风阀全关 → 才能启臭氧。<br>直接切换会在风机仍在送风、风阀未关严时把臭氧送进洁净区或排向走廊。<br><br>请先按「停止」，等吹扫结束后再进消毒。', '知道了', null);
    return;
  }
  if (mode === 'SANITIZE') {
    modal('确认进入臭氧消毒？', '进入后：风机停、新风阀与回风阀全关、臭氧发生器启动，浓度将升至 20 ppm 以上。<b style="color:#f87171">臭氧有毒，消毒期间任何人不得进入洁净区。</b>结束后自动进入排残 30 分钟，浓度降至 0.1 ppm 以下才能解除门禁。', '确认消毒', () => {
      AHU.mode = 'SANITIZE';
      AHU.ozone.phase = 'closing';   /* 先关阀密闭，全关且风机停稳才投臭氧（L-16） */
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
  if (DI('FD101')) {
    raiseP0('E-103', '消防联动 · 禁止启动', 1);
    AHU.mode = 'FAULT';
    modal('消防联动，禁止启动', 'FD-101 闭合（火警）。机组转故障：新风阀与回风阀关闭、排风阀全开。<br>消防信号消失后需手动复位。', '知道了', null);
    render(); renderChrome(); return true;
  }
  const coilM = AI('coilTemp');
  if (DI('FRZ101') === false || (coilM != null && coilM < 2)) {
    raiseP0('E-102', '防冻保护动作 · 禁止启动', 1);
    const shown = coilM == null ? '--' : coilM.toFixed(1);
    modal('防冻保护动作，禁止启动', `盘管表面温度 <b>${shown} ℃</b>（或 FRZ-101 断开）。<br>此时启动会把 0 ℃ 以下新风送进盘管，直接冻裂。<br>已投循环泵 PMP-101、保持热水阀不关断。等盘管温度回到 2 ℃ 以上再启。`, '知道了', null);
    render(); renderChrome(); return true;
  }
  if (DI('LS101') === false) {
    raiseP0('E-401', '检修门打开 · 禁止启动', 1);
    modal('检修门未关，禁止启动', 'LS-101 断开（检修门打开）。启动风机可能把人员衣物/工具吸入，或造成压差失控。<br>关门后报警自动清除。', '知道了', null);
    render(); renderChrome(); return true;
  }
  return false;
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
function bindLongPress(el, ms) {
  let hold = null;
  el.addEventListener('pointerdown', () => { hold = setTimeout(doEstop, ms); });
  ['pointerup', 'pointerleave', 'pointercancel'].forEach((ev) =>
    el.addEventListener(ev, () => clearTimeout(hold)));
}
bindLongPress(document.getElementById('estop'), 1000);

route();
renderChrome();

setInterval(() => {
  tickAHU();
  evaluateAlarms();
  if (['overview', 'process', 'climate', 'airflow', 'filters'].includes(current)) render();
  renderChrome();
}, 1000);
