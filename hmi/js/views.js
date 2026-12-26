function seasonName(k) {
  return { summer: '夏季', winter: '冬季', transition: '过渡季' }[k] || '未知';
}

/* 组态草稿：改选项只进草稿，点「应用」才落盘（评审 P0-6：一点即生效会让现场在不知情下换掉联锁集合） */
let CFG_DRAFT = null;
function cfgNow() { return CFG_DRAFT || loadConfig(); }
function cfgDirty() {
  if (!CFG_DRAFT) return 0;
  const base = loadConfig();
  return Object.keys(CFG_DRAFT).filter((k) => CFG_DRAFT[k] !== base[k]).length;
}

/* 视图层：每个函数返回一屏 HTML */

const V = {
  /* ---------- 1 总览 ---------- */
  /* 组态开关：选了才显示对应功能，避免"界面有、机组没装" */
  has(key, val) {
    const cfg = loadConfig();
    return cfg[key] === val;
  },

  /* 主控与「流程 + 组态」在同一屏：左列主控/流程图/冷热源/报警，右列组态。
     桌面两列并排，手机自动上下堆叠（.flow-cfg 响应式）。 */
  overview() {
    return `
    <div class="flow-cfg">
      <div class="fc-left">${this.masterLeft()}</div>
      <div class="fc-right">
        <div class="fc-tip" id="jump-cfg">改动只存草稿，点「应用并生效」才落到流程图与设备卡；选到冲突当场标红；运行中不能应用组态。<a href="#/overview" data-jump="#jump-top" class="jump">↑主控</a></div>
        ${this.config(true)}
      </div>
    </div>`;
  },

  masterLeft() {
    const p = AHU.pv, s = AHU.sp;
    /* 模式键按「当前模式 → 允许目标」一张表同时控制亮显与可点（评审 P0-3/4/5）：
       OFF      : 可点 启动 / 值班；不可点 停止
       STANDBY  : 可点 启动（直接升运行）/ 停止
       RUN      : 可点 值班（降档）/ 停止
       SANITIZE : 只能等消毒结束；PURGE 同理
       FAULT    : 只能去报警页复位，启动置灰并说明原因 */
    const M = AHU.mode;
    /* 与 app.js 的 allowedFrom() 同表，不各写一套（ds r2-Q3） */
    /* 动态 P0 条件（消防/防冻/检修门）必须一起参与置灰，否则「亮着但点了必被拒并跳 FAULT」 */
    const p0Clear    = !startBlockReason();
    const canStart   = allowedFrom(M, 'start') && p0Clear;
    const canStandby = allowedFrom(M, 'standby') && p0Clear;
    const canStop    = allowedFrom(M, 'stop');
    const isFault    = M === 'FAULT';
    const ozFitted   = V.has('ozone', 'yes');
    const canOzone   = ozFitted && allowedFrom(M, 'ozone');
    const blk        = startBlockReason();
    const faultTip   = isFault ? '故障未复位：请到「报警」页确认并复位后再启动' : blk;
    const runCur = M === 'RUN', sbCur = M === 'STANDBY', offCur = M === 'OFF';
    const ozLabel = !ozFitted ? '未装配'
      : M === 'FAULT' ? '故障未复位'
      : M === 'PURGE' ? '排残中'
      : !canOzone ? '需先停机' : '';
    const act = activeAlarms();
    const worst = act.length ? Math.min(...act.map((a) => a.level)) : 0;
    const tempTone = Math.abs(p.supplyTemp - s.temp) > 2 ? 'warn' : 'ok';
    const rhTone = Math.abs(p.supplyRH - s.rh) > 8 ? 'warn' : 'ok';
    const dpTone = p.roomDP < 0 ? 'bad' : p.roomDP < 5 ? 'bad' : p.roomDP < 8 ? 'warn' : 'ok';

    const modeNameCn = { RUN: '运行', STANDBY: '值班', OFF: '停止', SANITIZE: '消毒中', PURGE: '排残中', FAULT: '故障' }[AHU.mode];
    return `
    ${this.processTop()}
    <div class="card master" id="jump-top">
      <div class="card-hd">
        <h2>主控</h2>
        <span class="sp">当前：<b style="color:var(--cyan)">${modeNameCn}</b>
          <a href="#/overview" data-jump="#jump-flow" class="jump">流程图↑</a>
          <a href="#/overview" data-jump="#jump-cfg" class="jump">组态↓</a></span>
      </div>
      ${blk ? `<div class="block-reason">${blk}</div>` : isFault ? '<div class="block-reason">故障未复位：请到「报警」页确认并复位后再启动</div>' : ''}
      <div class="master-row">
        <button class="btn big mode run ${canStart ? 'on' : ''} ${runCur ? 'cur' : ''}" data-mode="RUN" ${canStart ? '' : 'disabled'} title="${faultTip}">启动${runCur ? '<small>当前</small>' : ''}</button>
        <button class="btn big mode standby ${canStandby ? 'on' : ''} ${sbCur ? 'cur' : ''}" data-mode="STANDBY" ${canStandby ? '' : 'disabled'}>值班${sbCur ? '<small>当前</small>' : ''}</button>
        <button class="btn big mode stop ${canStop ? 'on' : ''} ${offCur ? 'cur' : ''}" data-mode="OFF" ${canStop ? '' : 'disabled'}>${M === 'SANITIZE' ? '中止消毒' : M === 'PURGE' ? '结束排残' : '停止'}${offCur ? '<small>当前</small>' : ''}</button>
        <button class="btn big ozone ${ozFitted ? 'ready' : ''} ${M === 'SANITIZE' ? 'cur' : ''}" data-mode="SANITIZE" ${canOzone ? '' : 'disabled'}>臭氧消毒${ozLabel ? ' · ' + ozLabel : ''}</button>
        <button class="btn big danger-soft" data-estop>软件停机<small>长按 1 s</small></button>
      </div>
      <div class="season-bar" style="margin-bottom:6px">
        <span class="season-sp" style="opacity:.8">现行组态 ${CONFIG_SCHEMA.length} 维：</span>
        <span class="cfg-chips">${CONFIG_SCHEMA.slice(0, 6).map((d) => { const o = optionOf(d.key, loadConfig()[d.key]); return o ? `<i>${o.label}</i>` : ''; }).join('')}${CONFIG_SCHEMA.length > 6 ? `<i class="more">其余 ${CONFIG_SCHEMA.length - 6} 项见下</i>` : ''}</span>${cfgDirty() ? `<span class="season-chip" style="color:#fbbf24;border-color:#7c5a12">另有 ${cfgDirty()} 项未应用</span>` : ''}
      </div>
      <div class="season-bar">
        <span class="season-chip s-${AHU.season}">${seasonName(AHU.season)}工况</span>
        <span class="season-sp">室外 ${p.outdoorTemp.toFixed(1)} ℃ · ${AHU.seasonMode === 'auto' ? '自动判定' : '手动锁定'}</span>
        ${AHU.seasonPending ? `<button class="btn ghost season-confirm" data-season-confirm>建议切换到${seasonName(AHU.seasonPending)} · 确认</button>` : ''}
      </div>
      <div class="master-hint">${isFault ? '<b style="color:#f87171">故障态：启动已锁定，先去「报警」页复位。</b>' : ''}${!isFault && blk ? `<b style="color:#f87171">${blk}</b>` : ''}${isFault || blk ? '<br>' : ''}${isFault ? '<br>' : ''}绿色「启动」= 现在可以按；灰的 = 当前状态下不允许（消毒中、排残中、故障未复位）。<b>消毒只能从「停机」进入</b>，运行中先停机吹扫；排残未完成不能切模式。</div>
    </div>

    ${this.processRest()}


    <div class="grid g4 four-kpi">
      <div class="card">${C.kpi('送风温度', p.supplyTemp.toFixed(1), '℃', `设定 ${s.temp} ℃`, tempTone)}</div>
      <div class="card">${C.kpi('送风湿度', p.supplyRH.toFixed(1), '%RH', `设定 ${s.rh} %RH`, rhTone)}</div>
      <div class="card">${C.kpi('房间压差', p.roomDP.toFixed(1), 'Pa', `设定 ${s.dp} Pa · 回风阀 ${AHU.out.returnDamper.toFixed(0)}%`, dpTone)}</div>
      <div class="card">${C.kpi('换气次数', p.ach.toFixed(1), '次/h', `风量 ${p.airflow.toLocaleString()} m³/h`)}</div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>冷热源 · 厂务侧</h2><span class="sp">机组只取用，不产生</span></div>
      <div class="grid g4" style="gap:10px">
        <div>
          <div style="font-size:12px;color:#7d8b9c">冷水机组 ×3（1 台热泵）</div>
          <div class="num" style="font-size:15px">${AHU.source.chillerOn}/3 运行 · 热泵${AHU.source.hpMode === 'heat' ? '制热' : AHU.source.hpMode === 'idle' ? '停' : '制冷'}</div>
          ${AHU.seasonSwitch && AHU.seasonSwitch.phase !== 'idle' ? `<div style="font-size:12px;color:#fbbf24">切季断流中 · ${({ close: '关阀', stopSrc: '请源侧停', flowOff: '确认断流', tempFall: '等水温回落', done: '复位' })[AHU.seasonSwitch.phase]} ${AHU.seasonSwitch.t}s</div>` : ''}
          <div style="font-size:12px;color:#7d8b9c">冷冻水 7.0 / ${AHU.source.chwReturn.toFixed(1)} ℃ · ${AHU.source.flow ? '有水流动' : '无水流'}</div>
        </div>
        <div>
          <div style="font-size:12px;color:#7d8b9c">${AHU.season === 'winter' ? '市政供热' : '市政供热（夏季停供）'}</div>
          <div class="num" style="font-size:15px">${AHU.season === 'winter' ? AHU.source.hwSupply.toFixed(0) + ' / ' + AHU.source.hwReturn.toFixed(1) + ' ℃' : '已停供'}</div>
          <div style="font-size:12px;color:#7d8b9c">TV-102 ${AHU.out.heatValve.toFixed(0)} %</div>
        </div>
        <div>
          <div style="font-size:12px;color:#7d8b9c">纯蒸汽发生器</div>
          <div class="num" style="font-size:15px">${AHU.source.sgReady ? '就绪' : '未就绪'} · 阀 ${AHU.out.humidValve.toFixed(0)}%</div>
          <div style="font-size:12px;color:#7d8b9c">HV-101 ${AHU.out.humidValve.toFixed(0)} %</div>
        </div>
        <div>
          <div style="font-size:12px;color:#7d8b9c">再热（除湿时投用）</div>
          <div class="num" style="font-size:15px">${AHU.source.reheatKw.toFixed(1)} / 64.5 kW</div>
          <div style="font-size:12px;color:#7d8b9c">${AHU.source.reheatKw > 0 ? '电再热 3 级投切' : '未投用'}</div>
        </div>
      </div>
    </div>

    <div class="grid g-2-1">
      <div class="card">
        <div class="card-hd"><h2>机组状态</h2><span class="sp">采样 1 s</span></div>
        <div class="grid g3 gauges" style="align-items:center">
          ${C.gauge({ value: p.supplyTemp, min: 10, max: 30, unit: '℃', label: '送风温度', sp: s.temp, size: 128 })}
          ${C.gauge({ value: p.supplyRH, min: 20, max: 80, unit: '%RH', label: '送风湿度', sp: s.rh, size: 128 })}
          ${C.gauge({ value: p.roomDP, min: -20, max: 40, unit: 'Pa', label: p.roomDP < 0 ? '房间压差·负压' : '房间压差', sp: s.dp, size: 128 })}
        </div>
        <table>
          <tr><th>执行器</th><th>输出</th><th>指令状态</th></tr>
          <tr><td>冷冻水阀 TV-101</td><td class="num">${AHU.out.coolValve.toFixed(0)} %</td><td>${C.pill(AHU.out.coolValve > 2 ? '调节中' : '全关', AHU.out.coolValve > 2 ? 'info' : '')}</td></tr>
          <tr><td>热水阀 TV-102</td><td class="num">${AHU.out.heatValve.toFixed(0)} %</td><td>${C.pill(AHU.out.heatValve > 2 ? '调节中' : '全关', AHU.out.heatValve > 2 ? 'info' : '')}</td></tr>
          <tr><td>加湿阀 HV-101</td><td class="num">${AHU.out.humidValve.toFixed(0)} %</td><td>${C.pill(AHU.out.humidValve > 2 ? '加湿中' : '关闭', AHU.out.humidValve > 2 ? 'info' : '')}</td></tr>
          <tr><td>送风机 VFD-101（定频）</td><td class="num">${AHU.out.vfd.toFixed(1)} Hz</td><td>${C.pill(AHU.mode === 'RUN' || AHU.mode === 'STANDBY' ? '运行' : '停止', AHU.mode === 'RUN' || AHU.mode === 'STANDBY' ? 'ok' : '')}</td></tr>
          <tr><td>回风阀 FV-102</td><td class="num">${AHU.out.returnDamper.toFixed(0)} %</td><td>${C.pill('压差主控', 'info')}</td></tr>
          <tr><td>排风阀 FV-103</td><td class="num">${AHU.out.exhaustDamper.toFixed(0)} %</td><td>${C.pill(AHU.out.exhaustDamper > 5 ? '排风中' : '关闭', AHU.out.exhaustDamper > 5 ? 'info' : '')}</td></tr>
        </table>
      </div>

      <div class="card">
        <div class="card-hd"><h2>报警</h2><span class="sp">${act.length} 条未消除</span></div>
        ${act.length === 0
          ? `<div class="empty">当前无活动报警</div>`
          : act.slice().sort((a, b) => a.level - b.level || a.time.localeCompare(b.time)).slice(0, 4).map((a) => `
            <div class="alarm-item lv-${a.level}">
              <div class="alarm-main">
                <div class="alarm-title">${a.name}</div>
                <div class="alarm-meta"><span class="alarm-code">${a.code}</span> · ${a.time} · ${lvlName(a.level)}</div>
              </div>
            </div>`).join('')}
        <a href="#/alarms" class="btn ghost" style="margin-top:auto">查看全部报警</a>
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>过滤器</h2><a href="#/filters" class="sp" style="color:var(--cyan)">详情 →</a></div>
      <div class="grid g3">
        ${AHU.filters.map((f) => {
          const pct = Math.min(100, (f.dp / f.alarm) * 100);
          const tone = pct >= 100 ? 'bad' : pct >= 80 ? 'warn' : 'ok';
          return `<div>
            <div style="display:flex;justify-content:space-between;font-size:13px;margin-bottom:6px">
              <span>${f.grade} ${f.name}</span>
              <span class="num" style="color:var(--${tone === 'ok' ? 'ok' : tone === 'warn' ? 'warn' : 'bad'})">${f.dp} / ${f.alarm} Pa${AHU.pv.airflow < 500 ? '<i style="font-style:normal;color:#7d8b9c;font-size:10px"> 末次运行</i>' : ''}</span>
            </div>
            ${C.bar(pct, tone)}
          </div>`;
        }).join('')}
      </div>
    </div>

    `;
  },

  /* ---------- 2 机组流程 ---------- */
  /* 流程图与设备区分开取：主控页要「流程图 → 主控」紧挨，设备卡放主控之后 */
  processTop() { return this.process().split('<!--SPLIT-->')[0]; },
  processRest() { return this.process().split('<!--SPLIT-->')[1] || ''; },

  process() {
    const p = AHU.pv, o = AHU.out;
    const running = AHU.mode === 'RUN' || AHU.mode === 'STANDBY';
    const ozMode = AHU.mode === 'SANITIZE' || AHU.mode === 'PURGE';
    const line = ozMode ? '#a78bfa' : running ? '#22d3ee' : '#2a3644';
    const dim = '#2a3644';
    const D = 150, DB = 210;                  // 风管上下沿

    /* 空气离子：位置由墙钟时间推导，页面每秒重绘也不会跳帧
       正常运行 = 顺风流动的青色离子；消毒 = 紫色臭氧沿同一条风路循环流动
       （风机 35 Hz 在转，臭氧才到得了房间；风机停着就只在发生器附近打转） */
    const nowSec = Date.now() / 1000;
    const flowMotes = () => {
      let g = '';
      const lanes = [D + 16, D + 30, D + 44];
      for (let i = 0; i < 42; i++) {
        const lane = lanes[i % 3];
        const phase = ((nowSec % 4) + i * 0.27) % 4;
        const r = 1.6 + (i % 3) * 0.5;
        g += `<circle class="mote" cx="72" cy="${lane + ((i * 7) % 5) - 2}" r="${r}"
          style="animation-delay:-${phase.toFixed(2)}s;animation-duration:${(4.2 + (i % 4) * 0.35).toFixed(2)}s"/>`;
      }
      return g;
    };
    const ozoneMotes = () => {
      let g = '';
      /* 风管内：与正常送风同样的流动节奏，只是换成紫色 */
      const lanes = [D + 16, D + 30, D + 44];
      for (let i = 0; i < 34; i++) {
        const lane = lanes[i % 3];
        const phase = ((nowSec % 4) + i * 0.21) % 4;
        const r = 1.8 + (i % 3) * 0.55;
        g += `<circle class="oz-mote" cx="72" cy="${lane + ((i * 5) % 5) - 2}" r="${r}"
          style="animation-delay:-${phase.toFixed(2)}s;animation-duration:${(3.8 + (i % 4) * 0.3).toFixed(2)}s"/>`;
      }
      /* 洁净区内的臭氧分子：房间里的扩散与涡流，密度随浓度升 */
      for (let i = 0; i < 14; i++) {
        const x = 786 + ((i * 41) % 152);
        const y = D - 18 + ((i * 29) % 96);
        const phase = ((nowSec % 3) + i * 0.19) % 3;
        g += `<circle class="oz-mote in-room" cx="${x}" cy="${y}" r="2.4" style="animation-delay:-${phase.toFixed(2)}s"/>`;
      }
      return g;
    };

    // 小工具
    const tag  = (x, y, t) => `<text x="${x}" y="${y}" text-anchor="middle" class="pid-tag">${t}</text>`;
    const name = (x, y, t) => `<text x="${x}" y="${y}" text-anchor="middle" class="pid-name">${t}</text>`;
    const val  = (x, y, t, c) => `<text x="${x}" y="${y}" text-anchor="middle" class="pid-val"${c ? ` fill="${c}"` : ''}>${t}</text>`;
    const arrow = (x) => `<path d="M ${x} ${D + 22} l 9 8 l -9 8 z" fill="${running ? '#22d3ee' : '#3b4b5e'}"/>`;

    // 风阀：管内竖直挡板，按开度填充
    const damper = (x, w, pct, t, nm) => {
      const h = (DB - D - 12) * Math.min(100, Math.max(0, pct)) / 100;
      return `<g>
        <rect x="${x}" y="${D + 6}" width="${w}" height="${DB - D - 12}" fill="#0f151d" stroke="${dim}"/>
        <rect x="${x + 2}" y="${DB - 6 - h}" width="${w - 4}" height="${h}" fill="#22d3ee" opacity=".55"/>
        ${tag(x + w / 2, D - 10, t)}${val(x + w / 2, DB + 18, Math.round(pct) + '%')}${name(x + w / 2, DB + 32, nm)}
      </g>`;
    };

    // 过滤器：竖向折线
    const filter = (x, w, t, dp, alert) => {
      const bars = Math.floor(w / 12);
      let g = `<rect x="${x}" y="${D}" width="${w}" height="${DB - D}" fill="#0f151d" stroke="${dim}"/>`;
      for (let i = 0; i < bars; i++) {
        const bx = x + 8 + i * 12;
        g += `<line x1="${bx}" y1="${D + 8}" x2="${bx}" y2="${DB - 8}" stroke="#3b4b5e" stroke-width="2"/>`;
      }
      return `<g>${g}${tag(x + w / 2, D - 10, t)}${val(x + w / 2, DB + 18, dp + ' Pa', alert ? '#f87171' : '')}</g>`;
    };

    // 盘管：下方带水路
    const coil = (x, w, t, nm, pct, tone) => {
      const c = tone === 'cool' ? '#0e7490' : '#8a5a10';
      let g = `<rect x="${x}" y="${D}" width="${w}" height="${DB - D}" fill="${tone === 'cool' ? '#0b1a22' : '#1c1408'}" stroke="${c}"/>`;
      for (let i = 0; i < 4; i++) {
        const yy = D + 10 + i * ((DB - D - 20) / 3);
        g += tone === 'cool'
          ? `<line x1="${x + 6}" y1="${yy}" x2="${x + w - 6}" y2="${yy}" stroke="${c}" stroke-width="2"/>`
          : `<path d="M ${x + 8} ${yy} q 6 6 0 12 q -6 6 0 12" stroke="${c}" stroke-width="2" fill="none"/>`;
      }
      const cx = x + w / 2;
      return `<g>${g}
        ${tag(cx, D - 10, t)}
        <line x1="${cx}" y1="${DB}" x2="${cx}" y2="252" stroke="${c}" stroke-width="2"/>
        <rect x="${cx - 17}" y="252" width="34" height="26" rx="4" fill="#0f151d" stroke="${c}"/>
        <rect x="${cx - 14}" y="${278 - 22 * pct / 100}" width="28" height="${22 * pct / 100}" fill="#22d3ee" opacity=".5"/>
        ${val(cx, 294, Math.round(pct) + '%')}${name(cx, 308, nm)}
      </g>`;
    };

    return `
    <div class="card" style="padding:10px">
      <div class="card-hd" id="jump-flow" style="padding:0 6px 8px">
        <h2>机组流程 AHU-01 <a href="#/overview" data-jump="#jump-top" class="jump">↑主控</a></h2>
        <span class="sp">${C.pill(seasonName(AHU.season), AHU.season === 'summer' ? 'warn' : 'info')} ${AHU.dehumid ? C.pill('除湿+再热', 'warn') + ' ' : ''}${AHU.ozone.on ? C.pill('臭氧中', 'bad') + ' ' : ''}${C.pill(modeName(AHU.mode), AHU.mode === 'RUN' ? 'ok' : AHU.mode === 'FAULT' ? 'bad' : AHU.mode === 'STANDBY' ? 'info' : '')}</span>
      </div>
      <div class="pid-wrap">
        <svg viewBox="0 0 1000 440" preserveAspectRatio="xMidYMid meet">
          <!-- 主风管 -->
          <rect x="60" y="${D}" width="900" height="${DB - D}" fill="#0d141c" stroke="${line}" stroke-width="1.5"/>
          ${ozMode ? ozoneMotes() : (p.airflow > 500 ? flowMotes() : '')}

          <!-- 新风入口 -->
          <path d="M 30 ${D + 30} l 26 0" stroke="${line}" stroke-width="2"/>
          <path d="M 56 ${D + 22} l 10 8 l -10 8 z" fill="${running ? '#22d3ee' : '#3b4b5e'}"/>
          <text x="10" y="${D + 12}" class="pid-name">新风</text>
          <text x="10" y="${D + 58}" class="pid-name">${(p.airflow * 0.28 | 0).toLocaleString()}</text>

          <!-- 新风阀 -->
          ${damper(72, 22, o.freshDamper, 'FV-101', '新风阀')}

          <!-- 混风点 -->
          <circle cx="180" cy="${D + 30}" r="4" fill="${line}"/>

          <!-- 初效 -->
          ${filter(196, 40, '初效 G4', AHU.filters[0].dp, AHU.filters[0].dp > AHU.filters[0].alarm)}

          <!-- 表冷 -->
          ${coil(262, 60, '表冷 TV-101', '冷冻水', o.coolValve, 'cool')}

          <!-- 加热 -->
          ${coil(348, 60, '加热 TV-102', '热水', o.heatValve, 'heat')}

          <!-- 加湿 -->
          <g>
            <rect x="434" y="${D}" width="40" height="${DB - D}" fill="#101a1a" stroke="${dim}"/>
            <line x1="446" y1="${D}" x2="446" y2="${D + 18}" stroke="#7d8b9c" stroke-width="2"/>
            <line x1="462" y1="${D}" x2="462" y2="${D + 18}" stroke="#7d8b9c" stroke-width="2"/>
            <path d="M 446 ${D + 18} L 446 ${DB - 8} M 454 ${D + 18} L 454 ${DB - 14} M 462 ${D + 18} L 462 ${DB - 10}"
                  stroke="#22d3ee" stroke-width="2" opacity="${0.15 + o.humidValve / 130}"/>
            ${tag(454, D - 10, 'HV-101')}
            ${val(454, DB + 18, Math.round(o.humidValve) + '%')}
            ${name(454, DB + 32, '干蒸汽')}
          </g>

          <!-- 送风机 -->
          <g class="${running ? '' : 'fan-off'}">
            <circle cx="560" cy="${D + 30}" r="30" fill="#0f151d" stroke="${running ? '#22d3ee' : dim}" stroke-width="1.5"/>
            <g class="fan-blades${running ? ' spin' : ''}">
              <path d="M 560 ${D + 30} L 560 ${D + 8} A 22 22 0 0 1 575 ${D + 14} Z" fill="${running ? '#22d3ee' : '#3b4b5e'}" opacity=".85"/>
              <path d="M 560 ${D + 30} L 582 ${D + 30} A 22 22 0 0 1 576 ${D + 45} Z" fill="${running ? '#22d3ee' : '#3b4b5e'}" opacity=".85"/>
              <path d="M 560 ${D + 30} L 560 ${D + 52} A 22 22 0 0 1 545 ${D + 46} Z" fill="${running ? '#22d3ee' : '#3b4b5e'}" opacity=".85"/>
              <path d="M 560 ${D + 30} L 538 ${D + 30} A 22 22 0 0 1 544 ${D + 15} Z" fill="${running ? '#22d3ee' : '#3b4b5e'}" opacity=".85"/>
            </g>
            <circle cx="560" cy="${D + 30}" r="4" fill="${running ? '#22d3ee' : '#3b4b5e'}"/>
          </g>
          ${tag(560, D - 10, 'VFD-101 送风机·定频')}
          ${val(560, DB + 18, o.vfd.toFixed(1) + ' Hz')}
          ${name(560, DB + 32, p.airflow.toLocaleString() + ' m³/h · ' + p.staticP + ' Pa')}

          <!-- 中效 -->
          ${filter(626, 40, '中效 F8', AHU.filters[1].dp, AHU.filters[1].dp > AHU.filters[1].alarm)}

          <!-- 高效 -->
          ${filter(700, 40, '高效 H13', AHU.filters[2].dp, AHU.filters[2].dp > AHU.filters[2].alarm)}

          <!-- 洁净区 -->
          <g>
            <rect x="772" y="${D - 30}" width="180" height="140" rx="6" fill="#0b1a22" stroke="#22d3ee" stroke-dasharray="5 4"/>
            ${tag(862, D - 10, 'ISO 7 洁净区')}
            ${val(862, D + 16, p.roomTemp.toFixed(1) + ' ℃ · ' + p.roomRH.toFixed(0) + ' %RH')}
            ${ozMode
              ? val(862, D + 40, (fmtOzone() === '未知' ? '臭氧未知' : fmtOzone() + ' 臭氧'), '#c4b5fd')
              : val(862, D + 40, '+' + p.roomDP.toFixed(1) + ' Pa', p.roomDP < 5 ? '#f87171' : '#34d399')}
            ${name(862, D + 62, ozMode ? '门禁锁定 · 禁止入内' : p.ach.toFixed(1) + ' 次/h · 200 m²')}
          </g>

          <!-- 回风管 -->
          <path d="M 880 ${D + 110} L 880 372 L 180 372 L 180 ${DB}" fill="none" stroke="${line}" stroke-width="1.5"/>
          ${name(760, 364, '回风 ≈' + (p.airflow * 0.72 | 0).toLocaleString() + ' m³/h（按 72% 设计值）')}
          <g>
            <rect x="286" y="358" width="34" height="28" rx="3" fill="#0f151d" stroke="${dim}"/>
            <rect x="289" y="${384 - 24 * o.returnDamper / 100}" width="28" height="${24 * o.returnDamper / 100}" fill="#22d3ee" opacity=".45"/>
            ${tag(303, 352, 'FV-102 回风阀')}${val(303, 400, Math.round(o.returnDamper) + '%')}
          </g>

          <!-- 排风支管 -->
          <path d="M 560 372 L 560 392" stroke="${dim}" stroke-width="1.5" stroke-dasharray="4 4"/>
          <g>
            <rect x="543" y="392" width="34" height="24" rx="3" fill="#0f151d" stroke="${dim}"/>
            <rect x="546" y="${414 - 20 * o.exhaustDamper / 100}" width="28" height="${20 * o.exhaustDamper / 100}" fill="#22d3ee" opacity=".45"/>
            ${tag(560, 428, 'FV-103 排风阀')}
          </g>

          <!-- 臭氧发生器 KM-102 -->
          <g opacity="${ozMode ? 1 : 0.85}">
            <rect x="621" y="284" width="124" height="66" rx="5"
                  fill="${ozMode ? '#241a3d' : '#0f151d'}" stroke="${ozMode ? '#a78bfa' : dim}"/>
            <text x="683" y="303" text-anchor="middle" class="pid-tag">臭氧发生器 KM-102</text>
            <text x="683" y="321" text-anchor="middle" class="pid-name">50 g/h · 石英管</text>
            <text x="683" y="339" text-anchor="middle" class="pid-val" fill="${ozMode ? '#c4b5fd' : '#5b6b7c'}">${ozMode ? '● 喷射中' : '○ 待机'}</text>
            <path d="M 683 284 L 683 ${DB + 2}" stroke="${ozMode ? '#a78bfa' : dim}" stroke-width="1.5" stroke-dasharray="3 3"/>
            <circle cx="683" cy="${DB + 2}" r="3" fill="${ozMode ? '#a78bfa' : dim}"/>
          </g>

          <!-- 流向箭头 -->
          ${[130, 246, 336, 422, 500, 612, 680, 754].map(arrow).join('')}
        </svg>
      </div>
      <div class="note" style="padding:6px 8px 0">
        青色离子 = 正常送风的空气流向；紫色分子 = 臭氧（风机 35 Hz 循环，臭氧随气流送进房间再经回风回到机组）。
        阀门填充高度即开度，风机叶片转动即运行。
      </div>
    </div>

    <!--SPLIT-->
    <div class="grid g4 four-kpi">
      <div class="card">${C.kpi('送风温度', p.supplyTemp.toFixed(1), '℃', 'ST-102 · 设定 ' + AHU.sp.temp)}</div>
      <div class="card">${C.kpi('送风湿度', p.supplyRH.toFixed(1), '%RH', 'HT-101 · 设定 ' + AHU.sp.rh)}</div>
      <div class="card">${C.kpi('盘管后温度', p.coilTemp.toFixed(1), '℃', 'SPT-101 · 防冻 ≤2 ℃ 动作')}</div>
      <div class="card">${C.kpi('送风静压', p.staticP, 'Pa', 'PT-101')}</div>
    </div>

    <div class="grid g-2-1">
      <div class="card">
        <div class="card-hd"><h2>臭氧发生器 KM-102</h2><span class="sp">${ozMode ? C.pill(AHU.mode === 'SANITIZE' ? '消毒中' : '排残中', 'bad') : C.pill('待机', '')}</span></div>
        <table>
          <tr><th>项</th><th>值</th></tr>
          <tr><td>类型 / 产量</td><td class="num">石英管式 · 50 g/h（600 m³ 到 20 ppm 理论 31 min，扣滤材损耗实际约 45~60 min）</td></tr>
          <tr><td>浓度控制</td><td>闭环：实测 &lt;18 ppm 补投、≥22 ppm 停投。不按时间开环投——4 倍产量照旧定时会冲到 30 ppm 以上</td></tr>
          <tr><td>安装位置</td><td>送风机出口与中效之间，逆气流喷射进主管</td></tr>
          <tr><td>控制点</td><td class="num">DO-07 / KM-102（继电器输出，联锁不可绕过）</td></tr>
          <tr><td>反馈</td><td>无运行反馈接点（建议加：发生器故障 DI，见 §3.3 待补）</td></tr>
          <tr><td>运行状态</td><td>${AHU.ozone.on ? '<b style="color:var(--violet)">发生中</b>' : '停止'}</td></tr>
          <tr><td>当前浓度</td><td class="num">${fmtOzone()}（OZ-101，0~50 ppm）</td></tr>
          <tr><td>${AHU.mode === 'SANITIZE' ? '达标维持 / 剩余' : '消毒 / 排残剩余'}</td><td class="num">${AHU.mode === 'SANITIZE' ? (() => { const h = AHU.ozone.hold || 0; return Math.floor(h / 60) + ' 分 / 还差 ' + Math.ceil((3600 - h) / 60) + ' 分'; })() : ozMode ? Math.floor(AHU.ozone.remain / 60) + ' 分 ' + String(AHU.ozone.remain % 60).padStart(2, '0') + ' 秒' : '—'}</td></tr>
          <tr><td>累计运行</td><td class="num">${(AHU.ozone.totalMin || 0).toFixed(0)} 分钟</td></tr>
          <tr><td>维护</td><td>石英管每 8000 h 或浓度衰减 20 % 时更换；进气须干燥过滤</td></tr>
        </table>
      </div>
      <div class="card">
        <div class="card-hd"><h2>消毒流程</h2><span class="sp">达标维持 60 min + 排残 30 min</span></div>
        <div class="oz-steps">
          <div class="oz-step ${AHU.mode === 'SANITIZE' ? 'on' : ''}"><b>1 密闭</b><span>新风/排风关 · 回风全开 · 风机 35 Hz 内循环 · 门禁锁定</span></div>
          <div class="oz-step ${AHU.mode === 'SANITIZE' ? 'on' : ''}"><b>2 发生</b><span>KM-102 按实测闭环投运（18 补 / 22 停），达标维持 60 min</span></div>
          <div class="oz-step ${AHU.mode === 'PURGE' ? 'on' : ''}"><b>3 排残</b><span>新风 100 % + 排风全开 + 风机 50 Hz，30 min</span></div>
          <div class="oz-step"><b>4 放行</b><span>浓度 &lt;0.1 ppm 持续 5 min 才解除门禁<span style="color:#fbbf24">（演示层为瞬时判据，固件补计时）</span></span></div>
        </div>
        <div class="note">排残未完成时任何模式切换都会被拦下（E-105）。OZ-101 与 OZ-102 任一失效，按「未达标」处理。</div>
      </div>
    </div>`;
  },

  /* ---------- 3 温湿度 ---------- */
  climate() {
    const p = AHU.pv, s = AHU.sp;
    return `
    <div class="grid g2">
      <div class="card">
        <div class="card-hd"><h2>送风温度趋势</h2><span class="sp">最近 2 分钟</span></div>
        <canvas id="c-temp" style="width:100%;height:170px"></canvas>
        <div style="display:flex;justify-content:space-between;font-size:12px;color:var(--dim)">
          <span>当前 <b style="color:var(--cyan)">${p.supplyTemp.toFixed(1)} ℃</b></span>
          <span>设定 ${s.temp} ℃</span>
          <span>回风 ${p.returnTemp.toFixed(1)} ℃</span>
          <span>房间 ${p.roomTemp.toFixed(1)} ℃</span>
        </div>
      </div>
      <div class="card">
        <div class="card-hd"><h2>送风湿度趋势</h2><span class="sp">最近 2 分钟</span></div>
        <canvas id="c-rh" style="width:100%;height:170px"></canvas>
        <div style="display:flex;justify-content:space-between;font-size:12px;color:var(--dim)">
          <span>当前 <b style="color:var(--violet)">${p.supplyRH.toFixed(1)} %RH</b></span>
          <span>设定 ${s.rh} %RH</span>
          <span>回风 ${p.returnRH.toFixed(1)} %RH</span>
          <span>房间 ${p.roomRH.toFixed(1)} %RH</span>
        </div>
      </div>
    </div>

    <div class="grid g2">
      <div class="card">
        <div class="card-hd"><h2>温度回路 TIC-101</h2><span class="sp">采样 1 s</span></div>
        <table>
          <tr><th>项</th><th>值</th></tr>
          <tr><td>设定值 SP</td><td class="num">${s.temp} ℃</td></tr>
          <tr><td>测量值 PV</td><td class="num">${p.supplyTemp.toFixed(2)} ℃</td></tr>
          <tr><td>偏差 e</td><td class="num">${(p.supplyTemp - s.temp).toFixed(2)} ℃</td></tr>
          <tr><td>比例 Kp / 积分 Ti / 微分 Td</td><td class="num">3.0 / 120 s / 20 s</td></tr>
          <tr><td>当前输出</td><td class="num">表冷 ${AHU.out.coolValve.toFixed(0)} % / 加热 ${AHU.out.heatValve.toFixed(0)} %</td></tr>
          <tr><td>死区</td><td class="num">±0.8 ℃（双阀互斥）</td></tr>
          <tr><td>季节工况</td><td>${seasonName(AHU.season)} · ${AHU.seasonMode === 'auto' ? '自动判定（需人工确认）' : '手动锁定'}</td></tr>
          <tr><td>除湿工况</td><td>${AHU.season !== 'summer' ? '当前非夏季工况，除湿回路不投入' : AHU.dehumid ? '<b style="color:var(--warn)">除湿 + 再热中</b>：表冷压至露点，加热补回送风温度，双阀互斥解除' : '未触发（回风含湿量 &gt; 8.8 g/kg 才启动）'}</td></tr>
        </table>
      </div>
      <div class="card">
        <div class="card-hd"><h2>湿度回路 HIC-101</h2><span class="sp">采样 1 s</span></div>
        <table>
          <tr><th>项</th><th>值</th></tr>
          <tr><td>设定值 SP</td><td class="num">${s.rh} %RH</td></tr>
          <tr><td>测量值 PV</td><td class="num">${p.supplyRH.toFixed(1)} %RH</td></tr>
          <tr><td>偏差 e</td><td class="num">${(p.supplyRH - s.rh).toFixed(1)} %RH</td></tr>
          <tr><td>加湿阀输出</td><td class="num">${AHU.out.humidValve.toFixed(0)} %</td></tr>
          <tr><td>除湿方式</td><td>${AHU.season === 'summer' ? '表冷降温至露点以下 + 再热补温' : '本季不除湿'}</td></tr>
          <tr><td>互锁</td><td>风机停 或 加热 &gt;70 % 或 除湿工况 → 加湿关闭</td></tr>
        </table>
      </div>
    </div>`;
  },

  /* ---------- 4 风量与压差 ---------- */
  airflow() {
    const p = AHU.pv, s = AHU.sp, o = AHU.out;
    const achPct = Math.min(100, (p.ach / 35) * 100);
    const dpPct = Math.max(0, Math.min(100, ((p.roomDP + 20) / 60) * 100));
    return `
    <div class="grid g4">
      <div class="card">${C.kpi('送风量', p.airflow.toLocaleString(), 'm³/h', '额定 18000')}</div>
      <div class="card">${C.kpi('换气次数', p.ach.toFixed(1), '次/h', '设计 ≥25', p.ach < 25 ? 'bad' : 'ok')}</div>
      <div class="card">${C.kpi('房间压差', p.roomDP.toFixed(1), 'Pa', `设定 +${s.dp} Pa`, p.roomDP < 5 ? 'bad' : 'ok')}</div>
      <div class="card">${C.kpi('送风静压', p.staticP, 'Pa', 'PT-101')}</div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>房间压差趋势</h2><span class="sp">PDIC-101 · 设定 +${s.dp} Pa</span></div>
      <canvas id="c-dp" style="width:100%;height:170px"></canvas>
    </div>

    <div class="grid g2">
      <div class="card">
        <div class="card-hd"><h2>压差控制说明</h2></div>
        <table>
          <tr><th>执行器</th><th>作用</th><th>范围</th></tr>
          <tr><td>回风阀 FV-102</td><td>主控（连续调节）</td><td class="num">20~95 %</td></tr>
          <tr><td>排风阀 FV-103</td><td>辅控（快调，防压差冲高）</td><td class="num">5~60 %</td></tr>
          <tr><td>送风机 VFD-101</td><td>定频，保恒定送风量</td><td class="num">43.0 Hz</td></tr>
          <tr><td>当前回风阀 / 排风阀</td><td>—</td><td class="num">${o.returnDamper.toFixed(0)} % / ${o.exhaustDamper.toFixed(0)} %</td></tr>
        </table>
        <div class="note">
          风机定频保换气次数，压差全部交给风阀 —— 这样"恒定风量"和"正压"不再抢同一个执行器。<br>
          回风阀关小 → 室内回风减少 → 正压升高；排风阀开大 → 正压降低。两者一主一辅，避免阀门来回追。
        </div>
      </div>
      <div class="card">
        <div class="card-hd"><h2>风量分配</h2></div>
        <div style="display:flex;flex-direction:column;gap:14px;padding-top:6px">
          <div>
            <div style="display:flex;justify-content:space-between;font-size:13px;margin-bottom:6px"><span>新风</span><span class="num">${(p.airflow * 0.28 | 0).toLocaleString()} m³/h</span></div>
            ${C.bar(28)}
          </div>
          <div>
            <div style="display:flex;justify-content:space-between;font-size:13px;margin-bottom:6px"><span>回风</span><span class="num">${(p.airflow * 0.72 | 0).toLocaleString()} m³/h</span></div>
            ${C.bar(72)}
          </div>
          <div>
            <div style="display:flex;justify-content:space-between;font-size:13px;margin-bottom:6px"><span>换气次数</span><span class="num">${p.ach.toFixed(1)} / 25 次每时</span></div>
            ${C.bar(achPct, p.ach < 25 ? 'bad' : 'ok')}
          </div>
          <div>
            <div style="display:flex;justify-content:space-between;font-size:13px;margin-bottom:6px"><span>压差</span><span class="num">+${p.roomDP.toFixed(1)} / +${s.dp} Pa</span></div>
            ${C.bar(dpPct, p.roomDP < 5 ? 'bad' : p.roomDP < 8 ? 'warn' : 'ok')}
          </div>
        </div>
      </div>
    </div>`;
  },

  /* ---------- 5 过滤器 ---------- */
  filters() {
    return `
    <div class="grid g3">
      ${AHU.filters.map((f) => {
        const pct = Math.min(100, (f.dp / f.alarm) * 100);
        const tone = pct >= 100 ? 'bad' : pct >= 80 ? 'warn' : 'ok';
        const lifePct = Math.round((1 - f.life) * 100);
        return `<div class="card">
          <div class="card-hd"><h2>${f.grade} ${f.name}</h2>${C.pill(pct >= 100 ? '需更换' : pct >= 80 ? '接近阈值' : '正常', tone === 'ok' ? 'ok' : tone === 'warn' ? 'warn' : 'bad')}</div>
          <div class="kpi"><div class="val">${f.dp}<span class="unit">Pa</span></div>
            <div class="sub">报警阈值 ${f.alarm} Pa · 初装 ${f.init} Pa</div></div>
          ${C.bar(pct, tone)}
          <div style="font-size:12px;color:var(--dim);display:flex;justify-content:space-between">
            <span>剩余寿命</span><span class="num">${lifePct} %</span>
          </div>
        </div>`;
      }).join('')}
    </div>

    <div class="card">
      <div class="card-hd"><h2>更换记录</h2><span class="sp">最近 3 次</span></div>
      <table>
        <tr><th>日期</th><th>过滤器</th><th>初装压差</th><th>更换原因</th></tr>
        <tr><td class="num">2026-11-02</td><td>中效 F8</td><td class="num">118 Pa</td><td>定期更换（6 个月）</td></tr>
        <tr><td class="num">2026-09-18</td><td>初效 G4</td><td class="num">62 Pa</td><td>压差 156 Pa 超阈值</td></tr>
        <tr><td class="num">2026-05-06</td><td>高效 H13</td><td class="num">220 Pa</td><td>年度更换</td></tr>
      </table>
      <div class="note">压差只增不减，一旦回落说明滤料破损或密封失效，应立即查漏，不是「变好了」。</div>
    </div>`;
  },

  /* ---------- 6 报警 ---------- */
  alarms() {
    const act = activeAlarms();
    const hist = AHU.alarms.filter((a) => !a.active);
    const item = (a) => `
      <div class="alarm-item lv-${a.level} ${a.acked ? 'acked' : ''}">
        <div class="alarm-main">
          <div class="alarm-title">${a.name}</div>
          <div class="alarm-meta"><span class="alarm-code">${a.code}</span> · ${a.time} · ${lvlName(a.level)}${a.acked ? ' · 已确认' : ''}${a.latched && !a.active ? ' · <b>待复位</b>（条件已消失）' : ''}${a.active && a.latched ? ' · 锁存' : ''}</div>
        </div>
        ${a.active && !a.acked ? `<button class="btn ghost" style="height:44px;min-height:44px;padding:0 14px" data-ack="${a.code}">确认</button>` : ''}
        ${a.latched && !a.active ? `<button class="btn primary" style="height:44px;min-height:44px;padding:0 14px" data-reset="${a.code}">复位</button>` : ''}
      </div>`;

    return `
    <div class="grid g4 four-kpi">
      <div class="card">${C.kpi('紧急', act.filter((a) => a.level === 1).length, '条', '停机并声光')}</div>
      <div class="card">${C.kpi('重要', act.filter((a) => a.level === 2).length, '条', '声光 + 置顶')}</div>
      <div class="card">${C.kpi('一般', act.filter((a) => a.level === 3).length, '条', '列表提示')}</div>
      <div class="card">${C.kpi('历史', hist.length, '条', '本机存 1000 条')}</div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>活动报警</h2><span class="sp">未消除前不能清零</span></div>
      ${AHU.mode === 'FAULT' ? '<div class="note" style="margin-bottom:10px;border-color:#7f1d1d">机组处于<b style="color:#f87171">故障</b>：把条件已消失的报警逐条复位后，机组会自动退回「停机」，再按「启动」重启。条件仍成立的报警不会被清掉。</div>' : ''}
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-bottom:12px">
        <button class="btn ghost" style="height:44px;min-height:44px" data-ack-all>全部确认</button>
        <button class="btn primary" style="height:44px;min-height:44px" data-reset-all>确认并复位（条件已消失的）</button>
      </div>
      <div style="display:flex;flex-direction:column;gap:8px">
        ${act.length ? act.map(item).join('') : '<div class="empty">当前无活动报警</div>'}
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>历史记录</h2><span class="sp">按时间倒序</span></div>
      <div style="display:flex;flex-direction:column;gap:8px">
        ${hist.length ? hist.map(item).join('') : '<div class="empty">暂无历史</div>'}
      </div>
    </div>`;
  },

  /* ---------- 6 流程与组态（同页） ---------- */
  /* 旧入口兼容：#/flow 与 #/process 都落到主控页（流程与组态已并入首屏） */
  flow() { return this.overview(); },

  /* ---------- 6.1 机组组态 ---------- */
  config(isCompact) {
    const compact = isCompact === true;
    const cfg = cfgNow();
    const dirty = cfgDirty();
    const c = computeConfig(cfg);

    const stopped = AHU.mode === 'OFF';
    const dims = CONFIG_SCHEMA.map((d) => {
      const locked = !d.hot && !stopped;
      const chips = d.options.map((o) => {
        const act = o.id === cfg[d.key];
        if (locked) {
          return `<button class="cfg-opt locked${act ? ' on' : ''}" disabled title="需停机后调整">${o.label}</button>`;
        }
        return `<button class="cfg-opt${act ? ' on' : ''}" data-cfg="${d.key}:${o.id}" data-name="${o.label}">
          ${act ? '<i class="cfg-dot"></i>' : ''}${o.label}</button>`;
      }).join('');
      const lockTag = locked ? '<span class="cfg-lock">需停机</span>' : (d.hot ? '<span class="cfg-free">可在线</span>' : '<span class="cfg-free">停机时可改</span>');
      return `<div class="cfg-row">
        <div class="cfg-label"><b>${d.name}${lockTag}</b><span>${d.hint}</span></div>
        <div class="cfg-chips">${chips}</div>
      </div>`;
    }).join('');

    const pointRows = [
      ['AI 模拟量输入', c.io.AI], ['AO 模拟量输出', c.io.AO],
      ['DI 开关量输入', c.io.DI], ['DO 开关量输出', c.io.DO]
    ].map(([k, n]) => `<tr><td>${k}</td><td class="num">${n}</td></tr>`).join('') +
      `<tr><td>位号去重后合计</td><td class="num"><b>${c.io.total}</b></td></tr>
       <tr><td class="empty">各选项声明累加（未去重）</td><td class="num empty">${c.declared.AI + c.declared.AO + c.declared.DI + c.declared.DO}</td></tr>`;

    const reconcile = (c.declared.AI + c.declared.AO + c.declared.DI + c.declared.DO) !== c.io.total
      ? `<div class="note" style="color:#fbbf24">声明累加与位号表差 ${Math.abs(c.declared.AI + c.declared.AO + c.declared.DI + c.declared.DO - c.io.total)} 点：同一台设备（KM-101、HV-101、PT-101、风机运行反馈等）在基数与多个选项里被重复列举，<b>一律按位号去重，不按声明相加</b>。最终以 <code>docs/点表.csv</code> 全量位号表为准。</div>`
      : '';
    const conflictNote = c.conflicts.length
      ? `<div class="note" style="color:#f87171"><b>位号撞号 ${c.conflicts.length} 处</b>：<br>${c.conflicts.join('<br>')}</div>`
      : '';
    const untaggedNote = c.untagged.length
      ? `<div class="note" style="color:#fbbf24">有 ${c.untagged.length} 条增项没有给位号（如"DX 能力需求 AO""四通阀 DO"），未计入上方点数，出图前必须补位号。</div>`
      : '';

    const onList = c.on.length
      ? c.implemented.map((x) => `<li>✅ ${x}<span class="sp" style="display:inline;margin-left:6px">演示层已实现</span></li>`).join('') +
        c.pending.map((x) => `<li style="color:#fbbf24">⚪ ${x}<span class="sp" style="display:inline;margin-left:6px">文档条款 · 待固件</span></li>`).join('')
      : '<li class="empty">无</li>';
    const offList = c.off.length
      ? c.off.map((x) => `<li style="color:#f87171">${x}（已取消）</li>`).join('')
      : '<li class="empty">无</li>';

    const commList = c.comms.length
      ? c.comms.map((x) => `<li>${x}</li>`).join('')
      : '<li class="empty">本组态无通讯需求</li>';

    const stepGroups = CONFIG_SCHEMA.map((d) => {
      const o = optionOf(d.key, cfg[d.key]);
      if (!o || !o.step) return '';
      return `<div class="cfg-step">
        <div class="cfg-step-hd"><b>${d.name} · ${o.label}</b></div>
        <div class="cfg-step-signal">${o.signal || '—'}</div>
        <div class="cfg-step-wire">接线：${o.wire || '—'}</div>
        <ol>${o.step.map((s) => `<li>${s}</li>`).join('')}</ol>
      </div>`;
    }).join('');

    const conf = configConflicts(cfg);
    const blockN = conf.filter((x) => x.level === 'block').length;
    const confCard = conf.length ? `
    <div class="card" style="border-color:${blockN ? '#7f1d1d' : '#3b2f13'}">
      <div class="card-hd"><h2>组合冲突检查</h2><span class="sp">${blockN ? `阻断 ${blockN} 条` : '无阻断'} · 提示 ${conf.length - blockN} 条</span></div>
      ${conf.map((x) => `<div class="cfg-conf ${x.level}">
        <b>${x.level === 'block' ? '✕ 阻断' : '! 提示'}　${x.text}</b>
        <span>${x.why}</span>
      </div>`).join('')}
    </div>` : '';

    const riskList = c.risks.length
      ? c.risks.map((r) => `<li>${r}</li>`).join('')
      : '<li class="empty">无</li>';

    return `
    <div class="card">
      <div class="card-hd"><h2>机组组态 · 选型与对接</h2><span class="sp">选定后自动算点位、联锁与通讯</span></div>
      ${compact ? '' : `<div class="note" style="margin-bottom:14px">
        这台机组是通用平台：冷源、热源、加湿、再热、除湿、风机、通讯都能换。选型不是勾个选项就完，
        <b>每选一项都会同时改变四件事</b>：需要的点位、启用或取消的联锁、通讯对接方式、施工与调试步骤。
        下面全部按当前选择实时计算，改完可一键复制摘要交给施工单位。
      </div>`}
      ${dirty ? `<div class="cfg-gate warn">
        <b>有 ${dirty} 项改动尚未生效</b> —— 现在只是草稿，点位与联锁仍按已应用的组态计算。
        确认无误后点「应用并生效」，否则点「放弃」。
        <div class="cfg-apply-row">
          <button class="btn primary" data-cfg-apply style="height:44px" ${AHU.mode !== 'OFF' ? 'disabled' : ''}>应用并生效</button>${AHU.mode !== 'OFF' ? '<small style="color:#fbbf24">运行中不能应用</small>' : ''}
          <button class="btn ghost" data-cfg-discard style="height:44px">放弃改动</button>
        </div>
      </div>` : ''}
      <div class="cfg-gate ${stopped ? 'ok' : 'lock'}">
        ${stopped
          ? '当前机组处于 <b>停机</b>，结构性组态可调整。改完需按下方「变更程序」验证后再投入运行。'
          : `当前机组处于 <b>${modeName(AHU.mode)}</b>，<b>结构性组态已锁定</b>：冷源、热源、加湿、再热、除湿、风机、通讯、门禁、压差、臭氧一律不可改。<br>
             原因：组态改的是 I/O 分配与安全联锁集合，运行中改等于在阀门动作过程中抽走保护。只有「权限层级」可在运行中调整（需管理员）。`}
      </div>
      ${dims}
      ${confCard}
      <div class="cfg-actions">
        <button class="btn ghost" data-cfg-copy style="height:44px">复制组态摘要</button>
        <button class="btn ghost" data-cfg-reset style="height:44px">恢复现场默认</button>
        <span class="sp">位号 ${c.io.total} 点 · 联锁 ${c.on.length} 条（已实现 ${c.implemented.length}）</span>
      </div>
    </div>

    <details class="cfg-fold" ${compact ? '' : 'open'}>
      <summary>点位合计 · 联锁增删（位号去重 ${c.io.total} 点 / 联锁 ${c.on.length} 条）</summary>
    <div class="grid g3">
      <div class="card">
        <div class="card-hd"><h2>点位合计</h2><span class="sp">按位号去重</span></div>
        <table>
          <tr><th>类型</th><th>点数</th></tr>
          ${pointRows}
        </table>
        <div class="note">点位变化会直接改变扩展模块数量与报价。同一台设备只算一次，位号是唯一单位。</div>
        ${reconcile}${conflictNote}${untaggedNote}
      </div>
      <div class="card">
        <div class="card-hd"><h2>启用的联锁</h2><span class="sp">已实现 ${c.implemented.length} · 待固件 ${c.pending.length}</span></div>
        <ul class="cfg-list">${onList}</ul>
        <div class="note">✅ = 演示层有执行体（有变量改写或拦截）；⚪ = 只有文档与界面，<b>固件里还没写，施工与验收不能当已具备保护</b>。</div>
      </div>
      <div class="card">
        <div class="card-hd"><h2>因组态取消的联锁</h2><span class="sp">${c.off.length} 条</span></div>
        <ul class="cfg-list">${offList}</ul>
        <div class="note">取消的联锁必须写进验收单，说明"该保护由谁承担"，不能悄悄消失。</div>
      </div>
    </div>
    </details>

    <details class="cfg-fold" ${compact ? '' : 'open'}>
      <summary>施工与调试清单 · 通讯对接 · 风险</summary>
    <div class="grid g-2-1">
      <div class="card">
        <div class="card-hd"><h2>施工与调试清单</h2><span class="sp">按维度分组</span></div>
        ${stepGroups}
      </div>
      <div class="card">
        <div class="card-hd"><h2>通讯对接</h2><span class="sp">${c.comms.length} 项</span></div>
        <ul class="cfg-list">${commList}</ul>
        <div class="card-hd" style="margin-top:14px"><h2>风险与现场确认</h2></div>
        <ul class="cfg-list risk">${riskList}</ul>
      </div>
    </div>
    </details>

    <details class="cfg-fold" ${compact ? '' : 'open'}>
      <summary>组态变更程序（运行中能不能改）</summary>
    <div class="card">
      <div class="card-hd"><h2>组态变更程序</h2><span class="sp">改硬件必须走流程</span></div>
      <table>
        <tr><th>步骤</th><th>做什么</th><th>谁</th><th>不做的后果</th></tr>
        <tr><td>1 提出</td><td>写明改哪一项、为什么改、涉及哪些点位与联锁</td><td>工程师</td><td>改完无人知道保护被取消了</td></tr>
        <tr><td>2 审批</td><td>凡涉及安全联锁集合变化（臭氧、门禁、防冻、风机故障、消防）需管理员签字</td><td>管理员</td><td>安全链被削弱却没人担责</td></tr>
        <tr><td>3 停机隔离</td><td>切到停机、确认无消毒/排残、断电挂牌、泄压关阀</td><td>操作员 + 电工</td><td>带电改线、阀门突然动作伤人</td></tr>
        <tr><td>4 改线与组态</td><td>按本页「施工与调试清单」接线，组态页逐项确认</td><td>仪表/自控</td><td>点位接错，联锁判据取错信号</td></tr>
        <tr><td>5 变更验证</td><td>逐点核 I/O、逐条测联锁（阀动、风机停、报警、门禁）、空载试运行 2 h</td><td>调试</td><td>上线才发现联锁不动作，只能靠事故发现</td></tr>
        <tr><td>6 归档</td><td>组态摘要、点表、联锁表、验收单同步更新并签字</td><td>工程师</td><td>下一班看不懂这台机组实际是什么配置</td></tr>
      </table>
      <div class="note">
        <b>运行中可以改什么</b>：设定值（温度/湿度/压差）、季节工况确认、报警确认、运行/值班/停机切换、查看趋势 —— 这些不是组态，是操作。<br>
        <b>运行中不能改什么</b>：上面表里标「需停机」的全部维度。尤其不能在线把「臭氧消毒」改成无、或把「门禁联锁」改成不联锁 —— 消毒正在跑的时候抽掉门禁锁，就是中毒事故。
      </div>
    </div>

    </details>
    <div class="card">
      <div class="card-hd"><h2>新增点位清单</h2><span class="sp">与本组态对应</span></div>
      <ul class="cfg-list two-col">${c.points.map((x) => `<li>${x}</li>`).join('')}</ul>
    </div>`;
  },

  /* ---------- 7 参数设置 ---------- */
  /* ===== 模拟测试（摩尔信使 / Modbus 联调） =====
     这一页只在从固件页面打开（LIVE）时有用；在线演示页里给的是说明。 */
  sim() {
    const st = AHU.net || {};
    const s = st.state || null;
    const live = !!st.live;
    const on = live && st.ok;
    const simMode = s && s.sim ? s.sim.mode : 0;
    const force = s && s.sim ? s.sim.force : 0;
    const ai = (s && s.ai) || [];
    const di = (s && s.di) || [];
    const doArr = (s && s.do) || [];
    const ao = (s && s.ao) || [];

    const fmt = (v, unit) => (v === null || v === undefined ? '<span style="color:#fca5a5">断线</span>'
      : `${v}${unit || ''}`);

    const aiRows = NET_POINTS.filter((p) => p.k === 'ai').map((p) => `
      <tr>
        <td class="mono">${p.tag}</td>
        <td>${p.name}</td>
        <td class="num">${fmt(ai[p.i], p.unit)}</td>
        <td class="num" style="color:var(--dim-2)">${p.addr}</td>
        <td><input class="sim-in" type="number" step="0.1" data-force-ai="${p.i}"
             value="${ai[p.i] == null ? '' : ai[p.i]}" ${on && force ? '' : 'disabled'}
             placeholder="${p.lo}~${p.hi}"></td>
      </tr>`).join('');

    const diRows = NET_POINTS.filter((p) => p.k === 'di').map((p) => `
      <tr>
        <td class="mono">${p.tag}</td>
        <td>${p.name}</td>
        <td class="num">${di[p.i] ? '闭合' : '释放'}</td>
        <td class="num" style="color:var(--dim-2)">${p.addr}</td>
        <td>${p.immune
          ? '<span style="color:#fbbf24;font-size:12px">安全点·不可强制</span>'
          : `<button class="btn ghost sim-btn" data-force-di="${p.i}" data-v="${di[p.i] ? 0 : 1}"
               ${on && force ? '' : 'disabled'}>${di[p.i] ? '置释放' : '置闭合'}</button>`}</td>
      </tr>`).join('');

    const outRows = NET_POINTS.filter((p) => p.k === 'do').map((p) => `
      <tr>
        <td class="mono">${p.tag}</td><td>${p.name}</td>
        <td class="num">${doArr[p.i] ? '<span style="color:var(--ok)">吸合</span>' : '释放'}</td>
        <td class="num" style="color:var(--dim-2)">${p.addr}</td>
      </tr>`).join('')
      + NET_POINTS.filter((p) => p.k === 'ao').map((p) => `
      <tr>
        <td class="mono">${p.tag}</td><td>${p.name}</td>
        <td class="num">${ao[p.i] == null ? '--' : ao[p.i] + p.unit}</td>
        <td class="num" style="color:var(--dim-2)">${p.addr}</td>
      </tr>`).join('');

    return `
    <div class="card">
      <div class="card-hd"><h2>模拟测试</h2>
        <span class="sp">${live ? (on ? `固件在线 · ${st.latency || 0} ms` : '未连上固件') : '当前是演示页'}</span>
      </div>
      ${live ? '' : `<div class="note" style="color:#fbbf24">
        这一页要连真机才有数据。用手机连机组热点 <b>AHU-01</b>（密码 cleanroom），
        浏览器打开 <b>http://192.168.4.1</b> 即可。在线演示页不会连固件。</div>`}
      <div class="btn-row">
        <button class="btn ${simMode ? 'primary' : 'ghost'}" data-sim="mode" data-v="${simMode ? 0 : 1}" ${on ? '' : 'disabled'}>
          输出仿真：${simMode ? '开（不动继电器）' : '关'}
        </button>
        <button class="btn ${force ? 'primary' : 'ghost'}" data-sim="force" data-v="${force ? 0 : 1}" ${on ? '' : 'disabled'}>
          读数强制：${force ? '开（可喂假值）' : '关'}
        </button>
        <button class="btn ghost" data-sim="clear" data-v="1" ${on && force ? '' : 'disabled'}>清空全部强制</button>
      </div>
      <div class="note">
        <b>输出仿真</b>开着时，所有 DO/AO 只记账、不驱动硬件——现场还没接线、或者接了线但不想让阀门真动，就开它。
        <b>读数强制</b>开着才能改下面的 AI/DI 读数。急停、消防、防冻、变频器故障四个点<b>永不仿真</b>，联调时也必须看真值。
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>摩尔信使怎么连</h2><span class="sp">Modbus TCP</span></div>
      <table>
        <tr><th>项</th><th>值</th></tr>
        <tr><td>地址</td><td class="mono">192.168.4.1</td></tr>
        <tr><td>端口 / 单元号</td><td class="mono">502 / 1</td></tr>
        <tr><td>开输出仿真</td><td class="mono">写 HR 40320 = 1</td></tr>
        <tr><td>开读数强制</td><td class="mono">写 HR 40321 = 1</td></tr>
        <tr><td>喂 AI 假值</td><td class="mono">写 HR 40330 ~ 40347（工程值×10，有符号）</td></tr>
        <tr><td>喂 DI 假值</td><td class="mono">写 HR 40350 ~ 40364（0/1）</td></tr>
        <tr><td>发启动 / 停机</td><td class="mono">写 HR 40306 = 1 / 2</td></tr>
        <tr><td>读机组状态</td><td class="mono">读 HR 40301（1停机 2运行 3值班 4消毒 5排残 6故障）</td></tr>
        <tr><td>读全部模拟量</td><td class="mono">读输入寄存器 40001 ~ 40018</td></tr>
      </table>
      <div class="note">调防冻：40321=1 → 写 40341（AI-12 盘管后温度）为 −50 → 应看到盘管低温报警并停机。
      调消防：消防是安全点不能仿真，只能现场短接 DI-05 或由 BMS 侧发。</div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>模拟量 AI · 18 点</h2><span class="sp">${force ? '强制已开，可改' : '只读'}</span></div>
      <table>
        <tr><th>位号</th><th>名称</th><th>当前</th><th>地址</th><th>强制值</th></tr>
        ${aiRows}
      </table>
    </div>

    <div class="card">
      <div class="card-hd"><h2>开关量输入 DI · 15 点</h2><span class="sp">${force ? '强制已开，可切' : '只读'}</span></div>
      <table>
        <tr><th>位号</th><th>名称</th><th>状态</th><th>地址</th><th></th></tr>
        ${diRows}
      </table>
    </div>

    <div class="card">
      <div class="card-hd"><h2>输出 DO / AO · 17 点</h2><span class="sp">只读，强推请用摩尔信使写线圈与 HR</span></div>
      <table>
        <tr><th>位号</th><th>名称</th><th>状态</th><th>地址</th></tr>
        ${outRows}
      </table>
    </div>`;
  },

  settings() {
    const row = (label, key, val, unit, range, perm) => `
      <tr>
        <td>${label}</td>
        <td class="num">${val} ${unit}</td>
        <td class="num" style="color:var(--dim-2)">${range}</td>
        <td>${C.pill(perm, perm === '操作员' ? 'info' : 'warn')}</td>
        <td><button class="btn ghost" style="height:44px;min-height:44px;padding:0 14px" data-edit="${key}" data-label="${label}" data-unit="${unit}">修改</button></td>
      </tr>`;

    return `
    <div class="card">
      <div class="card-hd"><h2>运行模式</h2><span class="sp">当前 ${modeName(AHU.mode)}</span></div>
      <div class="btn-row">
        <button class="btn ${AHU.mode === 'RUN' ? 'primary' : ''}" data-mode="RUN" ${allowedFrom(AHU.mode, 'start') && !startBlockReason() ? '' : 'disabled'}>运行</button>
        <button class="btn ${AHU.mode === 'STANDBY' ? 'primary' : ''}" data-mode="STANDBY" ${allowedFrom(AHU.mode, 'standby') && !startBlockReason() ? '' : 'disabled'}>值班</button>
        <button class="btn ${AHU.mode === 'OFF' ? 'primary' : ''}" data-mode="OFF" ${allowedFrom(AHU.mode, 'stop') ? '' : 'disabled'}>停止</button>
        ${V.has('ozone', 'yes') ? '<button class="btn danger" data-mode="SANITIZE">消毒（需二次确认）</button>' : '<div class="note">本机组组态未配臭氧发生器，消毒入口已隐藏。</div>'}
      </div>
      <div class="note">
        运行 → 停止：先关加湿与冷热阀，延时 30 s 吹扫后停风机。停止 → 运行：先开新风阀，延时 10 s 启风机。<span style="color:#fbbf24">（顺序与延时为固件实现，演示层为直接切换）</span>
        防冻开关断开时禁止启动。
      </div>
      <div class="note" style="color:#fca5a5">
        <b>消毒与运行不可直接切换</b>：必须 运行 → 停止（30 s 吹扫，风机停、风阀全关）→ 消毒。<span style="color:#fbbf24">演示层只拦「非停机进消毒」，吹扫计时窗口在固件实现。</span>
        运行中直接点消毒会被拦下，见 §5 转换约束。
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>设定值</h2><span class="sp">改动立即生效并记入操作日志</span></div>
      <table>
        <tr><th>参数</th><th>当前</th><th>可调范围</th><th>权限</th><th></th></tr>
        ${row('送风温度设定', 'temp', AHU.sp.temp, '℃', '16~26', '操作员')}
        ${row('送风湿度设定', 'rh', AHU.sp.rh, '%RH', '30~70', '操作员')}
        ${row('房间压差设定', 'dp', AHU.sp.dp, 'Pa', '5~20', '操作员')}
        ${row('值班频率', 'vfdStandby', AHU.sp.vfdStandby, 'Hz', '20~35', '工程师')}
      </table>
    </div>

    <div class="card">
      <div class="card-hd"><h2>季节工况</h2><span class="sp">当前 ${seasonName(AHU.season)} · 室外 ${AHU.pv.outdoorTemp.toFixed(1)} ℃</span></div>
      <div class="btn-row">
        <button class="btn ${AHU.seasonMode === 'auto' ? 'primary' : ''}" data-season="auto">自动判定</button>
        <button class="btn ${AHU.seasonMode === 'summer' ? 'primary' : ''}" data-season="summer">强制夏季</button>
        <button class="btn ${AHU.seasonMode === 'winter' ? 'primary' : ''}" data-season="winter">强制冬季</button>
      </div>
      <div class="note" style="margin:12px 0 6px">过渡季热泵模式（同一台热泵只能一种模式，当日锁定）</div>
      <div class="btn-row">
        <button class="btn ${(AHU.source.hpMode || 'cool') === 'cool' ? 'primary' : ''}" data-hpmode="cool">热泵供冷</button>
        <button class="btn ${(AHU.source.hpMode || 'cool') === 'heat' ? 'primary' : ''}" data-hpmode="heat">热泵供热</button>
      </div>
      <div class="note">仅过渡季生效：夏季强制制冷、冬季由市政供热（热泵可停）。切模式需停机 ≥3 min 并确认断流（L-38）。</div>
      <table>
        <tr><th>工况</th><th>温度</th><th>湿度</th><th>新风</th></tr>
        <tr><td>夏季（日均 ≥20 ℃）</td><td>表冷降温 + 再热补温</td><td>回风含湿量控制，加湿禁用</td><td>按 CO₂/洁净度，取上限</td></tr>
        <tr><td>过渡季（10~20 ℃）</td><td>表冷微调</td><td>仅加湿，不除湿</td><td>优先新风免费冷却</td></tr>
        <tr><td>冬季（日均 ≤10 ℃）</td><td>加热为主</td><td>干蒸汽加湿</td><td>压到最小新风比节能</td></tr>
      </table>
      <div class="note">
        自动判定要求<b>连续 7 天日均</b>满足条件（演示里压缩成 8 s），且只给建议、不自动切换，
        防止天气反复导致工况来回跳。判定结果需工程师点确认才生效。
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>安全链注入（演示用）</h2><span class="sp">只写采集层，固件里编译剔除</span></div>
      <div class="note" style="margin-bottom:10px">
        真实机组的这四路是<b>硬接线</b>，直进安全继电器，不经过 MCU。这里给几个注入开关，只模拟
        <b>采集层</b>（断线/接点动作），用来验证联锁在演示层是否真的拦得住 —— 业务代码不许改写接点，
        生产固件里这段与按钮一并编译剔除。
      </div>
      <div class="btn-row">
        <button class="btn ${DI('FRZ101') === false ? 'danger' : 'ghost'}" data-inject="FRZ101">${DI('FRZ101') === false ? 'FRZ-101 已断开（防冻动作中）' : '注入 FRZ-101 断开'}</button>
        <button class="btn ${DI('LS101') === false ? 'danger' : 'ghost'}" data-inject="LS101">${DI('LS101') === false ? 'LS-101 已断开（检修门开）' : '注入 LS-101 断开'}</button>
        <button class="btn ${DI('FD101') ? 'danger' : 'ghost'}" data-inject="FD101">${DI('FD101') ? 'FD-101 已闭合（消防）' : '注入 FD-101 闭合'}</button>
        <button class="btn ${DI('VFD101_FAULT') ? 'danger' : 'ghost'}" data-inject="VFD101_FAULT">${DI('VFD101_FAULT') ? 'VFD 故障已注入' : '注入 VFD-101 故障'}</button>
        <button class="btn ${DI('FS201') === false ? 'danger' : 'ghost'}" data-inject="FS201">${DI('FS201') === false ? 'FS-201 已断（冷源失流）' : '注入 FS-201 断流'}</button>
        <button class="btn ${AHU.aiFault.coilTemp ? 'danger' : 'ghost'}" data-inject="coilTemp">${AHU.aiFault.coilTemp ? 'SPT-101 断线（<3.6 mA）' : '注入 SPT-101 断线'}</button>
        <button class="btn ${AHU.sim.sourceStop ? 'danger' : 'ghost'}" data-inject="srcStop">${AHU.sim.sourceStop ? '源侧已停泵（厂务动作）' : '模拟源侧停泵'}</button>
      </div>
      <div class="note">防冻：投循环泵、热水阀不关断、关新风、风机 60 s 后停 → FAULT + E-102。检修门与消防：直接拦启动。FS-201 断：表冷阀立即归零、退除湿、报 E-106。SPT-101 断线：冷/热/湿全部切安全默认并报 E-304，不许沿上次值。</div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>PID 与阈值</h2><span class="sp">工程师权限</span></div>
      <table>
        <tr><th>参数</th><th>值</th><th>说明</th></tr>
        <tr><td>温度 Kp / Ti / Td</td><td class="num">3.0 / 120 s / 20 s</td><td>双阀互斥，死区 ±0.8 ℃</td></tr>
        <tr><td>压差 Kp / Ti</td><td class="num">2.0 / 60 s</td><td>回风阀主控、排风阀辅控（§4.3）</td></tr>
        <tr><td>过滤报警阈值</td><td class="num">150 / 300 / 450 Pa</td><td>初效 / 中效 / 高效</td></tr>
        <tr><td>防冻动作值</td><td class="num">2 ℃</td><td>低于即动作：投循环泵、热水阀不关断、关新风，60 s 后停风机（不停热水阀，L-07）</td></tr>
      </table>
    </div>

    <div class="card">
      <div class="card-hd"><h2>臭氧消毒</h2><span class="sp">工程师权限</span></div>
      <table>
        <tr><th>参数</th><th>值</th><th>说明</th></tr>
        <tr><td>消毒浓度</td><td class="num">20 ppm（18~22 滞环）</td><td>50 g/h 对 600 m³ 理论 31 min 到浓，扣滤材损耗实际 45~60 min</td></tr>
        <tr><td>发生器控制</td><td class="num">按实测闭环</td><td>OZ-101 &lt;18 ppm 补投、≥22 ppm 停投；不按时间开环投（4 倍产量会冲到 30 ppm 以上）。拿不到浓度一律停投</td></tr>
        <tr><td>消毒时长</td><td class="num">达标维持 60 min</td><td>浓度 ≥18 ppm 的累计时长满 60 min 算完成；3 h 攒不够转故障</td></tr>
        <tr><td>排残时长</td><td class="num">30 min</td><td>开新风 + 排风阀全开，风机 50 Hz</td></tr>
        <tr><td>准入条件</td><td class="num">浓度 &lt; 0.1 ppm</td><td>未达标禁止解除门禁</td></tr>
      </table>
      <div class="note">
        臭氧有毒且腐蚀橡胶与铜件：消毒期间新风与排风阀全关、回风全开、风机 35 Hz 循环、门禁锁定，严禁入内；
        结束后必须排残并等浓度降下来才能开锁。程序里这道联锁不允许用「强制」绕过。
      </div>
    </div>

    <div class="card">
      <div class="card-hd"><h2>权限</h2></div>
      <table>
        <tr><th>级别</th><th>登录方式</th><th>能做什么</th><th>不能做什么</th></tr>
        <tr><td>查看</td><td>免密（手机扫码进）</td><td>看全部页面与趋势</td><td>任何操作</td></tr>
        <tr><td>操作员</td><td>工号 + 4 位 PIN</td><td>切模式、改温度/湿度/压差设定、确认报警</td><td>改 PID、阈值、手动强制</td></tr>
        <tr><td>工程师</td><td>工号 + 8 位密码</td><td>全部操作 + PID、阈值、手动强制、更换滤网复位</td><td>删除审计日志</td></tr>
      </table>
      <div class="note">
        手机端按同一套三级权限：未登录只能看，登录后按钮按角色显隐，后端二次校验。<br>
        手动强制 15 分钟无操作自动退回自动，防止遗留强制导致事故。
      </div>
    </div>`;
  }
};

function modeName(m) {
  return { RUN: '运行', STANDBY: '值班', OFF: '停机', SANITIZE: '消毒中', PURGE: '排残中', FAULT: '故障' }[m] || m;
}
function lvlName(l) {
  return { 1: '紧急', 2: '重要', 3: '一般' }[l] || '—';
}
