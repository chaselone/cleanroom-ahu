# P0 演示层最小改法（T3 · 基线 `main b5fddbf` / v0.5.1）

范围：D4 中判「演示层必须拦」的三条 —— **L-07 防冻、L-22 检修门、L-23 消防**；L-09 风机故障按裁定只留固件执行体 + 故障注入按钮（演示层只报 E-101，不强制停机）。原则：**不重写 `tickAHU()` 动力学，只在入口加拦截、在采样循环里加检查、在设置页加演示注入开关**。

## 一、演示用开关：4 个

| 开关 | 字段名 | 默认 | 对应现场点 | 用途 |
|---|---|---|---|---|
| 注入 FRZ-101 断开 | `AHU.di.FRZ101` | `true`（常闭正常） | `FRZ-101` DI-03 | 触发 L-07 / E-102 |
| 注入 LS-101 断开 | `AHU.di.LS101` | `true`（门关正常） | `LS-101` DI-06 | 触发 L-22 / E-401 |
| 注入 FD-101 闭合 | `AHU.di.FD101` | `false`（无火警） | `FD-101` DI-05 | 触发 L-23 / E-103 |
| 注入 VFD-101-FAULT 闭合 | `AHU.di.VFD101_FAULT` | `false`（无故障） | `VFD-101-FAULT` DI-02 | 触发 L-09 / E-101（仅报警，停机留固件） |

> 不需要第 5 个「SPT-101 <2 ℃」开关：`data.js:144` 已有 `pv.coilTemp = supplyTemp - 7.5`，判据可直接复用 `AHU.pv.coilTemp < 2`。

---

## 二、逐条改法（改哪一行 / 加什么判断 / 界面显示什么）

### 2.1 数据层：`data.js` 第 25 行后加 2 行

位置：`data.js:23-25` 的 `source: {...},` 之后、`season:` 之前。

```js
  /* 演示用硬接线 DI 注入（默认正常态；真实固件改为 Modbus/ADC 读取） */
  di: { FRZ101: true, LS101: true, FD101: false, VFD101_FAULT: false },
```

### 2.2 关键陷阱：先修 `data.js:118`，否则 L-07「不停热水阀」会被抹掉

`data.js:116-119` 在非 `RUN` 分支每拍把 `out.heatValve` 减 4。防冻一旦把 `AHU.mode` 置 `FAULT`，下一拍就会把 L-07 明确要求**不得关断**的热水阀关掉。改 `data.js:118` 一行：

```js
  // 原：out.heatValve = Math.max(0, out.heatValve - 4);
  if (AHU.di.FRZ101 !== false && AHU.pv.coilTemp >= 2) out.heatValve = Math.max(0, out.heatValve - 4);
```

同时 `data.js:161-163`（OFF/FAULT 关三阀）不动：L-07 只要求「不停热水阀 + 投循环泵 + 关新风」，不影响风阀。循环泵为 `PMP-101`，在 `data.js` 增 `AHU.out.freezePump = AHU.di.FRZ101 === false || AHU.pv.coilTemp < 2 ? 1 : 0;`（放在 `tickAHU()` 末尾第 277 行前即可，不改其他输出）。

### 2.3 启动拦截：`app.js:176 setMode(mode)` 第 177 行后加 1 次调用

在 `if (mode === AHU.mode) return;` 之后插入：

```js
  if (mode === 'RUN' || mode === 'STANDBY') {
    if (blockStart(mode)) return;
  }
```

`blockStart` 定义放在 `app.js:207` `setMode` 结束之后（约第 208 行）：

