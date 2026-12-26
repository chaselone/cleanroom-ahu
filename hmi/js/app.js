/* 应用层：路由、刷新、交互 */

const ROUTES = {
  overview: { title: '总览', render: () => V.overview() },
  process:  { title: '机组流程', render: () => V.process() },
  climate:  { title: '温湿度', render: () => V.climate(), after: drawClimate },
  airflow:  { title: '风量与压差', render: () => V.airflow(), after: drawAirflow },
  filters:  { title: '过滤器', render: () => V.filters() },
  alarms:   { title: '报警', render: () => V.alarms() },
  settings: { title: '参数设置', render: () => V.settings() }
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
}

/* ---- 画布 ---- */
function drawClimate() {
  const t = AHU.history.temp, rh = AHU.history.rh;
  C.line(document.getElementById('c-temp'), [t], { min: Math.min(...t) - 1, max: Math.max(...t) + 1, colors: ['var(--cyan)'] });
  C.line(document.getElementById('c-rh'), [rh], { min: Math.min(...rh) - 4, max: Math.max(...rh) + 4, colors: ['var(--violet)'] });
}
function drawAirflow() {
  const d = AHU.history.dp;
  C.line(document.getElementById('c-dp'), [d], { min: 0, max: 20, colors: ['var(--ok)'] });
}

/* ---- 顶栏与报警条 ---- */
function renderChrome() {
  const st = document.getElementById('run-state');
  const map = { RUN: ['运行', ''], STANDBY: ['值班', 'state-standby'], OFF: ['停止', 'state-off'], SANITIZE: ['消毒中', 'state-sanitize'], FAULT: ['故障', 'state-fault'] };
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
    strip.innerHTML = `<span class="lv">${lvlName(worst.level)}</span>
      <span>${worst.name}（${worst.code}）</span>
      <span class="more">共 ${act.length} 条 · 点击查看 →</span>`;
  } else {
    strip.hidden = true;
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

  document.querySelectorAll('[data-mode]').forEach((b) => {
    b.onclick = () => setMode(b.dataset.mode);
  });

  document.querySelectorAll('[data-edit]').forEach((b) => {
    b.onclick = () => editParam(b.dataset.edit, b.dataset.label, b.dataset.unit);
  });
}

/* ---- 交互：切模式 ---- */
function setMode(mode) {
  if (mode === AHU.mode) return;
  if (mode === 'SANITIZE') {
    modal('确认进入臭氧消毒？', '进入后：风机停、新风阀与回风阀全关、臭氧发生器启动，浓度将升至 20 ppm 以上。<b style="color:#f87171">臭氧有毒，消毒期间任何人不得进入洁净区。</b>结束后需排残 30 分钟、浓度降至 0.1 ppm 以下才能解除门禁。', '确认消毒（已清场）', () => {
      AHU.mode = 'SANITIZE';
      AHU.alarms.unshift({ code: 'E-000', name: '进入消毒模式', level: 3, time: new Date().toTimeString().slice(0, 8), acked: false, active: false });
      render(); renderChrome();
    });
    return;
  }
  const label = { RUN: '运行', STANDBY: '值班', OFF: '停止' }[mode];
  modal(`切换到「${label}」？`, mode === 'RUN'
    ? '启动顺序：开新风阀 → 延时 10 s → 启风机 → 延时 15 s → 投入温湿度控制。防冻开关断开时禁止启动。'
    : mode === 'OFF' ? '停止顺序：关加湿与冷热阀 → 延时 30 s 吹扫 → 停风机 → 关新风阀。' : '值班模式维持 +5 Pa 正压，不控温湿度。',
    '确认切换', () => { AHU.mode = mode; render(); renderChrome(); });
}

/* ---- 交互：改参数 ---- */
function editParam(key, label, unit) {
  modal(`修改「${label}」`, `当前值 ${AHU.sp[key]} ${unit}。修改后立即生效，并记入操作日志。`, '保存', (val) => {
    const n = parseFloat(val);
    if (!Number.isNaN(n)) { AHU.sp[key] = n; render(); }
  }, { input: true, value: AHU.sp[key] });
}

/* ---- 弹窗 ---- */
function modal(title, body, okText, onOk, opts = {}) {
  const mask = document.createElement('div');
  mask.className = 'modal-mask';
  mask.innerHTML = `
    <div class="modal">
      <h3>${title}</h3>
      <p>${body}</p>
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
  mask.querySelector('[data-ok]').onclick = () => {
    onOk && onOk(input ? input.value : null);
    mask.remove();
  };
  mask.onclick = (e) => { if (e.target === mask) mask.remove(); };
}

/* ---- 启动 ---- */
window.addEventListener('hashchange', route);
window.addEventListener('resize', () => { if (ROUTES[current].after) ROUTES[current].after(); });
document.getElementById('alarm-strip').onclick = () => { location.hash = '#/alarms'; };

route();
renderChrome();

setInterval(() => {
  tickAHU();
  evaluateAlarms();
  if (['overview', 'process', 'climate', 'airflow', 'filters'].includes(current)) render();
  renderChrome();
}, 1000);
