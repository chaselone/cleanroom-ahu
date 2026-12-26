/* 组件层：仪表、曲线、条形、状态胶囊
   全部原生 SVG / Canvas，不引第三方库 */

const C = {
  /* 圆弧仪表：-135° 到 +135°，共 270° */
  gauge({ value, min, max, unit, label, sp, warnAt, badAt, size = 132 }) {
    const pct = Math.max(0, Math.min(1, (value - min) / (max - min)));
    const START = 135, SWEEP = 270;              // 左下起，顺时针 270°
    const W = size, H = size * 0.8;
    const cx = W / 2, cy = H * 0.62, R = W / 2 - 12;
    const ang = START + SWEEP * pct;

    const pt = (deg, r) => ({ x: +(cx + r * Math.cos(deg * Math.PI / 180)).toFixed(2),
                              y: +(cy + r * Math.sin(deg * Math.PI / 180)).toFixed(2) });
    const arc = (from, to, r) => {
      const p1 = pt(from, r), p2 = pt(to, r);
      const large = Math.abs(to - from) > 180 ? 1 : 0;
      return `M ${p1.x} ${p1.y} A ${r} ${r} 0 ${large} 1 ${p2.x} ${p2.y}`;
    };

    let color = 'var(--cyan)';
    if (badAt !== undefined && value >= badAt) color = 'var(--bad)';
    else if (warnAt !== undefined && value >= warnAt) color = 'var(--warn)';

    const spPt = sp !== undefined ? pt(START + SWEEP * clamp01((sp - min) / (max - min)), R) : null;

    return `<div class="gauge">
      <svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
        <path d="${arc(START, START + SWEEP, R)}" fill="none" stroke="#1f2a37" stroke-width="9" stroke-linecap="round"/>
        <path d="${arc(START, Math.max(START + 0.6, ang), R)}" fill="none" stroke="${color}" stroke-width="9" stroke-linecap="round"/>
        ${spPt ? `<circle cx="${spPt.x}" cy="${spPt.y}" r="3.2" fill="#e6edf5" opacity=".85"/>` : ''}
      </svg>
      <div class="g-val" style="color:${color}">${fmt(value)}<span style="font-size:12px;color:var(--dim)"> ${unit}</span></div>
      <div class="g-label">${label}</div>
      ${sp !== undefined ? `<div class="g-sp">设定 ${fmt(sp)} ${unit}</div>` : ''}
    </div>`;
  },

  /* 折线：直接画在 canvas 上 */
  line(canvas, series, { min, max, colors = ['var(--cyan)'], fill = true, sp = null, unit = '', fixed = false } = {}) {
    if (!canvas) return;
    const dpr = window.devicePixelRatio || 1;
    const w = canvas.clientWidth || 600, h = canvas.clientHeight || 160;
    canvas.width = w * dpr; canvas.height = h * dpr;
    const ctx = canvas.getContext('2d');
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);

    let lo = min, hi = max;
    if (!isFinite(lo) || !isFinite(hi) || hi - lo < 1e-6) { lo = (hi || 0) - 1; hi = (hi || 0) + 1; }
    /* 固定量程只是基准：数据越界时向外扩展，不能把线裁出画布（Claude r2 P1-13） */
    const vals = series.flat().filter(Number.isFinite);
    if (vals.length) {
      const dv = Math.min(...vals), ev = Math.max(...vals);
      if (ev > hi) hi = ev + (hi - lo) * 0.1;
      if (dv < lo) lo = dv - (hi - lo) * 0.1;
    }
    const y = (v) => h - 14 - ((v - lo) / (hi - lo)) * (h - 28);
    const x = (i, n) => 8 + (i / Math.max(1, n - 1)) * (w - 16);

    // 网格 + 纵轴刻度（没刻度的曲线看不出量级，噪声会被读成大波动）
    ctx.strokeStyle = '#1a232f'; ctx.lineWidth = 1;
    ctx.font = '10px system-ui'; ctx.fillStyle = '#7f8fa0'; ctx.textAlign = 'left';
    for (let g = 0; g <= 4; g++) {
      const yy = 14 + g * ((h - 28) / 4);
      ctx.beginPath(); ctx.moveTo(8, yy); ctx.lineTo(w - 8, yy); ctx.stroke();
      const val = hi - (g / 4) * (hi - lo);
      ctx.fillText(val.toFixed(unit === '℃' ? 1 : 0) + unit, w - 40, yy - 2);
    }

    // 设定线：量程固定时也画出来，才能一眼看出偏了多少
    if (sp != null && isFinite(sp)) {
      const sy = y(sp);
      ctx.save();
      ctx.setLineDash([5, 4]); ctx.strokeStyle = 'rgba(251,191,36,.75)'; ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(8, sy); ctx.lineTo(w - 8, sy); ctx.stroke();
      ctx.restore();
      ctx.fillStyle = 'rgba(251,191,36,.9)'; ctx.fillText('设定 ' + sp + unit, 10, sy - 3);
    }

    series.forEach((data, si) => {
      if (!data || !data.length) return;
      const n = data.length;
      const color = resolveColor(colors[si % colors.length]);
      if (fill) {
        const g = ctx.createLinearGradient(0, 0, 0, h);
        g.addColorStop(0, hexA(color, 0.22));
        g.addColorStop(1, hexA(color, 0));
        ctx.beginPath();
        data.forEach((v, i) => (i ? ctx.lineTo(x(i, n), y(v)) : ctx.moveTo(x(i, n), y(v))));
        ctx.lineTo(x(n - 1, n), h - 14); ctx.lineTo(x(0, n), h - 14); ctx.closePath();
        ctx.fillStyle = g; ctx.fill();
      }
      ctx.beginPath();
      data.forEach((v, i) => (i ? ctx.lineTo(x(i, n), y(v)) : ctx.moveTo(x(i, n), y(v))));
      ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.stroke();

      // 末端点
      const lx = x(n - 1, n), ly = y(data[n - 1]);
      ctx.beginPath(); ctx.arc(lx, y(data[n - 1]), 3, 0, Math.PI * 2); ctx.fillStyle = color; ctx.fill();
    });
  },

  bar(pct, tone = '') {
    return `<div class="bar"><i class="${tone}" style="width:${Math.max(0, Math.min(100, pct))}%"></i></div>`;
  },

  pill(text, tone = '') {
    return `<span class="pill ${tone}"><i></i>${text}</span>`;
  },

  kpi(label, value, unit, sub, tone = '') {
    return `<div class="kpi ${tone ? 'val-' + tone : ''}">
      <div class="label">${label}</div>
      <div class="val">${value}<span class="unit">${unit}</span></div>
      ${sub ? `<div class="sub">${sub}</div>` : ''}
    </div>`;
  },

  /* 阀门：按开度填充的蝶阀符号 */
  valve(x, y, pct, label, tag) {
    const fill = Math.max(0, Math.min(100, pct));
    return `<g>
      <rect x="${x}" y="${y - 15}" width="34" height="30" rx="4" fill="#0f151d" stroke="#2a3644"/>
      <rect x="${x + 3}" y="${y + 12 - 26 * fill / 100}" width="28" height="${26 * fill / 100}" rx="2" fill="${fill > 60 ? '#22d3ee' : '#0e7490'}" opacity=".75"/>
      <line x1="${x - 2}" y1="${y + 15}" x2="${x + 36}" y2="${y + 15}" stroke="#2a3644" stroke-width="2"/>
      <text x="${x + 17}" y="${y - 20}" text-anchor="middle" class="pid-tag">${tag}</text>
      <text x="${x + 17}" y="${y + 28}" text-anchor="middle" class="pid-val">${Math.round(fill)}%</text>
      <text x="${x + 17}" y="${y + 41}" text-anchor="middle" class="pid-name">${label}</text>
    </g>`;
  }
};