```js
/* 启动前 P0 拦截（只拦启动，停止/消毒/排残永远放行）。优先级：消防 > 防冻 > 检修门 */
function raiseP0(code, name, level) {
  if (!AHU.alarms.some((a) => a.code === code && a.active)) {
    AHU.alarms.unshift({ code, name, level, time: new Date().toTimeString().slice(0, 8), acked: false, active: true });
  }
}
function blockStart(mode) {
  /* L-23 / E-103 消防联动：最高优先级 */
  if (AHU.di.FD101) {
    raiseP0('E-103', '消防联动 · 禁止启动', 1);
    AHU.mode = 'FAULT';
    modal('消防联动，禁止启动', 'FD-101 闭合（火警）。机组已转故障，新风阀/回风阀关闭、排风阀开启。<br>须消防信号消失后手动复位（E-103）。', '知道了', null);
    render(); renderChrome(); return true;
  }
  /* L-07 / E-102 防冻优先：不停热水阀、投循环泵、关新风 */
  if (AHU.di.FRZ101 === false || AHU.pv.coilTemp < 2) {
    raiseP0('E-102', '防冻保护动作 · 禁止启动', 1);
    AHU.out.freezePump = 1;
    AHU.out.freshDamper = 0;
    modal('防冻联锁，禁止启动', 'FRZ-101 断开或盘管温度 < 2 ℃。<b>热水阀 TV-102 保持不关</b>、防冻循环泵 PMP-101 投入、新风阀关，待盘管升温后手动复位（E-102）。', '知道了', null);
    render(); renderChrome(); return true;
  }
  /* L-22 / E-401 检修门禁止进 RUN */
  if (mode === 'RUN' && !AHU.di.LS101) {
    raiseP0('E-401', '检修门未关 · 禁止启动', 3);
    modal('检修门未关，禁止启动', 'LS-101 断开。检修门开启状态下禁止进入「运行」，关门后自动恢复（E-401）。', '知道了', null);
    render(); renderChrome(); return true;
  }
  return false;
}
```

### 2.4 运行态拦截：`app.js:334 tickAHU()` 之后加 1 行

在 `app.js:333-338` 的 `setInterval` 里，`tickAHU();` 之后、`evaluateAlarms();` 之前插入 `checkP0Interlocks();`：

```js
setInterval(() => {
  tickAHU();
  checkP0Interlocks();     // 新增：P0 运行中触发
  evaluateAlarms();
  if (['overview', 'process', 'climate', 'airflow', 'filters'].includes(current)) render();
  renderChrome();
}, 1000);
```

`checkP0Interlocks()` 定义放在 `blockStart` 之后：

```js
/* 运行中 P0 实时拦截；L-09 风机故障只报 E-101，停机/关阀动作留固件 */
function checkP0Interlocks() {
  if (AHU.di.FD101) {                                   // L-23 消防
    raiseP0('E-103', '消防联动', 1);
    AHU.mode = 'FAULT';
    AHU.out.freshDamper = 0; AHU.out.returnDamper = 0;
    AHU.out.exhaustDamper = 100;
  } else if (AHU.di.FRZ101 === false || AHU.pv.coilTemp < 2) {  // L-07 防冻（优先于 L-09）
    raiseP0('E-102', '防冻保护动作', 1);
    AHU.mode = 'FAULT';
    AHU.out.freezePump = 1;
    AHU.out.freshDamper = 0;
    /* 注意：out.heatValve 不归零，由 data.js:118 保证 */
  } else if (!AHU.di.LS101 && AHU.mode === 'RUN') {     // L-22 检修门
    raiseP0('E-401', '检修门未关', 3);
    AHU.mode = 'STANDBY';
  }
  if (AHU.di.VFD101_FAULT) raiseP0('E-101', '送风机故障（演示仅报警，停机由固件执行）', 1);
}
```

### 2.5 界面显示：1 张注入卡 + 1 行状态条 + 按钮禁用（辅助）

**① 设置页新增「安全联锁注入」卡**：插在 `views.js:748` `return \`` 之前（即运行模式卡之后、设定值卡之前），并追加到返回的 HTML 末尾：

```js
    const p0Card = `
    <div class="card">
      <div class="card-hd"><h2>安全联锁注入（演示）</h2><span class="sp">硬接线 DI 模拟</span></div>
      <div class="btn-row">
        <button class="btn ${AHU.di.FRZ101 === false ? 'danger' : 'ghost'}" data-inject="FRZ101">${AHU.di.FRZ101 === false ? 'FRZ-101 已断开（点击恢复）' : '注入 FRZ-101 断开'}</button>
        <button class="btn ${!AHU.di.LS101 ? 'danger' : 'ghost'}" data-inject="LS101">${!AHU.di.LS101 ? 'LS-101 已开门（点击恢复）' : '注入 LS-101 开门'}</button>
        <button class="btn ${AHU.di.FD101 ? 'danger' : 'ghost'}" data-inject="FD101">${AHU.di.FD101 ? 'FD-101 火警中（点击恢复）' : '注入 FD-101 火警'}</button>
        <button class="btn ${AHU.di.VFD101_FAULT ? 'danger' : 'ghost'}" data-inject="VFD101_FAULT">${AHU.di.VFD101_FAULT ? 'VFD 故障中（点击恢复）' : '注入 VFD 故障'}</button>
      </div>
      <div class="note">L-07 防冻 / L-22 检修门 / L-23 消防在演示层真实拦截；L-09 风机故障演示层仅报 E-101，停机与关阀由固件执行。</div>
    </div>`;
```

