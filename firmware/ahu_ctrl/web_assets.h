/* 自动生成，勿手改 —— 改 hmi/ 后跑 python3 tools/embed_hmi.py */
#pragma once
#include <Arduino.h>

/* index.html · 2442 B */
static const char HMI_INDEX_HTML[] PROGMEM = R"ahuhmi(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover">
<title>洁净机组 HMI · AHU-01</title>
<link rel="stylesheet" href="css/style.css">
</head>
<body>

<header class="topbar">
  <div class="brand">
    <div class="logo">CA</div>
    <div class="brand-txt">
      <strong>AHU-01 洁净空调机组</strong>
      <span>ISO 7 主区 / 局部 ISO 5 · 18000 m³/h</span>
    </div>
  </div>

  <div class="run-state" id="run-state">
    <span class="dot"></span><span class="state-txt">停机</span>
  </div>

  <button class="estop" id="estop" title="长按 1 秒紧急停机">急停</button>

  <div class="top-right">
    <div class="clock" id="clock">--:--:--</div>
    <div class="user">工程师 · 张三</div>
  </div>
</header>

<div class="alarm-strip" id="alarm-strip" hidden></div>
<div class="oz-strip" id="oz-strip" hidden></div>
<div class="oz-strip" id="season-strip" hidden></div>

<div class="layout">
  <nav class="sidenav" id="sidenav">
    <a href="#/overview" class="nav-item">主控</a>
    <a href="#/climate"  class="nav-item">温湿度</a>
    <a href="#/airflow"  class="nav-item">风量与压差</a>
    <a href="#/filters"  class="nav-item">过滤器</a>
    <a href="#/alarms"   class="nav-item">报警<span class="badge" id="nav-badge">0</span></a>
    <a href="#/settings" class="nav-item">参数设置</a>
    <a href="#/sim"      class="nav-item">模拟测试</a>
  </nav>

  <main class="view" id="view"></main>
</div>

<footer class="statusbar">
  <span class="ok" id="sb-ctrl"><i></i>本地控制</span>
  <span id="sb-bms">BMS 通讯：--</span>
  <span id="sb-scan">采样 1 s</span>
  <span class="ver" id="sb-ver">v0.16 · 50 点 · 可接固件</span>
</footer>

<script>window.addEventListener("error",function(e){var d=document.getElementById("boot-err");if(!d){d=document.createElement("div");d.id="boot-err";d.style.cssText="position:fixed;left:0;right:0;bottom:0;z-index:9999;background:#7f1d1d;color:#fff;padding:10px 12px;font:13px/1.5 system-ui";document.body.appendChild(d);}d.textContent="脚本报错，界面未渲染："+e.message;},true);</script>
<script src="js/data.js"></script>
<script src="js/config.js"></script>
<script src="js/components.js"></script>
<script src="js/net.js"></script>
<script src="js/views.js"></script>
<script src="js/app.js"></script>
</body>
</html>
)ahuhmi";
static const uint32_t HMI_INDEX_HTML_LEN = sizeof(HMI_INDEX_HTML) - 1;

/* css/style.css · 24449 B */
static const char HMI_STYLE_CSS[] PROGMEM = R"ahuhmi(/* 洁净机组 HMI · 深色工业风
   配色：背景近黑，主色青，状态色 绿/黄/红
   面向现场触摸屏：点击区 ≥ 44px，字号不小于 13px */

/* hidden 属性必须真正生效：.oz-strip 等带 display:flex 的元素，否则空条常显（Claude r2 P0-5） */
[hidden]{display:none!important}

:root{
  --bg:#0a0e13;
  --panel:#121821;
  --panel-2:#161e29;
  --line:#1f2a37;
  --txt:#e6edf5;
  --dim:#7d8b9c;
  --dim-2:#556376;
  --cyan:#22d3ee;
  --cyan-d:#0e7490;
  --ok:#34d399;
  --warn:#fbbf24;
  --bad:#f87171;
  --violet:#a78bfa;
  --radius:10px;
  --nav-w:210px;
  --tap:44px;
}

*{box-sizing:border-box;margin:0;padding:0}
html,body{height:100%}
body{
  background:var(--bg);
  color:var(--txt);
  font:14px/1.5 -apple-system,"PingFang SC","Microsoft YaHei",system-ui,sans-serif;
  display:flex;flex-direction:column;
  -webkit-font-smoothing:antialiased;
}
a{color:inherit;text-decoration:none}

/* ---------- 顶栏 ---------- */
.topbar{
  height:60px;flex:0 0 60px;display:flex;align-items:center;gap:16px;
  padding:0 16px;background:var(--panel);border-bottom:1px solid var(--line);
}
.brand{display:flex;align-items:center;gap:10px;min-width:0}
.logo{
  width:34px;height:34px;border-radius:8px;flex:0 0 34px;
  background:linear-gradient(135deg,var(--cyan),var(--cyan-d));
  color:#04141a;font-weight:800;font-size:14px;
  display:flex;align-items:center;justify-content:center;
}
.brand-txt{display:flex;flex-direction:column;min-width:0}
.brand-txt strong{font-size:14px;letter-spacing:.3px;white-space:nowrap}
.brand-txt span{font-size:11px;color:var(--dim);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}

.run-state{
  display:flex;align-items:center;gap:7px;margin-left:8px;
  padding:6px 12px;border-radius:999px;font-size:13px;font-weight:600;
  background:rgba(52,211,153,.1);color:var(--ok);border:1px solid rgba(52,211,153,.28);
}
.run-state .dot{width:8px;height:8px;border-radius:50%;background:currentColor;box-shadow:0 0 0 0 currentColor;animation:pulse 2s infinite}
@keyframes pulse{0%{box-shadow:0 0 0 0 rgba(52,211,153,.5)}70%{box-shadow:0 0 0 8px rgba(52,211,153,0)}100%{box-shadow:0 0 0 0 rgba(52,211,153,0)}}
.run-state.state-off{background:rgba(125,139,156,.1);color:var(--dim);border-color:rgba(125,139,156,.3)}
.run-state.state-standby{background:rgba(34,211,238,.1);color:var(--cyan);border-color:rgba(34,211,238,.3)}
.run-state.state-sanitize{background:rgba(167,139,250,.1);color:var(--violet);border-color:rgba(167,139,250,.3)}
.run-state.state-fault{background:rgba(248,113,113,.12);color:var(--bad);border-color:rgba(248,113,113,.35)}

.top-right{margin-left:auto;display:flex;align-items:center;gap:18px}