/* ---- 工具 ---- */
function resolveColor(c) {
  const map = {
    'var(--cyan)': '#22d3ee', 'var(--ok)': '#34d399', 'var(--warn)': '#fbbf24',
    'var(--bad)': '#f87171', 'var(--violet)': '#a78bfa', 'var(--dim)': '#7d8b9c'
  };
  return map[c] || c;
}
function polar(cx, cy, r, deg) {
  const a = (deg - 90) * Math.PI / 180;
  return { x: +(cx + r * Math.cos(a)).toFixed(2), y: +(cy + r * Math.sin(a)).toFixed(2) };
}
function pointer(cx, cy, r, p) {
  const p1 = polar(cx, cy, r - 12, -225 + 270 * p);
  const p2 = polar(cx, cy, r + 4, -225 + 270 * p);
  return `<line x1="${p1.x}" y1="${p1.y}" x2="${p2.x}" y2="${p2.y}" stroke="#e6edf5" stroke-width="2" stroke-linecap="round" opacity=".85"/>`;
}
function clamp01(v) { return Math.max(0, Math.min(1, v)); }
function fmt(v) { return Number(v).toFixed(1); }
function hexA(c, a) {
  if (typeof c === 'string' && c.startsWith('#')) {
    const r = parseInt(c.slice(1, 3), 16), g = parseInt(c.slice(3, 5), 16), b = parseInt(c.slice(5, 7), 16);
    return `rgba(${r},${g},${b},${a})`;
  }
  if (typeof c === 'string' && c.startsWith('var(')) {
    const m = resolveColor(c);
    return hexA(m, a);
  }
  return c;
}