把这行追加到第 841 行 `</div>\`;` 之前：`${p0Card}`。

**② 总览主屏状态条**：`views.js:45` 的 `master-hint` 末尾加一行当前 DI 状态（改进提示，不改变主控布局）：

```js
      <div class="master-hint">FRZ-101 ${AHU.di.FRZ101 ? '闭合' : '<b style="color:#f87171">断开·防冻</b>'} · LS-101 ${AHU.di.LS101 ? '关闭' : '<b style="color:#f87171">开门</b>'} · FD-101 ${AHU.di.FD101 ? '<b style="color:#f87171">火警</b>' : '正常'} · VFD-101-FAULT ${AHU.di.VFD101_FAULT ? '<b style="color:#f87171">故障</b>' : '正常'}</div>
```

**③ 启动按钮禁用（辅助，逻辑拦截仍在 `setMode`）**：`views.js:31` 与 `views.js:752` 的 `data-mode="RUN"` 按钮追加：

```js
${(AHU.di.FD101 || AHU.di.FRZ101 === false || AHU.pv.coilTemp < 2 || !AHU.di.LS101) ? 'disabled title="P0 安全联锁动作中，禁止启动"' : ''}
```

**④ 顶部报警条无需改动**：`app.js:48 renderChrome()` 已读 `activeAlarms()`，只要 `raiseP0` 把 E-102/E-103/E-401/E-101 写入 `AHU.alarms` 且 `active: true`，报警条、总览报警卡、报警页都会同步显示。

**⑤ 绑定注入按钮**：`app.js:172` `bindView()` 结束前加：

```js
  document.querySelectorAll('[data-inject]').forEach((b) => {
    b.onclick = () => {
      const k = b.dataset.inject;
      AHU.di[k] = !AHU.di[k];
      render(); renderChrome();
    };
  });
```

---

## 三、优先级与口径说明

| 场景 | 预期行为 | 依据 |
|---|---|---|
| FD-101 闭合 + FRZ-101 断开 | 消防优先，转 FAULT、关新风/回风、开排风，报 E-103；热水阀不被消防逻辑关断由 `data.js:118` 保底 | §6 E-103、L-08 |
| FRZ-101 断开 + VFD-101-FAULT 闭合 | 防冻优先，转 FAULT、投循环泵、关新风、**TV-102 保持原开度**，同时报 E-102 与 E-101 | L-08、§7 防冻优先 |
| LS-101 断开 + 点启动 | `setMode` 入口拦截，弹 E-401，机组保持原状态 | §6 E-401、L-22 |
| 仅 VFD-101-FAULT 闭合 | 报 E-101（level 1），机组不自动停机；弹窗/文案标注「停机由固件执行」 | D4 归属裁定 |
| 注入恢复（按钮再点一次） | `AHU.di` 回正常态；E-102/E-103 需手动复位报警（§6「温度回升后手动 / 消防信号消失后手动」），E-401 关门自动消失 | §6 复位栏 |

## 四、自测清单（每条 4 步）

1. 初始 OFF → 点「注入 LS-101 开门」→ 点「启动」→ 应弹 E-401 且不进 RUN；恢复 LS-101 后再点「启动」应成功。
2. RUN → 点「注入 FRZ-101 断开」→ 下一秒应转 FAULT、报警条显 E-102、TV-102 开度**不衰减**、`freezePump=1`；此时再点「启动」应被 `blockStart` 拦下。
3. RUN → 点「注入 FD-101 火警」→ 下一秒应转 FAULT、报 E-103、新风/回风 0 %、排风 100 %；此时再点「启动」被拦。
4. RUN → 点「注入 VFD 故障」→ 报警条显 E-101，机组不自动停机（固件执行）；取消注入后报警保持需人工确认，符合 §6。

以上改动共触及 `data.js` 2 处、`app.js` 4 处、`views.js` 3 处，**不改动 `tickAHU()` 的温湿度/压差/臭氧动力学**。