/* 急停：常驻顶栏，长按 1 s 触发 */
.estop{
  margin-left:14px;flex-shrink:0;height:44px;min-width:72px;padding:0 16px;border-radius:10px;
  background:linear-gradient(180deg,#dc2626,#b91c1c);color:#fff;border:1px solid #ef4444;
  font-size:15px;font-weight:700;letter-spacing:2px;cursor:pointer;
  box-shadow:0 0 0 1px rgba(239,68,68,.25),0 6px 16px rgba(220,38,38,.28);
}
.estop:active{transform:translateY(1px);background:#991b1b}
@media (max-width:760px){
  .btn.big{height:50px;min-height:50px;font-size:15px;flex:1 1 40%}
}
@media (max-width:760px){ .estop{margin-left:8px;min-width:56px;padding:0 10px;font-size:13px;letter-spacing:1px} }
.clock{font-variant-numeric:tabular-nums;font-size:15px;color:var(--dim);letter-spacing:.5px}
.user{font-size:12px;color:var(--dim);border-left:1px solid var(--line);padding-left:16px}

/* ---------- 报警条 ---------- */
.alarm-strip{
  flex:0 0 auto;display:flex;align-items:center;gap:12px;padding:9px 16px;
  background:rgba(248,113,113,.12);border-bottom:1px solid rgba(248,113,113,.3);
  color:#fecaca;font-size:13px;cursor:pointer;
}
.alarm-strip .lv{font-weight:700;color:var(--bad)}
.alarm-strip .more{margin-left:auto;color:var(--dim)}
.alarm-strip.lv-2{background:rgba(251,191,36,.10);border-bottom-color:rgba(251,191,36,.35);color:#fde68a}
.alarm-strip.lv-2 .lv{color:#fbbf24}
.alarm-strip.lv-3{background:rgba(148,163,184,.10);border-bottom-color:rgba(148,163,184,.3);color:var(--dim)}
.alarm-strip.lv-3 .lv{color:var(--dim-2)}

/* 消毒 / 排残阶段条 */
.oz-strip{
  flex:0 0 auto;display:flex;align-items:center;gap:14px;padding:9px 16px;
  background:rgba(167,139,250,.12);border-bottom:1px solid rgba(167,139,250,.35);
  color:#ddd6fe;font-size:13px;
}
.oz-strip .lv{font-weight:700;color:var(--violet)}
.oz-strip .more{margin-left:auto;color:var(--dim)}

/* 弹窗内的勾选与错误提示 */
/* 空气离子：正常流动（青） / 臭氧循环（紫，同样是流动的——风机在转才叫消毒） */
.mote{fill:#22d3ee;opacity:0;animation-name:mote-flow;animation-timing-function:linear;animation-iteration-count:infinite}
@keyframes mote-flow{
  0%{transform:translateX(0);opacity:0}
  8%{opacity:.85}
  85%{opacity:.85}
  100%{transform:translateX(880px);opacity:0}
}
.oz-mote{fill:#a78bfa;opacity:0;animation-name:mote-flow;animation-timing-function:linear;animation-iteration-count:infinite}
.oz-mote.in-room{fill:#c4b5fd;animation-name:oz-drift}
@keyframes oz-drift{
  0%,100%{transform:translate(0,0) scale(1);opacity:.45}
  50%{transform:translate(10px,-7px) scale(1.2);opacity:.9}
}
.fan-blades.spin{animation:fan-spin 1.4s linear infinite;transform-origin:560px 180px;transform-box:view-box}
@keyframes fan-spin{to{transform:rotate(360deg)}}

/* 总览主控区 */
.card.master{border-color:rgba(34,211,238,.35);background:linear-gradient(180deg,rgba(34,211,238,.06),transparent 60%)}
.master-row{display:flex;gap:10px;flex-wrap:wrap}
.master-hint{margin-top:10px;font-size:12px;color:var(--dim)}
.btn.big{height:54px;min-height:54px;font-size:16px;font-weight:700;flex:1 1 120px;letter-spacing:1px;border-radius:10px}
.btn.big.ok{background:linear-gradient(180deg,#059669,#047857);color:#fff;border:1px solid #10b981}
.btn.big.violet{background:linear-gradient(180deg,#7c3aed,#6d28d9);color:#fff;border:1px solid #a78bfa}
.btn.big.danger{background:linear-gradient(180deg,#dc2626,#b91c1c);color:#fff;border:1px solid #ef4444}
.btn.big:disabled{opacity:.4;cursor:not-allowed}

/* 消毒流程步骤 */
.oz-steps{display:flex;flex-direction:column;gap:8px}
.oz-step{display:flex;gap:10px;align-items:baseline;padding:10px 12px;border-radius:10px;
  background:var(--panel-2);border:1px solid var(--line);font-size:13px;color:var(--dim)}
.oz-step b{color:var(--dim-2);min-width:56px}
.oz-step.on{background:rgba(167,139,250,.12);border-color:rgba(167,139,250,.4);color:#ddd6fe}
.oz-step.on b{color:var(--violet)}


/* 季节工况 */
.season-bar{display:flex;align-items:center;gap:10px;margin-top:10px;flex-wrap:wrap}
.season-chip{font-size:12px;font-weight:700;padding:4px 10px;border-radius:999px;border:1px solid var(--line)}
.season-chip.s-summer{background:rgba(251,191,36,.14);color:#fbbf24;border-color:rgba(251,191,36,.4)}
.season-chip.s-winter{background:rgba(96,165,250,.14);color:#60a5fa;border-color:rgba(96,165,250,.4)}
.season-chip.s-transition{background:rgba(52,211,153,.14);color:#34d399;border-color:rgba(52,211,153,.4)}
.season-sp{font-size:12px;color:var(--dim)}
.btn.season-confirm{height:36px;min-height:36px;font-size:13px;border-color:rgba(251,191,36,.5);color:#fbbf24}

.modal .check{display:flex;align-items:center;gap:10px;font-size:14px;color:var(--txt);
  padding:12px;border:1px solid var(--line);border-radius:10px;background:var(--panel-2);cursor:pointer}
.modal .check input{width:20px;height:20px;accent-color:var(--bad)}
.modal-err{margin:0;color:#fca5a5;font-size:13px}
.btn:disabled{opacity:.45;cursor:not-allowed}

/* ---------- 布局 ---------- */
.layout{flex:1;display:flex;min-height:0}
.sidenav{
  width:var(--nav-w);flex:0 0 var(--nav-w);background:var(--panel);
  border-right:1px solid var(--line);padding:10px 8px;
  display:flex;flex-direction:column;gap:2px;overflow-y:auto;
}
.nav-item{
  display:flex;align-items:center;gap:8px;
  min-height:var(--tap);padding:0 12px;border-radius:8px;
  font-size:14px;color:var(--dim);
}
.nav-item:hover{background:var(--panel-2);color:var(--txt)}
.nav-item.active{background:rgba(34,211,238,.1);color:var(--cyan);font-weight:600;box-shadow:inset 2px 0 0 var(--cyan)}
.badge{
  margin-left:auto;min-width:20px;height:20px;padding:0 6px;border-radius:10px;
  background:var(--bad);color:#2b0707;font-size:11px;font-weight:800;
  display:inline-flex;align-items:center;justify-content:center;
}
.badge[hidden]{display:none}

.view{flex:1;min-width:0;overflow-y:auto;padding:16px;display:flex;flex-direction:column;gap:14px}

/* ---------- 通用卡片 ---------- */
.card{
  background:var(--panel);border:1px solid var(--line);border-radius:var(--radius);
  padding:14px 16px;display:flex;flex-direction:column;gap:10px;
}
.card-hd{display:flex;align-items:center;gap:8px}
.card-hd h2{font-size:13px;font-weight:600;color:var(--dim);letter-spacing:.6px;text-transform:uppercase}
.card-hd .sp{margin-left:auto;font-size:12px;color:var(--dim-2)}

.grid{display:grid;gap:14px}
.g4{grid-template-columns:repeat(4,1fr)}
.g3{grid-template-columns:repeat(3,1fr)}
.g2{grid-template-columns:repeat(2,1fr)}
.g-2-1{grid-template-columns:2fr 1fr}

/* ---------- KPI ---------- */
.kpi{display:flex;flex-direction:column;gap:4px}
.kpi .label{font-size:12px;color:var(--dim)}
.kpi .val{font-size:30px;font-weight:700;font-variant-numeric:tabular-nums;letter-spacing:-.5px;line-height:1.1}
.kpi .unit{font-size:14px;font-weight:500;color:var(--dim);margin-left:4px}
.kpi .sub{font-size:12px;color:var(--dim-2)}
.kpi.val-ok .val{color:var(--ok)}
.kpi.val-warn .val{color:var(--warn)}
.kpi.val-bad .val{color:var(--bad)}

/* ---------- 仪表 ---------- */
.gauge{display:flex;flex-direction:column;align-items:center;gap:2px}
.gauge svg{display:block}
.gauge .g-val{font-size:20px;font-weight:700;font-variant-numeric:tabular-nums}
.gauge .g-label{font-size:12px;color:var(--dim)}
.gauge .g-sp{font-size:11px;color:var(--dim-2)}

/* ---------- 状态胶囊 ---------- */
.pill{
  display:inline-flex;align-items:center;gap:6px;height:24px;padding:0 10px;border-radius:12px;
  font-size:12px;font-weight:600;background:var(--panel-2);color:var(--dim);border:1px solid var(--line);
}
.pill i{width:6px;height:6px;border-radius:50%;background:currentColor}
.pill.ok{color:var(--ok);border-color:rgba(52,211,153,.3);background:rgba(52,211,153,.08)}
.pill.warn{color:var(--warn);border-color:rgba(251,191,36,.3);background:rgba(251,191,36,.08)}
.pill.bad{color:var(--bad);border-color:rgba(248,113,113,.3);background:rgba(248,113,113,.08)}
.pill.info{color:var(--cyan);border-color:rgba(34,211,238,.3);background:rgba(34,211,238,.08)}

/* ---------- 条形 ---------- */
.bar{height:8px;border-radius:4px;background:var(--panel-2);overflow:hidden}
.bar>i{display:block;height:100%;border-radius:4px;background:var(--cyan);transition:width .4s ease}
.bar>i.ok{background:var(--ok)}
.bar>i.warn{background:var(--warn)}
.bar>i.bad{background:var(--bad)}

/* ---------- 表格 ---------- */
table{width:100%;border-collapse:collapse;font-size:13px}
th,td{text-align:left;padding:9px 8px;border-bottom:1px solid var(--line)}
th{font-size:11px;color:var(--dim);font-weight:600;letter-spacing:.5px;text-transform:uppercase}
td.num{font-variant-numeric:tabular-nums}
tr:last-child td{border-bottom:none}

/* ---------- 按钮 ---------- */
.btn{
  min-height:var(--tap);padding:0 16px;border-radius:8px;border:1px solid var(--line);
  background:var(--panel-2);color:var(--txt);font-size:14px;font-weight:600;
  display:inline-flex;align-items:center;justify-content:center;gap:8px;cursor:pointer;
}
.btn:hover{border-color:var(--dim-2)}
.btn.primary{background:rgba(34,211,238,.14);border-color:rgba(34,211,238,.4);color:var(--cyan)}
.btn.danger{background:rgba(248,113,113,.12);border-color:rgba(248,113,113,.4);color:var(--bad)}
.btn.ghost{background:transparent}
.btn:disabled{opacity:.4;cursor:not-allowed}
.btn-row{display:flex;gap:10px;flex-wrap:wrap}

/* ---------- 流程画面 ---------- */
.pid-wrap{background:#080c11;border:1px solid var(--line);border-radius:var(--radius);padding:6px;overflow:hidden}
.pid-wrap svg{width:100%;height:auto;display:block}
.pid-tag{font-size:11px;fill:var(--dim);font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
.pid-val{font-size:13px;fill:var(--txt);font-weight:700;font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
.pid-name{font-size:11px;fill:var(--dim-2)}
.fan-blades{transform-origin:center;transform-box:fill-box;animation:spin 1.6s linear infinite}
@keyframes spin{to{transform:rotate(360deg)}}
.fan-off .fan-blades{animation:none}

/* ---------- 报警列表 ---------- */
.alarm-item{
  display:flex;align-items:flex-start;gap:12px;padding:12px;border-radius:8px;
  background:var(--panel-2);border-left:3px solid var(--dim-2);
}
.alarm-item.lv-1{border-left-color:var(--bad);background:rgba(248,113,113,.07)}
.alarm-item.lv-2{border-left-color:var(--warn);background:rgba(251,191,36,.06)}
.alarm-item.lv-3{border-left-color:var(--dim-2)}
.alarm-item.acked{opacity:.55}
.alarm-main{flex:1;min-width:0;display:flex;flex-direction:column;gap:3px}
.alarm-title{font-size:14px;font-weight:600}
.alarm-meta{font-size:12px;color:var(--dim);font-variant-numeric:tabular-nums}
.alarm-code{font-family:ui-monospace,monospace;font-size:12px;color:var(--dim-2)}

/* ---------- 分区说明 ---------- */
.note{font-size:12px;color:var(--dim-2);line-height:1.6}
.empty{padding:28px;text-align:center;color:var(--dim-2);font-size:13px}

/* ---------- 弹窗 ---------- */
.modal-mask{
  position:fixed;inset:0;background:rgba(3,6,10,.72);backdrop-filter:blur(3px);
  display:flex;align-items:center;justify-content:center;padding:20px;z-index:50;
}
.modal{
  width:min(440px,100%);background:var(--panel);border:1px solid var(--line);
  border-radius:14px;padding:20px;display:flex;flex-direction:column;gap:14px;
  box-shadow:0 24px 60px rgba(0,0,0,.6);
}
.modal h3{font-size:16px}
.modal p{font-size:13px;color:var(--dim);line-height:1.6}
.modal .btn-row{justify-content:flex-end}

/* ---------- 底栏 ---------- */
.statusbar{
  flex:0 0 30px;display:flex;align-items:center;gap:20px;padding:0 16px;
  background:var(--panel);border-top:1px solid var(--line);
  font-size:11px;color:var(--dim-2);
}
.statusbar .ok{display:flex;align-items:center;gap:6px;color:var(--ok)}
.statusbar .ok i{width:6px;height:6px;border-radius:50%;background:currentColor}
.statusbar .ver{margin-left:auto}

/* ---------- 响应式（手机/平板） ---------- */
@media (max-width:900px){
  .g4{grid-template-columns:repeat(2,1fr)}
  .g3,.g-2-1{grid-template-columns:1fr}
}
@media (max-width:720px){
  .topbar{height:auto;flex:0 0 auto;flex-wrap:wrap;padding:10px 12px;gap:10px}
  .brand-txt span{display:none}
  .top-right{width:100%;justify-content:space-between;order:3;border-top:1px solid var(--line);padding-top:8px}
  .user{display:none}
  .run-state{margin-left:auto}
  .layout{flex-direction:column}
  .sidenav{
    width:100%;flex:0 0 auto;flex-direction:row;gap:6px;padding:8px 10px;
    overflow-x:auto;border-right:none;border-bottom:1px solid var(--line);
    -webkit-overflow-scrolling:touch;
  }
  .nav-item{white-space:nowrap;flex:0 0 auto;padding:0 14px;min-height:44px;display:flex;align-items:center}
  .nav-item.active{box-shadow:inset 0 -2px 0 var(--cyan)}
  .view{padding:12px;gap:12px}
  .g4,.g2{grid-template-columns:1fr}
  .kpi .val{font-size:26px}
  .statusbar{font-size:10px;gap:12px}
  .statusbar .ver{display:none}
  .grid.g4.four-kpi{grid-template-columns:repeat(2,1fr)}
  .grid.gauges{grid-template-columns:repeat(3,1fr);gap:4px}
  .grid.gauges .gauge svg{width:100%;height:auto}
  .grid.gauges .g-val{font-size:17px}
  .grid.gauges .g-label,.grid.gauges .g-sp{font-size:10px}
}

/* ---------- 机组组态页 ---------- */
.cfg-row{display:grid;grid-template-columns:170px 1fr;gap:14px;padding:12px 0;border-top:1px solid #17212c}
.cfg-row:first-of-type{border-top:none}
.cfg-label b{display:block;font-size:14px;color:#e6edf5}
.cfg-label span{display:block;font-size:12px;color:#7d8b9c;margin-top:2px;line-height:1.5}
.cfg-chips{display:flex;flex-wrap:wrap;gap:8px}
.cfg-opt{position:relative;display:inline-flex;align-items:center;gap:6px;min-height:40px;padding:0 14px;
  border-radius:8px;border:1px solid #23303d;background:#0f1720;color:#a8b6c6;font-size:13px;cursor:pointer;
  transition:.15s;font-family:inherit}
.cfg-opt:hover{border-color:#2e4152;color:#d6e2ee}
.cfg-opt.on{border-color:#22d3ee;background:rgba(34,211,238,.1);color:#22d3ee;font-weight:600}
.cfg-dot{width:6px;height:6px;border-radius:50%;background:#22d3ee;display:inline-block}
.cfg-actions{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:16px;padding-top:14px;border-top:1px solid #17212c}
.cfg-actions .sp{margin-left:auto;font-size:12px;color:#7d8b9c}
.cfg-list{list-style:none;padding:0;margin:0;font-size:13px;line-height:1.7;color:#b8c6d4}
.cfg-list li{padding:5px 0;border-bottom:1px dashed #17212c}
.cfg-list li:last-child{border-bottom:none}
.cfg-list.two-col{columns:2;column-gap:24px}
.cfg-list.risk li{color:#fbbf24}
.cfg-list .empty{color:#5b6a7a}
.cfg-step{padding:10px 0;border-bottom:1px dashed #17212c}
.cfg-step:last-child{border-bottom:none}
.cfg-step-hd b{font-size:13px;color:#22d3ee}
.cfg-step-signal,.cfg-step-wire{font-size:12px;color:#8b9aab;line-height:1.6;margin-top:3px}
.cfg-step-wire{color:#6f7f90}
.cfg-step ol{margin:6px 0 0 18px;padding:0;font-size:12.5px;color:#b8c6d4;line-height:1.75}
@media (max-width:760px){
  .cfg-row{grid-template-columns:1fr;gap:8px}
  .cfg-list.two-col{columns:1}
}
.cfg-conf{padding:10px 12px;border-radius:8px;margin:8px 0;font-size:13px;line-height:1.6}
.cfg-conf b{display:block;margin-bottom:3px}
.cfg-conf span{color:#8b9aab;font-size:12.5px}
.cfg-conf.block{background:rgba(248,113,113,.08);border-left:3px solid #f87171}
.cfg-conf.block b{color:#f87171}
.cfg-conf.warn{background:rgba(251,191,36,.07);border-left:3px solid #fbbf24}
.cfg-conf.warn b{color:#fbbf24}
.cfg-gate{padding:12px 14px;border-radius:8px;font-size:13px;line-height:1.7;margin-bottom:12px}
.cfg-gate.ok{background:rgba(52,211,153,.08);border-left:3px solid #34d399;color:#a7f3d0}
.cfg-gate.lock{background:rgba(248,113,113,.09);border-left:3px solid #f87171;color:#fecaca}
.cfg-opt.locked{opacity:.42;cursor:not-allowed;border-style:dashed}
.cfg-lock,.cfg-free{display:inline-block;margin-left:8px;font-size:11px;padding:1px 6px;border-radius:4px;vertical-align:middle}
.cfg-lock{background:rgba(248,113,113,.15);color:#f87171}
.cfg-free{background:rgba(52,211,153,.12);color:#34d399}

/* ---------- 流程 + 组态 同页 ---------- */
.flow-cfg{display:grid;grid-template-columns:minmax(0,1.6fr) minmax(0,1fr);gap:16px;align-items:start}
.fc-left{display:flex;flex-direction:column;gap:12px;min-width:0}
.fc-right{position:sticky;top:12px;max-height:calc(100vh - 120px);overflow:auto;padding-right:4px}
.fc-tip{font-size:12px;color:#7d8b9c;margin-bottom:8px;line-height:1.6}
.fc-right .card{margin-bottom:10px}
.cfg-fold{border:1px solid #1c2733;border-radius:10px;margin:10px 0;background:#0c131b}
.cfg-fold>summary{cursor:pointer;padding:11px 14px;font-size:13px;color:#9fb0c0;list-style:none;display:flex;align-items:center;gap:8px}
.cfg-fold>summary::-webkit-details-marker{display:none}
.cfg-fold>summary::before{content:'▸';color:#22d3ee;font-size:12px}
.cfg-fold[open]>summary::before{content:'▾'}
.cfg-fold[open]>summary{border-bottom:1px solid #17212c;color:#d6e2ee}
.cfg-fold .card{border:none;background:transparent;margin:0}
@media (max-width:980px){
  .flow-cfg{grid-template-columns:1fr}
  .fc-right{position:static;max-height:none;overflow:visible}
}

/* 主控页：组态摘要 chips 与区块内跳转（主控 / 流程图 / 组态 同屏后用） */
.cfg-chips{display:inline-flex;flex-wrap:wrap;gap:4px;margin-top:4px}
.cfg-chips i{font-style:normal;font-size:11px;padding:2px 7px;border-radius:20px;background:rgba(34,211,238,.1);border:1px solid rgba(34,211,238,.28);color:#a8e6f2}
a.jump{font-size:11px;color:#22d3ee;text-decoration:none;margin-left:8px;padding:1px 6px;border:1px solid rgba(34,211,238,.3);border-radius:6px}
a.jump:active{background:rgba(34,211,238,.15)}
.cfg-chips i.more{background:transparent;border-color:#26333f;color:#7d8b9c}

/* 主控模式键：亮的是「现在该按的那个」——停机时启动亮绿，运行时停止亮，
   都不亮时为当前所在态（描边灰）。臭氧未装配=虚线暗显不可点，装配了=淡紫可用，消毒中=实心亮。 */
.master-row .btn.mode,.master-row .btn.ozone{
  background:rgba(255,255,255,.035);border:1px solid #2b3a49;color:#8a9cae;
  position:relative;transition:background .15s,border-color .15s,color .15s,box-shadow .15s}
.master-row .btn.mode:active,.master-row .btn.ozone:active{background:rgba(255,255,255,.09)}
.master-row .btn.mode.run.on{background:linear-gradient(180deg,#10b981,#047857);border-color:#34d399;color:#fff;
  box-shadow:0 0 0 2px rgba(16,185,129,.18),0 6px 20px rgba(16,185,129,.26)}
.master-row .btn.mode.stop.on{background:linear-gradient(180deg,#9aa9bb,#5f6d80);border-color:#c3cfdb;color:#0a1119;
  box-shadow:0 0 0 2px rgba(203,213,225,.2),0 6px 20px rgba(148,163,184,.26);font-weight:800}
.master-row .btn.mode.standby.on{background:linear-gradient(180deg,#2563eb,#1e3f9e);border-color:#3b82f6;color:#fff;
  box-shadow:0 0 0 2px rgba(59,130,246,.16),0 6px 18px rgba(59,130,246,.22)}
.master-row .btn.ozone.ready{background:rgba(139,92,246,.12);border-color:rgba(167,139,250,.45);color:#c4b5fd}
.master-row .btn.ozone.on{background:linear-gradient(180deg,#8b5cf6,#6d28d9);border-color:#a78bfa;color:#fff;
  box-shadow:0 0 0 2px rgba(167,139,250,.16),0 6px 18px rgba(139,92,246,.24)}
.master-row .btn.mode:disabled{opacity:1;cursor:default;filter:none;border-color:rgba(148,163,184,.22);color:#75879a;background:rgba(148,163,184,.045)}
.master-row .btn.ozone:disabled{opacity:1;cursor:default;filter:none;color:#5d6b79;border-style:dashed;background:rgba(255,255,255,.02)}
/* 值班当前态：不实心（主操作是升运行），用青描边标出"我在这" */
.master-row .btn.mode.cur{border-color:rgba(56,189,248,.55);color:#bfe6ff;background:rgba(56,189,248,.08)}
/* 主控行的急停是软件停机（真急停是硬线蘑菇头），用描边红区别于顶栏实心红，避免两个"真急停" */
.btn.big.danger-soft{background:rgba(239,68,68,.1);border:1px solid rgba(248,113,113,.55);color:#fca5a5;
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;line-height:1.1}
.btn.big.danger-soft small{font-size:10px;font-weight:400;color:#f0a3a3;letter-spacing:0}
.btn.big.danger-soft:active{background:rgba(239,68,68,.22)}
/* 六态：排残单独配色，停机不脉动（脉动=在动，停机还在动是误读） */
.run-state.state-purge{background:rgba(167,139,250,.12);color:#c4b5fd;border-color:rgba(167,139,250,.34)}
.run-state.state-off .dot{animation:none;background:#64748b;box-shadow:none}
.run-state.state-fault .dot{animation:none}
/* 报警条：未确认的闪烁 + 加一枚"待确认"标记 */
.alarm-strip.unacked .unack{font-size:11px;padding:1px 7px;border-radius:20px;background:rgba(248,113,113,.18);
  border:1px solid rgba(248,113,113,.45);color:#fecaca;animation:unack 1.1s ease-in-out infinite}
@keyframes unack{0%,100%{opacity:1}50%{opacity:.4}}
.alarm-strip.lv-3{background:rgba(248,113,113,.14);color:#ffd9d9;border-color:rgba(248,113,113,.42)}
/* 臭氧条：危险/正常两种底色；门禁未解除用暗红 */
.oz-strip.danger{background:rgba(248,113,113,.1);border-color:rgba(248,113,113,.35);color:#ffd9d9}
.oz-strip.ok{background:rgba(52,211,153,.08);border-color:rgba(52,211,153,.3);color:#c9f7e4}
/* 页脚数据不新鲜 */
.statusbar .stale{color:#fbbf24}

/* 长按急停：触摸设备上禁止页面滚动/缩放抢手势（wb r2 P0-3） */
.estop, .btn[data-estop] { touch-action: none; -webkit-user-select: none; user-select: none; -webkit-touch-callout: none; }

/* 启动拒因：紧贴按钮行上方，单独一行，不和长说明混排（Claude r2 P1-6） */
.block-reason{margin:0 0 8px;padding:8px 12px;border-radius:8px;background:rgba(248,113,113,.08);border:1px solid rgba(248,113,113,.3);color:#fca5a5;font-size:13px}
.mode small,.ozone small{display:block;font-size:11px;font-weight:400;opacity:.85;line-height:1.2}
)ahuhmi";
static const uint32_t HMI_STYLE_CSS_LEN = sizeof(HMI_STYLE_CSS) - 1;

/* js/data.js · 36263 B */
static const char HMI_DATA_JS[] PROGMEM = R"ahuhmi(/* 数据层：模拟点位 + 采集趋势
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
)ahuhmi";
static const uint32_t HMI_DATA_JS_LEN = sizeof(HMI_DATA_JS) - 1;

/* js/config.js · 55328 B */
static const char HMI_CONFIG_JS[] PROGMEM = R"ahuhmi(/* 组态层：机型与冷热源可选，选定后自动算出点位增量、联锁增删、通讯对接与施工步骤
   设计原则：任何选项都不能"选了就完"，必须同时给出 ①怎么接线 ②用什么协议 ③失去什么保护 */

const CONFIG_SCHEMA = [
  {
    key: 'coldSource', name: '冷源', hint: '决定除湿能力与冷源联锁',
    options: [
      {
        id: 'central_chw', label: '集中冷冻水 7/12 ℃', default: true,
        points: { AI: 3, AO: 0, DI: 1, DO: 0 },
        pointList: ['TT-201 冷冻水供水温度 AI', 'TT-202 冷冻水回水温度 AI', 'FS-201 冷冻水流开关 DI（点表 DI-04 的 FS-101 是加湿器故障，已拆开）', 'PS-101 供回水压差 AI'],
        signal: '水侧：TV-101 电动二通阀 0~10 V 或 4~20 mA；水流开关干接点；供回水温度 Pt1000 或 4~20 mA',
        wire: '阀门执行器就近取 24 V；温度传感器用三线制 Pt1000 进 AI；水流开关接 DI 公共端',
        interlock: { on: ['L-31 冷源不可用禁表冷', 'L-34 冷机全停禁除湿', 'L-37 冬季禁表冷'], off: [] },
        comm: '冷机群控通常在冷站，本机组只读冷冻水供回参数；如需知道冷机台数，走冷站 RS485 或干接点',
        risk: '本机组冷冻水按不共用设计（现场已确认），不必按共用回路算流量余量；仍需 FS-201 与 TT-202 判冷源可用，冷机状态走通讯 + 1 个总故障干接点兜底',
        step: ['确认冷冻水供回管径与流量 ≥ 设计值', '装 FS-201 于回水管，流向箭头不得反', '整定 TV-101 行程 0~100 % 对应 0~10 V', '冷源投用后测供回水温差，应 4~5 ℃']
      },
      {
        id: 'module_chiller', label: '风冷模块机（自带冷源）',
        points: { AI: 2, AO: 0, DI: 5, DO: 2 },
        pointList: ['TT-201/202 供回水温度 AI×2', 'FS-201 冷冻水流开关 DI（点表 DI-04 的 FS-101 是加湿器故障，已拆开）', 'CH-01~03 运行/故障 DI×4（干接点）', '冷冻水泵 DO×2（启停）'],
        signal: '机组侧：模块机群控面板干接点输出（运行/故障/远程允许）；水泵接触器 DO',
        wire: '每台模块机取 2 个干接点（运行、故障）进 DI；水泵启停用 DO 驱动中间继电器，不得直驱接触器线圈',
        interlock: { on: ['L-31 冷源不可用禁表冷', 'L-34 冷机全停禁除湿', 'L-37 冬季禁表冷'], off: [] },
        comm: '模块机自带 Modbus RTU（9600 8N1）可读运行台数、故障码；无通讯时用干接点降级',
        risk: '模块机与水系统同体，必须先开水泵再开压缩机，顺序错了会冻板换',
        step: ['确认模块机联锁端口定义（多数为无源干接点）', '水泵与压缩机启停顺序：泵先 30 s', '设定出水 7 ℃、回差 2 ℃', '冬季放水或加防冻液']
      },
      {
        id: 'dx', label: '直膨 DX（氟系统）',
        points: { AI: 3, AO: 1, DI: 2, DO: 1 },
        pointList: ['TT-201 蒸发器出风温度 AI', 'LP-101 低压压力 AI', 'HP-101 高压压力 AI', 'DX 能力需求 AO', '压缩机运行/故障 DI×2', '四通阀 DO'],
        signal: 'DX 控制器自带上位接口：能力需求 0~10 V 给定；状态经 RS485（Modbus）或干接点回读',
        wire: '取消水阀 TV-101，改由 DX 控制器驱动电子膨胀阀；本机只给 0~10 V 能力需求、收运行与故障',
        interlock: { on: ['L-31 冷源不可用禁表冷（改判压缩机故障）', 'R-11 蒸发器防冻（出风 <2 ℃ 停压缩机）'], off: ['L-34 冷机全停禁除湿（无冷机）'] },
        comm: '必须拿到 DX 厂家寄存器表；无表则只能用干接点，功能降级为"只能启停、看不到能力"',
        risk: '直膨除湿深冷能力强，但低风量易结霜，必须加防结霜逻辑（出风 <2 ℃ 或运行 40 min 强制融霜）',
        step: ['向厂家索取 Modbus 寄存器表与故障码表', '确认能力需求信号类型（0~10 V / 4~20 mA）', '设定最小风量保护，禁止低于额定 60 %', '试运行观察结霜与融霜周期']
      },
      {
        id: 'hp', label: '热泵单供（冷热同源）',
        points: { AI: 2, AO: 0, DI: 3, DO: 2 },
        pointList: ['TT-201/202 水温 AI×2', 'HP-01 运行/故障 DI×2', '四通阀模式反馈 DI', '模式切换 DO', '循环泵 DO'],
        signal: '热泵机组模式（制冷/制热）由 DO 给定 + DI 回读；水温 4~20 mA',
        wire: '四通阀不得由本机直接驱动，只给"模式请求"干接点给热泵控制器，由其内部切换并回读',
        interlock: { on: ['L-35 热泵同机双模互斥', 'L-38 源侧模式互斥（当日锁定 + 3 min 保护）', 'L-31 冷源不可用禁表冷', 'L-32 热源不足禁加热'], off: [] },
        comm: '热泵机组多为自有控制器，建议 RS485 读模式、水温、故障；至少要有模式反馈干接点',
        risk: '同一时刻既制冷又制热会烧压缩机；切换必须 ≥3 min 保护，且必须先停压缩机再切四通阀',
        step: ['确认热泵是否支持外部模式给定（多数只支持线控器）', '模式切换延时 ≥3 min 写进程序', '冬夏切换前排空/切换水路', '记录切换次数，超限报警']
      }
    ]
  },
  {
    key: 'heatSource', name: '热源', hint: '决定加热方式与热源联锁',
    options: [
      {
        id: 'district_hw', label: '市政供热 60/50 ℃', default: true,
        points: { AI: 2, AO: 0, DI: 1, DO: 0 },
        pointList: ['TT-203 热水供水温度 AI', 'TT-204 热水回水温度 AI', 'HS-101 供热季允许干接点 DI'],
        signal: 'TV-102 电动二通阀 0~10 V；供回水温度 4~20 mA',
        wire: '热水阀口径按 60/50 ℃、流量校核；阀前装 Y 型过滤器与压力表',
        interlock: { on: ['L-32 热源不足禁加热', 'L-06 防冻（不停热水阀）'], off: [] },
        comm: '市政热网一般不开放通讯，只能靠水温与压力判断可用性',
        risk: '热网停供时阀全开也无热量，必须靠 TT-203 判"热源不足"并报警，不能只靠阀位判断',
        step: ['确认供热季起止时间（写进季节表）', '供热前冲洗管路', '整定 TV-102 行程', '记录供热温度波动范围']
      },
      {
        id: 'boiler', label: '自建锅炉（热水）',
        points: { AI: 3, AO: 0, DI: 3, DO: 1 }, 
        pointList: ['TT-203/204 供回水 AI×2', 'TT-208 锅炉出水 AI', '锅炉运行/故障/缺水 DI×3', '锅炉启停 DO'],
        signal: '锅炉控制器干接点（运行、故障、缺水保护）；出水温度 4~20 mA',
        wire: '锅炉属压力容器，启停信号必须经锅炉自带控制器，不得绕过其安全链',
        interlock: { on: ['L-32 热源不足禁加热', 'L-06 防冻', 'R-12 锅炉缺水禁加热'], off: [] },
        comm: '多数锅炉只提供干接点；有 RS485 时读出水温度与故障码',
        risk: '锅炉缺水保护是法定安全链，本机只能读不能改；锅炉故障时加热阀必须立即关',
        step: ['确认锅炉容量能否覆盖 64.5 kW 再热 + 加热盘管', '接缺水与超压保护干接点', '设定出水 60 ℃ 上限', '年检记录归档']
      },
      {
        id: 'steam_hx', label: '蒸汽换热（汽-水）',
        points: { AI: 3, AO: 1, DI: 2, DO: 1 },
        pointList: ['PT-202 蒸汽压力 AI', 'TT-203/204 二次侧供回水 AI×2', '疏水器温度 DI', '换热器循环泵 DO'],
        signal: '一次侧蒸汽调节阀 0~10 V；二次侧供回水温度 4~20 mA；蒸汽压力 4~20 mA',
        wire: '蒸汽管道必须保温、设疏水与安全阀；调节阀选蒸汽专用（不得用普通水阀）',
        interlock: { on: ['L-32 热源不足禁加热', 'R-13 蒸汽压力过高关阀'], off: [] },
        comm: '一般无通讯，靠压力与温度判断',
        risk: '汽水换热有滞后（2~5 min），PID 必须加长积分时间，否则会超调',
        step: ['确认蒸汽压力与温度', '二次侧加循环泵保证流速', '整定蒸汽阀行程', '试运行观察二次侧温度滞后']
      },
      {
        id: 'electric', label: '电加热（无热水）',
        points: { AI: 1, AO: 0, DI: 2, DO: 3 },
        pointList: ['TT-203 送风加热后温度 AI', 'TS-201 再热超温保护开关 DI', 'VFD-101-FB 风机运行反馈 DI', 'KM-201~203 电加热 DO×3'],
        signal: '分级接触器 DO（3 级 × 容量）；超温保护双金属开关 DI 硬串接触器回路',
        wire: '电加热必须与风机联锁（风机停则断加热），且超温开关直接串在接触器线圈回路，不经 PLC',
        interlock: { on: ['R-14 无风禁加热', 'R-15 超温断加热'], off: ['L-32 热源不足禁加热（无热源）'] },
        comm: '无通讯；纯硬接线安全链',
        risk: '电加热是火灾风险最高的部件，硬联锁不可省；容量大时需单独配电与电流监测',
        step: ['核算配电容量与电缆截面', '超温保护硬串线圈', '分级投切延时 ≥5 s 防冲击', '测三相电流平衡']
      }
    ]
  },
  {
    key: 'humidifier', name: '加湿方式', hint: '决定加湿点位与水质要求',
    options: [
      {
        id: 'clean_steam', label: '纯蒸汽（洁净蒸汽）', default: true,
        points: { AI: 1, AO: 1, DI: 0, DO: 0 },
        pointList: ['SG-101 蒸汽压力 AI（AI-18）', 'HV-101 蒸汽阀 AO', 'YV-101 加湿器电动阀'],
        signal: '蒸汽调节阀 0~10 V；蒸汽压力 4~20 mA',
        wire: '蒸汽管必须不锈钢、保温、加过滤器与疏水；喷管插入深度按风管尺寸定',
        interlock: { on: ['L-36 蒸汽压力不足禁加湿'], off: [] },
        comm: '无通讯需求；压力变送器 4~20 mA 直进 AI',
        risk: '蒸汽带水会打湿滤袋并滋生细菌；压力低于 0.2 MPa 必须停加湿',
        step: ['确认蒸汽品质（无添加剂、电导率合格）', '装疏水阀与过滤器', '喷管前后各留 1.5 m 直管段', '调试时观察是否有白雾带水']
      },
      {
        id: 'electrode', label: '电极式加湿器',
        points: { AI: 1, AO: 1, DI: 2, DO: 0 },
        pointList: ['加湿罐电流 AI（或水位）', '加湿器运行/故障 DI×2', '加湿量给定 AO 0~10 V'],
        signal: '加湿量给定 0~10 V；运行与故障干接点回读',
        wire: '需进水管、排水管、供电；水质硬度高时必须加软水',
        interlock: { on: ['R-16 加湿器故障禁加湿'], off: ['L-36（无蒸汽压力）'] },
        comm: '部分机型 RS485 可读加湿量与报警；无通讯则只读干接点',
        risk: '结垢后加湿量衰减，需按运行小时提醒清洗；干烧会烧罐',
        step: ['确认进水水质（硬度 <200 mg/L）', '装软水器', '设定排污周期', '首次运行观察加湿量与电流']
      },
      {
        id: 'wetfilm', label: '湿膜（等焓加湿）',
        points: { AI: 1, AO: 0, DI: 2, DO: 2 },
        pointList: ['湿膜后湿度 AI', '水位开关 DI', '水泵故障 DI', '循环泵 DO', '补水阀 DO'],
        signal: '水泵与补水阀 DO；水位与故障 DI',
        wire: '需补水、溢流、排水三路管；湿膜段需防带水挡板',
        interlock: { on: ['R-17 无水禁开泵'], off: ['L-36'] },
        comm: '无通讯；纯开关量',
        risk: '湿膜是微生物滋生高风险点，必须定期消毒更换；冬季有冻结风险',
        step: ['确认水质与补水压力', '设定换膜周期 6~12 月', '加紫外线或定期消毒', '冬季排空防冻']
      },
      {
        id: 'none', label: '不加湿',
        points: { AI: 0, AO: -1, DI: 0, DO: 0 },
        pointList: ['取消 HV-101 加湿阀 AO'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-03 加热禁加湿', 'L-04 风机停禁加湿', 'L-05 除湿禁加湿', 'L-06 加湿阀最小开度', 'L-36'] },
        comm: '无',
        risk: '冬季送风湿度会低于 30 %RH，若有工艺湿度要求则不满足',
        step: ['确认工艺是否允许低湿', '在验收单上写明无加湿']
      }
    ]
  },
  {
    key: 'reheat', name: '再热方式', hint: '除湿后控温的关键',
    options: [
      {
        id: 'electric', label: '电再热 64.5 kW（3 级）', default: true,
        points: { AI: 1, AO: 0, DI: 0, DO: 3 },
        pointList: ['SPT-101 盘管后温度 AI（AI-12，再热后温度同点）', 'KM-103~105 再热分级 DO×3'],
        signal: '分级接触器 DO；超温开关现场温控器硬串接触器线圈',
        wire: '同上电加热要求：无风禁加热、超温硬串、分级延时',
        interlock: { on: ['L-33 再热与除湿绑定', 'R-14 无风禁加热', 'R-15 超温断加热'], off: [] },
        comm: '无',
        risk: '1:1 能耗，夏季长开电费高（年 10 万级）',
        step: ['核算配电', '分级延时 5 s', '与除湿工况联动', '计量电量']
      },
      {
        id: 'hp_cond', label: '热泵冷凝热回收（现场已否决）',
        points: { AI: 2, AO: 1, DI: 1, DO: 0 },
        pointList: ['（未实施）冷凝侧供水温度 AI', '（未实施）再热后温度 AI', 'TV-104 三通阀 AO', '板换水流开关 DI'],
        signal: '三通阀 0~10 V 调节再热量；冷凝侧水温 4~20 mA',
        wire: '加热泵冷凝侧板换 + 三通阀，与冷冻水系统并联；两路水必须各自装止回阀',
        interlock: { on: ['L-33 再热与除湿绑定', 'R-18 冷凝热不足切电再热'], off: [] },
        comm: '需读热泵冷凝侧水温（4~20 mA 或 RS485）',
        risk: '热泵停机时冷凝热立刻消失，必须能 10 s 内切到电再热，否则送风温度掉',
        step: ['核算板换面积（64.5 kW / Δt 5 ℃）', '三通阀与电再热做无扰切换', '实测冷凝水温是否 ≥45 ℃', '记录年节电量']
      },
      {
        id: 'none', label: '不再热（只除湿不加温）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-33 再热与除湿绑定'] },
        comm: '无',
        risk: '表冷把送风压到 12.8 ℃ 后没有热源拉回 20 ℃，除湿一开房间温度就往下掉，只适合无温度要求的工艺间',
        step: ['确认工艺允许送风 12.8 ℃ 直送', '在验收单写明放弃温度控制', '湿度达标后靠停机自然回升']
      },
      {
        id: 'hotwater', label: '热水再热',
        points: { AI: 2, AO: 1, DI: 0, DO: 0 },
        pointList: ['TT-207 再热后温度 AI', 'TV-103 再热阀 AO', 'TT-209 热水回水温度 AI'],
        signal: '三通或二通阀 0~10 V',
        wire: '从热水干管接支路，装过滤器与平衡阀',
        interlock: { on: ['L-33 再热与除湿绑定', 'L-32 热源不足禁加热'], off: [] },
        comm: '无',
        risk: '夏季市政停供时不可用，只能作为冬季或过渡季方案',
        step: ['确认夏季是否有热水', '核算再热盘管排数', '与表冷做水路分隔', '测再热量']
      }
    ]
  },
  {
    key: 'dehum', name: '除湿方式', hint: '决定冷量结构与控制逻辑',
    options: [
      {
        id: 'coldcoil', label: '表冷除湿（冷水深冷）', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['HT-102 回风含湿量（温湿度换算）AI'],
        signal: '靠回风温湿度计算含湿量，无额外硬件',
        wire: '回风温湿度传感器装在回风管中心，避开管壁与死角',
        interlock: { on: ['L-02 除湿工况解除冷热互斥', 'L-31 冷源不可用禁除湿'], off: [] },
        comm: '无',
        risk: '冷水温度必须 ≤7 ℃ 才能把露点压到 9.3 ℃；水温高于 9 ℃ 时除湿能力锐减',
        step: ['确认冷冻水 7 ℃ 稳定供应', '表冷排数 ≥6 排', '装挡水板防带水', '实测除湿量 101 kg/h']
      },
      {
        id: 'desiccant', label: '转轮除湿',
        points: { AI: 3, AO: 1, DI: 2, DO: 3 },
        pointList: ['再生温度 AI×2', '转轮前后压差 AI', '转轮电机 DO', '再生加热 DO', '再生风机 DO', '转轮故障 DI'],
        signal: '转轮控制器干接点 + 再生温度 4~20 mA',
        wire: '需再生加热电源（电或蒸汽）、再生排风管；转轮段前后需检修空间',
        interlock: { on: ['R-19 转轮停转禁投再生', 'R-20 再生超温禁加热'], off: ['L-02（不再需要冷热同开）'] },
        comm: '多为厂家专用控制器，建议要 RS485',
        risk: '转轮能耗高（再生加热通常 30~60 kW），且需再生排风，洁净区需评估交叉污染',
        step: ['确认再生热源', '核算再生排风走向', '设定转轮转速与再生温度', '实测送风露点']
      },
      {
        id: 'none', label: '不除湿',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-02 除湿解除互斥', 'L-31 冷源不可用禁除湿', 'L-33 再热与除湿绑定', 'L-34 冷机全停禁除湿'] },
        comm: '无',
        risk: '潮湿地区夏季湿度必然超限；仅适用于干燥地区或工艺无湿度要求',
        step: ['确认当地夏季室外含湿量', '在验收单上写明无除湿']
      }
    ]
  },
  {
    key: 'vfdMode', name: '送风机控制', hint: '定频还是变频，决定 E-305 是否成立',
    options: [
      {
        id: 'fixed', label: '定频 43 Hz', default: true,
        points: { AI: 1, AO: 0, DI: 2, DO: 1 },
        pointList: ['VFD-101-FB 风机运行反馈 DI', 'VFD-101-FAULT 风机故障 DI', 'KM-101 启停 DO', 'CT-101 风机电流 AI'],
        signal: '接触器 DO；运行反馈与故障干接点',
        wire: '接触器 + 热继电器；反馈取接触器辅助触点',
        interlock: { on: ['L-09 风机故障联锁', 'L-04 风机停禁加湿', 'L-14 定频与提频一致性'], off: ['X-02 变频压差调节'] },
        comm: '无',
        risk: '定频无法补偿过滤器阻力上升，风量会随阻力下降；换气次数不足时只能报警不能提频',
        step: ['实测风量 18000 m³/h', '设定热继整定值', '记录过滤器阻力增长曲线']
      },
      {
        id: 'vfd_dp', label: '变频（压差控制）',
        points: { AI: 1, AO: 1, DI: 4, DO: 0 },
        pointList: ['PDT-102 送风静压 AI', 'CT-101 风机电流 AI', '变频器运行/故障/远程 DI×3', '变频器给定 AO 或 RS485'],
        signal: '给定 0~10 V 或 Modbus RTU（优先 RS485，可读电流与故障码）',
        wire: '变频器与电机间加屏蔽电缆，屏蔽层单端接地；DI 取变频器继电器输出',
        interlock: { on: ['X-02 变频压差调节', 'L-13 换气不足提频', 'L-09 风机故障'], off: ['L-14 定频约束'] },
        comm: 'Modbus RTU 9600 8N1，从站地址 1，读频率/电流/故障码，写频率给定',
        risk: '变频器低频运行（<25 Hz）时风量不足，需设最低频率保护；PID 与压差回路易互抢',
        step: ['设最低 25 Hz / 最高 50 Hz', '整定压差 PID', '确认变频器 EMC 安装', '实测各频率点风量']
      },
      {
        id: 'vfd_flow', label: '变频（定风量）',
        points: { AI: 2, AO: 1, DI: 3, DO: 0 },
        pointList: ['风量计 AI', 'CT-101 风机电流 AI', '静压 AI', '变频器运行/故障/远程 DI×3', '给定 AO'],
        signal: '风量计 4~20 mA；变频给定 0~10 V 或 RS485',
        wire: '风量计装在直管段，前后直管 ≥5D / 3D',
        interlock: { on: ['X-02 定风量调节', 'L-13 换气不足提频'], off: ['L-14'] },
        comm: 'Modbus RTU 读频率与风量',
        risk: '风量计易积尘漂移，需定期校准；定风量对压差波动无补偿',
        step: ['风量计标定', '设定风量目标 18000', '整定 PID', '季度校准']
      }
    ]
  },
  {
    key: 'chillerComm', name: '冷机通讯', hint: '能不能读到冷机状态，直接决定 L-34 是否可用',
    options: [
      {
        id: 'modbus_rtu', label: 'Modbus RTU（RS485）', default: true,
        points: { AI: 0, AO: 0, DI: 1, DO: 0 },
        pointList: ['CF-101 冷机总故障干接点 DI（§14.4：安全联锁不得只靠通讯，必须留硬接点兜底）'],
        signal: 'RS485 两线（A/B）+ 屏蔽地；9600 8N1，从站地址 1~3',
        wire: '手拉手拓扑，末端 120 Ω 终端电阻；屏蔽层单端接地；与动力线分开走线 ≥200 mm',
        interlock: { on: ['L-34 冷机全停禁除湿'], off: [] },
        comm: '读：运行状态、故障码、出水温度、负载率；写：远程启停（谨慎，多数只读）',
        risk: '寄存器表必须向厂家索取，猜地址会读到错数据；通讯中断要能降级到干接点',
        step: ['索取寄存器表与故障码表', '确认从站地址与波特率', '接终端电阻', '连续 24 h 抄读验证无丢包']
      },
      {
        id: 'bacnet', label: 'BACnet MS/TP',
        points: { AI: 0, AO: 0, DI: 1, DO: 0 },
        pointList: ['总故障干接点 DI（兜底）'],
        signal: 'RS485，38400 8N1，Device Instance 与 MAC 需分配',
        wire: '与 Modbus 相同的总线要求，末端电阻 120 Ω',
        interlock: { on: ['L-34 冷机全停禁除湿'], off: [] },
        comm: '读 AI/BI/AV 对象；需对方提供对象列表（Object List）',
        risk: 'BACnet 对象命名各厂不同，必须先做点表映射表',
        step: ['索取对象列表', '分配 Device Instance', '用 BACnet 扫描工具验证', '映射到本机点位']
      },
      {
        id: 'drycontact', label: '仅干接点',
        points: { AI: 0, AO: 0, DI: 6, DO: 0 },
        pointList: ['CH-01~03 运行 DI×3', 'CH-01~03 故障 DI×3'],
        signal: '每台 2 个无源干接点',
        wire: '共用 DI 公共端，注意不同冷机可能共地，需加中间继电器隔离',
        interlock: { on: ['L-34 冷机全停禁除湿（按台数判断）'], off: [] },
        comm: '无通讯，只能知道"在不在运行、有没有故障"',
        risk: '读不到水温与负载率，无法判断冷量是否足够，只能靠冷冻水回水温度间接判断',
        step: ['确认干接点类型（有源/无源）', '加继电器隔离', '验证信号极性', '做断线检测']
      },
      {
        id: 'none', label: '无任何反馈',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-34 冷机全停禁除湿'] },
        comm: '无',
        risk: '不知道冷机开没开，冷源不可用只能靠水温与水流间接判断，误判风险高',
        step: ['至少在冷冻水回水管加温度与水流开关', '在验收单上写明无冷机反馈']
      }
    ]
  },
  {
    key: 'bms', name: '上位通讯', hint: '要不要接 BMS，决定写保护与归档',
    options: [
      {
        id: 'modbus_tcp', label: 'Modbus TCP（以太网）', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['不占 I/O'],
        signal: 'RJ45，端口 502，从站地址 1',
        wire: '超五类以上屏蔽网线，与动力线分开；固定 IP',
        interlock: { on: ['X-04 通讯中断保持本地运行'], off: [] },
        comm: 'HR-90400~90403 角色寄存器区；写操作白名单；心跳 60 s 无变化判中断',
        risk: '开放写权限等于把安全交给网络；必须限定可写寄存器，角色区二次校验',
        step: ['分配固定 IP 与网段', '导出寄存器映射表给 BMS', '配置写白名单', '做断网测试']
      },
      {
        id: 'bacnet_ip', label: 'BACnet IP',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['不占 I/O'],
        signal: 'UDP 47808，Device Instance 分配',
        wire: '同以太网要求',
        interlock: { on: ['X-04 通讯中断保持本地运行'], off: [] },
        comm: '对象映射表；写点用 Priority Array，注意优先级冲突',
        risk: 'BACnet 写优先级若被占用，本地改参数会"改不动"，需在文档写明',
        step: ['分配 Device Instance', '提交对象列表', '约定写优先级', '联调']
      },
      {
        id: 'none', label: '不上位（单机运行）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['X-04'] },
        comm: '无',
        risk: '无归档、无远程监视；故障只能现场看屏，§9 不得宣称"已记入日志"',
        step: ['确认现场有人值守', '本机日志存 Flash', '定期导出']
      }
    ]
  },
  {
    key: 'access', name: '门禁联锁', hint: '消毒期间锁门靠什么实现',
    options: [
      {
        id: 'drycontact', label: '干接点（锁门 + 状态回读）', default: true,
        points: { AI: 0, AO: 0, DI: 1, DO: 1 },
        pointList: ['ACS-101-LK 门禁锁定状态 DI', 'ACS-101-CMD 锁门指令 DO'],
        signal: '无源干接点，双向',
        wire: '与门禁控制器对接，注意共地与隔离；锁门指令应失败可检测',
        interlock: { on: ['L-16 消毒密闭（门禁锁定）'], off: [] },
        comm: '无协议，纯硬接线；也可走门禁系统 RS485 读刷卡记录',
        risk: '只知道锁没锁，不知道门是否被强行打开；建议加门磁 DI',
        step: ['确认门禁控制器输入类型', '加隔离继电器', '做锁门失败报警', '演练强行开门']
      },
      {
        id: 'none', label: '不联锁（挂牌管理）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-16 门禁部分'] },
        comm: '无',
        risk: '消毒期间靠人工挂牌，一旦有人误入就是中毒事故；不建议',
        step: ['制定挂牌上锁制度', '消毒前清场确认签字', '验收单写明风险']
      }
    ]
  },
  {
    key: 'filterDP', name: '过滤器压差', hint: '模拟量能看趋势，开关量只能报警',
    options: [
      {
        id: 'analog', label: '模拟量（可看趋势）', default: true,
        points: { AI: 3, AO: 0, DI: 0, DO: 0 },
        pointList: ['DPT-101/102/103 初效/中效/高效 压差 AI×3'],
        signal: '4~20 mA 或 0~10 V 差压变送器',
        wire: '取压口在滤器前后，导压管不得积水；高效用大量程微压差',
        interlock: { on: ['过滤器堵塞报警（初/中/高效按 §6 编码，不得与送风湿度 E-303 混用）'], off: [] },
        comm: '无',
        risk: '导压管堵塞会读数失真，需定期吹扫',
        step: ['选量程（初效 0~300 Pa / 高效 0~600 Pa）', '导压管加三通吹扫', '设定报警阈值', '记录更换周期']
      },
      {
        id: 'switch', label: '压差开关（只报警）',
        points: { AI: 0, AO: 0, DI: 3, DO: 0 },
        pointList: ['初效/中效/高效 压差开关 DI×3'],
        signal: '无源干接点，动作值可调',
        wire: '整定值按终阻力 1.5 倍设置',
        interlock: { on: ['过滤器堵塞报警（压差开关定值，编码同上）'], off: [] },
        comm: '无',
        risk: '看不到趋势，无法预测更换时间；开关漂移不易发现',
        step: ['整定动作点', '贴标签写明整定值', '季度手动测试']
      }
    ]
  },
  {
    key: 'ozone', name: '臭氧消毒', hint: '没有臭氧就不要显示消毒模式',
    options: [
      {
        id: 'yes', label: '有（发生器 + 双测点）', default: true,
        points: { AI: 1, AO: 0, DI: 2, DO: 1 },
        pointList: ['OZ-101 浓度 AI（AI-13）', 'OZ-102 冗余开关 DI（DI-08）', 'KM-102 发生器启停 DO（DO-07）'],
        signal: '浓度 4~20 mA；发生器启停 DO',
        wire: '臭氧管必须耐臭氧材料（PTFE/316L），电气与风管分离',
        interlock: { on: ['L-15 消毒前置停机', 'L-16 密闭联锁', 'L-17 消毒禁切', 'L-18 排残', 'L-19 排残禁切', 'L-20 放行判据', 'L-21 测点失效'], off: [] },
        comm: '无',
        risk: '臭氧有毒，测点失效必须按"未达标"处理，不得放行',
        step: ['确认发生器产量与房间体积匹配', '装双测点', '做密闭性试验', '演练排残']
      },
      {
        id: 'no', label: '无',
        points: { AI: -1, AO: 0, DI: -2, DO: -1 },
        pointList: ['删除 OZ-101/102/103 与 KM-102'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-15~L-21 全部消毒类联锁'] },
        comm: '无',
        risk: '没有任何消毒手段，洁净区需靠其它方式（如甲醛/过氧化氢）验证',
        step: ['确认洁净区消毒方案由谁负责', '界面隐藏消毒入口']
      }
    ]
  },
  {
    key: 'roles', name: '权限层级', hint: '三级还是两级，决定谁能改参数', hot: true,   /* 不改 I/O、不改安全联锁集合，可在运行中调整（需管理员） */
    options: [
      {
        id: 'three', label: '三级（操作 / 工程师 / 管理员）', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['不占 I/O；HR-90400~90403 角色区'],
        signal: '本机登录 + 上位角色区二次校验',
        wire: '无',
        interlock: { on: ['L-28 角色校验', 'L-29 操作留痕'], off: [] },
        comm: '上位写参数时校验角色寄存器，越权返回错误码',
        risk: '本机若无登录，任何人打开屏都是工程师，等于没权限',
        step: ['定义三级权限矩阵', '实现登录与超时退出', '上位二次校验', '审计日志']
      },
      {
        id: 'two', label: '两级（操作 / 管理员）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['不占 I/O'],
        signal: '本机登录',
        wire: '无',
        interlock: { on: ['L-28 角色校验'], off: ['L-29 分级审批'] },
        comm: '同上',
        risk: '两级制下工程师与管理员合并，参数误改风险上升',
        step: ['定义两级权限矩阵', '关键参数加二次确认', '审计日志']
      }
    ]
  }
  ,
  {
    key: 'freezeProtect', name: '防冻方式', hint: '决定盘管冻裂保护（C-13）',
    options: [
      {
        id: 'hw_pump', label: '热水盘管循环泵 + 防冻开关', default: true,
        points: { AI: 1, AO: 0, DI: 1, DO: 1 },
        pointList: ['SPT-101 盘管表面温度 AI', 'FRZ-101 防冻开关 DI（常闭）', 'PMP-101 循环泵 DO'],
        signal: 'SPT-101 Pt1000 贴盘管最冷点；FRZ-101 毛细管式常闭接点；循环泵 220 V 经中间继电器',
        wire: 'FRZ-101 必须直断循环泵与热水阀回路，不得只进 MCU；SPT-101 与 PID 回路分开走线',
        interlock: { on: ['L-07 防冻优先（不停热水阀）', 'L-08 防冻优先于风机故障'], off: [] },
        comm: '无（安全链全硬接线）',
        risk: '防冻开关位置贴错（贴在回水侧或阀门后）会导致测不到最冷点，必须贴盘管迎风面最下端',
        step: ['盘管最冷点贴 SPT-101', 'FRZ-101 串入循环泵与 TV-102 回路', '注入 1.9 ℃ 验证不停热水阀', '冬季停机保持循环泵间断运行']
      },
      {
        id: 'heat_trace', label: '电伴热 + 防冻开关',
        points: { AI: 1, AO: 0, DI: 1, DO: 1 },
        pointList: ['SPT-101 盘管表面温度 AI', 'FRZ-101 防冻开关 DI', 'EH-101 电伴热 DO'],
        signal: '伴热 220 V 经接触器；伴热回路需独立断路器与漏电保护',
        wire: '伴热带缠绕盘管下端与集管，感温包外置；DO 控制接触器线圈',
        interlock: { on: ['L-07 防冻优先（投伴热）'], off: [] },
        comm: '可读伴热电流判断是否断线（建议加 1 路 AI）',
        risk: '伴热带局部过热会烤坏保温层，必须配温控器双重保护，不能只靠 MCU 通断',
        step: ['伴热带按盘管长度选功率', '装独立温控器与漏电保护', '测伴热电流', '冬季前试投一次']
      },
      {
        id: 'glycol', label: '乙二醇溶液（无泵）',
        points: { AI: 1, AO: 0, DI: 1, DO: 0 },
        pointList: ['SPT-101 盘管表面温度 AI', 'FRZ-101 防冻开关 DI'],
        signal: '同水系统，介质换为 30 % 乙二醇',
        wire: '浓度需现场用折光仪确认，管道与泵选型按乙二醇修正',
        interlock: { on: ['L-07 防冻（温度判据降级为报警）'], off: [] },
        comm: '无',
        risk: '乙二醇浓度不足仍会冻；浓度过高换热能力下降 10~15 %，冷量需重新校核',
        step: ['按当地极端温度定浓度', '换泵与密封件', '折光仪测浓度并记录', '每年入冬前复测']
      },
      {
        id: 'none', label: '无防冻（停机放水）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无',
        wire: '无',
        interlock: { on: [], off: ['L-07 防冻', 'L-08 防冻优先'] },
        comm: '无',
        risk: '盘管冻裂单次损失 3~5 万元并可能淹机房；必须写入停机放水程序并由使用方签字承担',
        step: ['写明冬季停机放水责任人', '放水点加球阀并做标识', '验收单注明无防冻保护']
      }
    ]
  },
  {
    key: 'heatRecovery', name: '排风热回收', hint: '影响新风/排风阀、阻力与交叉污染（C-14）',
    options: [
      {
        id: 'none', label: '无热回收', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无'],
        signal: '无', wire: '无',
        interlock: { on: [], off: [] },
        comm: '无',
        risk: '冬季新风加热负荷全部由热源承担，运行费偏高',
        step: ['新风管保温到位', '核算冬季加热量']
      },
      {
        id: 'plate', label: '板式显热回收',
        points: { AI: 2, AO: 0, DI: 1, DO: 1 },
        pointList: ['TT-301 新风出口温度 AI', 'TT-302 排风出口温度 AI', 'PDT-301 交叉污染压差 DI（压差开关）', 'FV-301 旁通阀 DO'],
        signal: '温度 Pt1000；压差开关常开；旁通阀 24 V 开关型',
        wire: '旁通阀与新风阀联动；压差开关接 DI 做交叉污染报警',
        interlock: { on: ['R-21 交叉污染压差失守关闭热回收'], off: [] },
        comm: '无',
        risk: '板式换热芯串风，洁净区与排风之间只要有压差逆转就会污染，必须配旁通与压差报警',
        step: ['核对新风与排风压差方向', '装旁通阀', '压差开关整定', '消毒时旁通全开']
      },
      {
        id: 'wheel', label: '转轮全热回收',
        points: { AI: 2, AO: 0, DI: 2, DO: 2 },
        pointList: ['TT-301 新风出口温度 AI', 'TT-302 排风出口温度 AI', 'HR-301 转轮运行反馈 DI', 'HR-301-FAULT 转轮故障 DI', 'HR-301 转轮电机 DO', 'FV-301 旁通阀 DO'],
        signal: '转轮变频或定速；运行反馈为转速脉冲或电流继电器',
        wire: '转轮需独立检修开关；旁通阀与转轮互锁',
        interlock: { on: ['R-21 交叉污染压差失守关闭热回收', 'R-22 转轮停转禁投热回收'], off: [] },
        comm: '可读转轮转速与故障码',
        risk: '转轮有 3~8 % 串风率，洁净区与污染排风之间会串味串菌；臭氧消毒时臭氧会腐蚀吸附剂并被带回新风',
        step: ['确认排风是否含污染物', '装旁通并在消毒时全开', '测串风率', '写明吸附剂更换周期']
      }
    ]
  },
  {
    key: 'capacity', name: '机组容量', hint: '换容量要重算换气次数、再热功率与配电（C-15）',
    options: [
      {
        id: 'm10000', label: '10000 m³/h（约 120 m²）',
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无（阈值改为 6000 m³/h，再热按湿平衡重算）'],
        signal: '同标准回路',
        wire: '配电按 10000 m³/h 风机与再热重算',
        interlock: { on: [], off: [] },
        comm: '同标准',
        risk: '再热与冷量按 18000 m³/h 配置会过配，PID 会长期在小开度抖动',
        step: ['重算换气次数', '重算再热功率', '核对配电容量', '重算盘管排数']
      },
      {
        id: 'm18000', label: '18000 m³/h（约 200 m²，现配置）', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无（600 m³ 房间、25 次/h、43 Hz、再热 64.5 kW）'],
        signal: '同标准回路', wire: '同标准',
        interlock: { on: [], off: [] },
        comm: '同标准',
        risk: '无（与现场一致）',
        step: ['按现场实测风量校核']
      },
      {
        id: 'm30000', label: '30000 m³/h（约 350 m²）',
        points: { AI: 1, AO: 0, DI: 0, DO: 2 },
        pointList: ['FT-101 风量计 AI', 'KM-103~107 再热 5 级 DO×5（扣除已有 3 级）'],
        signal: '风量计 4~20 mA 或脉冲；再热分级由 3 级增至 5 级',
        wire: '再热 5 级配电按每级 21.5 kW 增容；风量计前后直管段 ≥5D',
        interlock: { on: ['L-13 换气不足提频'], off: [] },
        comm: '风量计可走 RS485 读瞬时与累计',
        risk: '定频 43 Hz 无法覆盖 30000 m³/h，必须同步改变频，否则风量不可调',
        step: ['重算风管与盘管', '再热增至 5 级', '必选变频', '重算配电与电缆']
      }
    ]
  },
  {
    key: 'zone', name: '分区与压差回路', hint: '多房间要按区复制压差与风阀联锁（C-16）',
    options: [
      {
        id: 'single', label: '单区单压差（现配置）', default: true,
        points: { AI: 0, AO: 0, DI: 0, DO: 0 },
        pointList: ['无（沿用 PDT-101 单点 +10 Pa）'],
        signal: '同标准', wire: '同标准',
        interlock: { on: [], off: [] },
        comm: '同标准',
        risk: '只有一个压差测点，房间内隔断后两侧压差无法分别控制',
        step: ['确认房间无内隔断']
      },
      {
        id: 'dual', label: '两区独立压差',
        points: { AI: 1, AO: 2, DI: 1, DO: 0 },
        pointList: ['PDT-102 第二区压差 AI', 'FV-102B 二区回风阀 AO', 'FV-103B 二区排风阀 AO', 'LS-102 二区门磁 DI'],
        signal: '压差 4~20 mA；风阀 0~10 V',
        wire: '二区风阀独立走线，压差取压管不得跨区',
        interlock: { on: ['L-10 压差过低', 'L-11 房间负压（按区复制）'], off: [] },
        comm: '上位按区显示压差与阀位',
        risk: '两区共用一台风机时，一区调阀会扰动另一区压差，必须做解耦或分风阀整定',
        step: ['二区独立取压', '风阀整定', '联调两区互扰', '门磁接入消毒逻辑']
      },
      {
        id: 'multi', label: '三~四区独立压差',
        points: { AI: 3, AO: 6, DI: 3, DO: 0 },
        pointList: ['PDT-102~104 压差 AI×3', 'FV-102B~D / FV-103B~D 风阀 AO×6', 'LS-102~104 门磁 DI×3'],
        signal: '同上，按区复制',
        wire: '风阀与压差按区独立；建议加区控制器分担 I/O',
        interlock: { on: ['L-10 压差过低（按区）', 'L-11 任一区负压转 FAULT'], off: [] },
        comm: '分区数据上送需扩展寄存器区',
        risk: '单台 ESP32-S3 I/O 不够，必须加扩展 IO 或分区控制器；任一区负压都要能全机停机',
        step: ['核 I/O 总数是否超板', '加扩展模块', '逐区整定', '任一区负压全停测试']
      }
    ]
  }
];

/* 演示层（HMI 内置演示模型）真正有执行体的联锁编号：只有这些可以在界面写"已实现" */
/* 演示层已给执行体的条款（有变量改写/状态跳转/入口拦截才算）
   L-07/L-22/L-23/L-09/L-39 在 v0.7 已补执行体 → 计入；
   四类安全链（ES-101/FD-101/FRZ-101/VFD-FAULT）的「硬接线」部分仍是待施工项，见 HARDWIRE_PENDING */
const DEMO_IMPLEMENTED = ['L-02', 'L-03', 'L-04', 'L-05', 'L-07', 'L-09', 'L-15', 'L-16', 'L-17', 'L-18', 'L-19',
  'L-20', 'L-22', 'L-23', 'L-25', 'L-31', 'L-37', 'L-39'];

/* 硬接线待施工：这几条演示层只能做到「软件跟随」，切断动作必须由安全继电器完成（ds 裁决） */
const HARDWIRE_PENDING = ['ES-101 急停 → 安全继电器双通道 S11/S12·S21/S22 → 13/14 直断 KM-101',
  'FD-101 消防 → 安全继电器硬切风机/新风接触器',
  'FRZ-101 防冻 → 常闭串热水阀/加热使能',
  'VFD-101-FAULT → 串加热/加湿使能接触器'];

const DEFAULT_CONFIG = {};
CONFIG_SCHEMA.forEach((d) => {
  const def = d.options.find((o) => o.default) || d.options[0];
  DEFAULT_CONFIG[d.key] = def.id;
});

function loadConfig() {
  try {
    const raw = localStorage.getItem('ahu.config');
    if (!raw) return { ...DEFAULT_CONFIG };
    const saved = JSON.parse(raw);
    const merged = { ...DEFAULT_CONFIG };
    CONFIG_SCHEMA.forEach((d) => {
      if (d.options.some((o) => o.id === saved[d.key])) merged[d.key] = saved[d.key];
    });
    return merged;
  } catch (e) {
    return { ...DEFAULT_CONFIG };
  }
}

function saveConfig(cfg) {
  try { localStorage.setItem('ahu.config', JSON.stringify(cfg)); } catch (e) {}
}

function optionOf(key, id) {
  const dim = CONFIG_SCHEMA.find((d) => d.key === key);
  return dim ? (dim.options.find((o) => o.id === id) || dim.options[0]) : null;
}

/* ---------- 全局位号表：点位一律按"位号"去重，不按声明数字累加 ----------
   上一版把各选项声明的 AI/AO/DI/DO 直接相加，导致 KM-101、HV-101、PT-101、风机运行反馈
   在基数和多个选项里被重复计数，且 TT-204/TT-205 两位号被三处复用。现在改为：
   ① 位号是唯一单位，同一台设备只算一次；② 位号类型冲突当场报"撞号"；
   ③ 声明数字与位号清单不一致时，以位号清单为准并列出差额。 */
const BASE_TAGS = {
  AI: ['ST-101', 'HT-101', 'ST-102', 'HT-102', 'PDT-101', 'PT-101'],
  AO: ['TV-101', 'TV-102', 'HV-101', 'FV-101', 'FV-102', 'FV-103', 'VFD-101'],
  DI: ['ES-101', 'LS-101', 'FD-101', 'VFD-101-FB', 'VFD-101-FAULT'],
  DO: ['KM-101', 'HA-101', 'KM-102']
};
const BASE_NAMES = {
  'ST-101': '新风温度', 'HT-101': '新风温湿度', 'ST-102': '送风温度', 'HT-102': '送风/回风温湿度',
  'PDT-101': '房间压差', 'PT-101': '送风静压',
  'TV-101': '表冷阀', 'TV-102': '加热阀', 'HV-101': '加湿阀', 'FV-101': '新风阀',
  'FV-102': '回风阀', 'FV-103': '排风阀', 'VFD-101': '风机频率给定',
  'ES-101': '急停', 'LS-101': '检修门', 'FD-101': '消防', 'VFD-101-FB': '风机运行反馈',
  'VFD-101-FAULT': '风机故障', 'KM-101': '风机接触器', 'HA-101': '声光报警',
  'KM-102': '臭氧发生器'
};

/* 从一条点位描述里解析：位号（含 01~03 这种区间）、类型、数量 */
function parsePointItem(str) {
  const typeM = String(str).match(/\b(AI|AO|DI|DO)\b/g);
  const type = typeM ? typeM[typeM.length - 1] : null;
  const qtyM = String(str).match(/×(\d+)/);
  const qty = qtyM ? parseInt(qtyM[1], 10) : 1;
  const tags = [];
  /* 位号允许三段：VFD-101-FB、ACS-101-LK、CH-01-RUN、HP-01-MODE。
     以前只吃到两段，VFD-101-FB 会被截成 VFD-101，和频率给定 AO 撞号并报类型冲突。 */
  const re = /([A-Z]{2,4})-(\d{2,3})(?:~(\d{3}))?(?:-([A-Z]{2,10}))?/g;
  let m;
  while ((m = re.exec(String(str)))) {
    const pre = m[1];
    if (/^(AI|AO|DI|DO)$/.test(pre)) continue;   /* "AI-18" 这类是类型标记，不是位号 */
    const w = m[2].length;
    if (m[3]) {
      const a = parseInt(m[2], 10), b = parseInt(m[3], 10);
      for (let i = a; i <= b; i++) tags.push(`${pre}-${String(i).padStart(w, '0')}${m[4] ? '-' + m[4] : ''}`);
    } else {
      tags.push(`${pre}-${m[2]}${m[4] ? '-' + m[4] : ''}`);
    }
  }
  return { tags, type, qty };
}

/* 汇总：点位、联锁、通讯、风险、步骤 */
function computeConfig(cfg) {
  const tags = new Map();       /* 位号 → 类型 */
  const tagOwner = new Map();   /* 位号 → 首次出现的"维度·选项" */
  const conflicts = [];         /* 位号撞号 / 类型冲突 */
  const untagged = [];          /* 没有位号的声明点位 */
  const sum = { AI: 0, AO: 0, DI: 0, DO: 0 };   /* 声明增量（仅用于和位号表对账） */
  const on = new Set();
  const off = new Set();
  const risks = [];
  const steps = [];
  const comms = [];
  const points = [];

  const put = (tag, type, owner) => {
    if (!tag || !type) return;
    if (tags.has(tag)) {
      const prev = tags.get(tag);
      if (prev !== type) conflicts.push(`${tag} 类型冲突：${tagOwner.get(tag)} 记 ${prev}，${owner} 记 ${type}`);
      return;
    }
    tags.set(tag, type);
    tagOwner.set(tag, owner);
  };

  Object.keys(BASE_TAGS).forEach((k) => BASE_TAGS[k].forEach((t) => put(t, k, '机组最小基数')));
  const baseIo = { AI: BASE_TAGS.AI.length, AO: BASE_TAGS.AO.length, DI: BASE_TAGS.DI.length, DO: BASE_TAGS.DO.length };

  CONFIG_SCHEMA.forEach((dim) => {
    const opt = optionOf(dim.key, cfg[dim.key]);
    if (!opt) return;
    const owner = `${dim.name}·${opt.label}`;
    ['AI', 'AO', 'DI', 'DO'].forEach((k) => { sum[k] += (opt.points && opt.points[k]) || 0; });
    (opt.pointList || []).forEach((p) => {
      points.push(`${dim.name}｜${p}`);
      const parsed = parsePointItem(p);
      if (parsed.tags.length) parsed.tags.forEach((t) => put(t, parsed.type, owner));
      else if (parsed.type) untagged.push(`${owner}｜${p}`);
    });
    (opt.interlock?.on || []).forEach((x) => on.add(x));
    (opt.interlock?.off || []).forEach((x) => off.add(x));
    if (opt.risk) risks.push(`${dim.name}·${opt.label}：${opt.risk}`);
    if (opt.comm && opt.comm !== '无' && !opt.comm.startsWith('无')) comms.push(`${dim.name}：${opt.comm}`);
    (opt.step || []).forEach((x, i) => steps.push(`${dim.name}·${opt.label} → ${i + 1}. ${x}`));
  });

  off.forEach((x) => on.delete(x));

  const io = { AI: 0, AO: 0, DI: 0, DO: 0 };
  tags.forEach((t) => { if (io[t] != null) io[t] += 1; });
  io.total = io.AI + io.AO + io.DI + io.DO;

  /* 有执行体（演示层）的联锁；其余为文档条款，界面必须分开显示，不能混成"已启用" */
  const implemented = [...on].filter((x) => DEMO_IMPLEMENTED.some((c) => x.startsWith(c)));
  const pending = [...on].filter((x) => !implemented.includes(x));

  return {
    io, baseIo, declared: sum, tagCount: tags.size, conflicts, untagged, points,
    on: [...on], implemented, pending, off: [...off], risks, steps, comms
  };
}

function configSummaryText(cfg) {
  const rows = CONFIG_SCHEMA.map((d) => {
    const o = optionOf(d.key, cfg[d.key]);
    return `${d.name}：${o ? o.label : '—'}`;
  });
  const c = computeConfig(cfg);
  return [
    'AHU-01 机组组态',
    ...rows,
    `点位合计：AI ${c.io.AI} / AO ${c.io.AO} / DI ${c.io.DI} / DO ${c.io.DO}，共 ${c.io.total} 点`,
    `启用联锁 ${c.on.length} 条；因组态取消 ${c.off.length} 条`,
    '需现场确认：',
    ...c.risks.map((r) => `- ${r}`)
  ].join('\n');
}

/* 非法组合检测：单独看都合理的选项，凑在一起会出事故，必须当场阻断。
   约定：block = 不许出图，必须先改；warn = 可以出图，但必须交底并写进验收单。 */
function configConflicts(cfg) {
  const out = [];
  const has = (k, v) => cfg[k] === v;
  const oneOf = (k, list) => list.indexOf(cfg[k]) >= 0;
  /* ds r2-Q4：凡是牵动安全链（联锁集合、安全 DI/DO、急停/消防/防冻点位分配）的冲突，
     一律按阻断处理，不能停在「提示」——提示级在工地上等于可忽略。 */
  /* wb r2 P1-13-1：不靠中文关键词扫描升级（改一个字就掉回提示、无关冲突也会误升），
     改成显式冲突编号白名单：凡编号落在安全链集合里的一律阻断。 */
  const SAFE_CONFLICT_IDS = ['C-00', 'C-01', 'C-02', 'C-07', 'C-09'];   /* 门禁、无风禁加热、冷热对打、臭氧共存、共享超温 */
  const add = (level, text, why) => {
    const id = (text.match(/^C-\d+/) || [''])[0];
    const touch = SAFE_CONFLICT_IDS.indexOf(id) >= 0;
    out.push({ level: touch ? 'block' : level, id: id || undefined, text,
      why: touch && level !== 'block' ? why + '（' + id + ' 属安全链冲突，已升为阻断）' : why });
  };

  /* ---------- 阻断级 ---------- */
  if (has('ozone', 'yes') && has('access', 'none'))
    add('block', 'C-00 选了臭氧消毒，但门禁不联锁', '消毒期间靠人工挂牌，一旦有人误入就是中毒事故，这两个不能同时选。');

  if (has('dehum', 'coldcoil') && has('reheat', 'none'))
    add('block', 'C-00 冷水除湿却不配再热', '表冷把送风压到 12.8 ℃ 后没有热源拉回 20 ℃，房间温度必然低于下限。');

  if (has('coldSource', 'hp') && has('heatSource', 'district_hw'))
    add('block', 'C-00 热泵单供 + 市政供热：两个热源会同时进加热盘管', '水侧冷热对打，必须二选一，或在热泵出水口加电动切换阀并做程序互锁（L-38）。');

  if (has('dehum', 'desiccant') && oneOf('heatSource', ['district_hw', 'steam_hx']))
    add('block', 'C-00 转轮再生要 30~60 kW 稳定热源，市政热水/蒸汽换热夏季可能停供', '必须改电再生或专供蒸汽，否则除湿季一到就干不了。');

  if (oneOf('vfdMode', ['vfd_dp', 'vfd_flow']) && (has('heatSource', 'electric') || has('reheat', 'electric')) && has('access', 'none'))
    add('block', 'C-01 变频风机 + 电加热，却没有独立的运行反馈硬接线', 'R-14 无风禁加热若靠通讯读变频器状态，通讯一断就干烧（§14.4）。必须有 VFD-101-FB 硬接点。');

  if (oneOf('coldSource', ['central_chw', 'module_chiller']) && has('chillerComm', 'none') && has('dehum', 'coldcoil'))
    add('block', 'C-02 用冷水除湿，却读不到任何冷机状态', 'L-34 直接失效，冷站停机时除湿会长期空转，房间湿度一路爬；至少要干接点或水流+回水温度双判据。');

  if (has('reheat', 'hp_cond'))
    add('block', 'C-13 热泵冷凝热回收：现场已否决（2026-12-26）', '理由：冷凝热温度窗口与除湿季不匹配、板换+三通阀+二次泵投入不低、多一套水路维护麻烦。本机组只做电再热 3 级。');

  if (has('dehum', 'desiccant') && has('ozone', 'yes'))
    add('block', 'C-05 转轮除湿 + 臭氧消毒', '臭氧经再生排风与转轮串回新风，腐蚀吸附剂并污染洁净区；除非再生与新风做物理隔离，否则不许这么配。');

  if (has('heatRecovery', 'wheel') && has('ozone', 'yes'))
    add('block', 'C-06 转轮全热回收 + 臭氧消毒', '转轮 3~8 % 串风率会把臭氧带回新风，同时腐蚀吸附剂；必须改板式或加可靠旁通并在消毒时全开。');

  if (has('freezeProtect', 'none') && oneOf('coldSource', ['central_chw', 'module_chiller', 'hp']))
    add('block', 'C-12 水系统冷源 + 无防冻', '盘管冻裂单次 3~5 万元并可能淹机房。要么加防冻，要么在验收单写明由使用方承担并执行停机放水。');

  /* ---------- 提示级 ---------- */
  if (has('dehum', 'desiccant') && has('vfdMode', 'fixed'))
    add('warn', '转轮 + 定频风机：再生段阻力大，定频补不回来', '滤器与转轮积灰后风量下降，送风露点会漂，建议变频。');

  if (has('dehum', 'none') && has('reheat', 'electric'))
    add('warn', '不除湿却配了 64.5 kW 电再热', '再热只在除湿工况投用，配了也不会动作，白占配电与点位。');

  if (has('coldSource', 'dx') && has('vfdMode', 'fixed'))
    add('warn', '直膨 + 定频风机：低风量易结霜', '直膨深冷必须保证最小风量，定频无法随负荷调整，需加防结霜强制融霜。');

  if (has('coldSource', 'dx') && has('dehum', 'coldcoil'))
    add('warn', '直膨本身就能深冷除湿，又选了冷水表冷除湿', '两套除湿会互抢，除非做先后级（DX 预冷 + 表冷精除），否则只留一套。');

  if (has('heatSource', 'electric') && has('ozone', 'yes'))
    add('warn', '电加热 + 臭氧同在风管内', '臭氧加速电热元件与接线老化，检修周期要缩短，且必须确保消毒时加热全断。');

  if (has('humidifier', 'wetfilm') && has('ozone', 'yes'))
    add('warn', 'C-07 湿膜加湿 + 臭氧消毒', '湿膜是微生物高风险点又同处风管，臭氧会加速滤材老化；必须写明消毒前湿膜处置。');

  if (has('humidifier', 'wetfilm'))
    add('warn', '湿膜加湿在洁净区属微生物高风险点', '必须定期消毒更换，并在验收单写明微生物控制责任方。');

  if (has('bms', 'none') && has('roles', 'three'))
    add('warn', '选了三级权限却没上位', '三级里的"后端二次校验"没有落地对象，本机登录就是唯一防线，需确认本机能做登录。');

  if (has('bms', 'none') && has('ozone', 'yes') && has('access', 'drycontact'))
    add('warn', 'C-11 无上位归档 + 门禁联锁', '锁门失败与消毒放行没有长期记录，出事后无法追责，建议至少加 SD 卡本地留痕。');

  if (has('vfdMode', 'vfd_dp') && has('dehum', 'desiccant'))
    add('warn', '变频压差 + 转轮：压差回路会把转轮阻力当成风量需求', '压差设定要按转轮段后取压，否则转速一直顶到上限。');

  if (has('vfdMode', 'vfd_dp') && has('filterDP', 'switch'))
    add('warn', 'C-08 压差控制 + 过滤器只有开关量', '无法区分"滤器堵"与"风量不足"，变频会一直顶频率把堵塞掩盖掉；建议初效中效用模拟量。');

  if (has('heatSource', 'electric') && has('reheat', 'electric'))
    add('warn', 'C-09 两套电加热共享配电与超温保护', 'R-14/R-15 两条联锁要合并核算，硬串超温保护不能只做一套。');

  if (has('dehum', 'desiccant') && has('humidifier', 'clean_steam'))
    add('warn', 'C-10 转轮除湿 + 纯蒸汽加湿同时作用含湿量回路', '两套执行器抢同一个 PID，不解耦会来回打架。');

  if (has('capacity', 'm30000') && has('vfdMode', 'fixed'))
    add('warn', '30000 m³/h 配定频 43 Hz', '定频无法覆盖该风量，风机选型与风管都要重算，必须改变频。');

  if (has('zone', 'multi'))
    add('warn', '三~四区压差：单块 ESP32-S3 的 I/O 不够', '需要扩展 I/O 或分区控制器，且"任一区负压全停"要在同一块安全链上实现。');

  if (has('heatRecovery', 'plate') || has('heatRecovery', 'wheel'))
    add('warn', 'C-14 加了排风热回收，必须验串风率', '洁净区与排风之间只要有压差逆转就会污染，压差失守必须自动关旁通（R-21）。');

  return out;
}
)ahuhmi";
static const uint32_t HMI_CONFIG_JS_LEN = sizeof(HMI_CONFIG_JS) - 1;

/* js/components.js · 7493 B */
static const char HMI_COMP_JS[] PROGMEM = R"ahuhmi(/* 组件层：仪表、曲线、条形、状态胶囊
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
)ahuhmi";
static const uint32_t HMI_COMP_JS_LEN = sizeof(HMI_COMP_JS) - 1;

/* js/views.js · 67458 B */
static const char HMI_VIEWS_JS[] PROGMEM = R"ahuhmi(function seasonName(k) {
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
)ahuhmi";
static const uint32_t HMI_VIEWS_JS_LEN = sizeof(HMI_VIEWS_JS) - 1;

/* js/net.js · 9913 B */
static const char HMI_NET_JS[] PROGMEM = R"ahuhmi(/* net.js —— 真机联调层：把 ESP32 的 /api/state 点值喂进 AHU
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
)ahuhmi";
static const uint32_t HMI_NET_JS_LEN = sizeof(HMI_NET_JS) - 1;

/* js/app.js · 33055 B */
static const char HMI_APP_JS[] PROGMEM = R"ahuhmi(/* 应用层：路由、刷新、交互 */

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
)ahuhmi";
static const uint32_t HMI_APP_JS_LEN = sizeof(HMI_APP_JS) - 1;

/* 合计 236401 B */