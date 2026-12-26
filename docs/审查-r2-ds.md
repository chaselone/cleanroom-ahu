# r2 第 2 轮复核 · DeepSeek

- 基线：main `ff4fbd7`（HMI v0.12）
- 送审方式：`/app/app_17mrgc1reas` 发包器 P01–P06（6 包，片段＋任务书），ds 无 shell、无网络，仅凭文本答卷
- 落盘：豆包按 `--author="DeepSeek"` 代提交，原文未改写
- 说明：ds 声明「未给全文的部分按『片段内未见/需全仓搜』标注，不编行号」——所以下面出现的行号一律不采信，按函数名对账

---

## Q1 重绘守卫

· 结论：部分成立｜严重度：P1
· 证据：pointerdown 置 busyUntil=now+4000；pointerup/pointercancel/pointerleave 用 Math.max(busyUntil, now+300)，抬手后不会缩到 300 ms，而是继续忙到按下后 4 s；uiBusy() 到期后定时器仍会 render()。
· 长按 1 s 急停：够，1 s 在 4 s 窗口内；但“按下到抬起期间节点不被换掉”不成立，按住超过 4 s 会被重绘换节点。
· pointerleave：不会提前解除（被 4 s max 覆盖），但触摸滑动会触发 leave，不应把它当解除事件。
· 改法：pointerup/pointercancel 时直接设 busyUntil=now+300，不要 Math.max；只对 pointerdown 置忙；急停按钮用持久 DOM 或单独不参与重绘；增加按住最大超时保护。

## Q2 报警去重

· 结论：部分成立｜严重度：P1
· 证据：raiseAlarm() 非 agg 用 same.find(a => a.name === name)；同一 code 文案变化会找不到旧条，新起一条，旧条仍 active → 刷屏。
· 不同故障并一条：非 agg 不会；agg:true 按 same[0] 合并，E-304 多路断线合并是预期，但 old.name 被当前集合覆盖，旧断线明细丢失。
· 漏报：当前逻辑不会把不同 code 合并；但同 code 多文案会重复显示，不是漏报。
· 改法：去重键改为稳定 eventKey（code + 原因枚举/设备ID），name 只做展示；agg 保留 first/last 和明细集合，不要只覆盖 name。

## Q3 模式键表 vs setMode

· 结论：部分成立｜严重度：P1
· 证据：canStart=OFF||STANDBY、canStandby=OFF||RUN、canStop=RUN||STANDBY；setMode() 对 RUN/STANDBY 都走 blockStart(mode)，界面可点但逻辑可能拒，且按钮未展示拒因。
· 逐格：OFF：启动/值班可点，逻辑过 blockStart；停止禁。STANDBY：启动可点过 blockStart；值班禁；停止可点，片段未见 OFF 拦截。RUN：启动禁；值班可点但 setMode('STANDBY') 也走 blockStart 可能拒；停止可点。FAULT：三键全禁，但 setMode() 片段未见 FAULT 入口守卫，其他入口可绕过按钮。SANITIZE/PURGE：三键全禁，逻辑也全禁，一致。
· canOzone=OFF&&ozFitted 与 setMode('SANITIZE') 仅 OFF 允许一致。
· 改法：抽 allowedTransitions(mode,key) 单一表，按钮和 setMode() 共用；FAULT 只允许复位流程；blockStart 拒因前移到按钮禁用/提示。

## Q4 组态草稿

· 结论：部分成立｜严重度：P1
· 证据：data-cfg 只改 CFG_DRAFT；applyBtn 才 saveConfig(next)；主控 chips 若读 loadConfig()、组态页读 CFG_DRAFT，现场会看到两套配置。
· 应用冲突只拦 level==='block'，提示级放行：非安全提示可接受；涉及安全联锁集合、安全 DI/DO、急停/消防/防冻点位分配的提示级不可接受。
· 改法：全局唯一“生效配置”来源；草稿页常驻“草稿未应用”差异条，chips 标“生效/草稿”；configConflicts() 中安全相关冲突一律升 block。

## Q5 臭氧断线

· 结论：成立｜严重度：P0
· 证据：ozppm = AI('ozone')；stillGas = ozppm == null ? inGas : ozppm >= 0.1，断线且非 SANITIZE/PURGE 时 stillGas=false，臭氧条 hidden=true，不显示“浓度未知·禁止进入”。
· 证据：AI_KEYS 列表无 ozone，臭氧断线不会触发 E-304。
· 证据：purging 分支 if (AHU.ozone.remain === 0 && pv.ozonePpm < 0.1) { mode='STANDBY' }，未检查 AI('ozone')，用 pv.ozonePpm 仿真/推导值自动解除。
· 违反 r1“安全判据只用实测值”：是。
· 改法：AI('ozone')==null 时始终显示禁止进入并保持 PURGE/转 FAULT；自动解除条件必须 AI('ozone') != null && AI('ozone')<0.1 连续 N 秒；AI_KEYS 加 ozone；pv.ozonePpm 仅演示，不进解除判据。

## Q6 r1 三条是否被破坏

· 结论：部分成立｜严重度：P1
· 证据：切季状态机注释明确“不许写 DI，close 认 AHU.pos，stopSrc/flowOff 认 FS-201 硬接点”，data-inject 写 AHU.hw 属采集层模拟，方向正确。
· 证据：给定 views.js 片段未见直接读 AHU.hw/AHU.ai，但未给全文；需全仓搜 AHU\.(hw|ai)\b，排除采集/注入层，views.js 若直接读应改走 DI()/AI()。
· 证据：AI_KEYS 漏 ozone，Q5 已破坏“安全判据只用实测值”；raiseAlarm 有 active/acked/latched/manual 字段，但 clear() 实现未给，需确认能清 active 并可再触发。
· 改法：views.js 只允许 DI()/AI() 读；clear() 按 code+eventKey 清 active、保留 latched 到手动复位；安全 DI 生产固件禁止任何写接口。

---

## r1 结论是否仍然成立

· 位号统一：片段内切季已用 FS201，未见 FS101；需确认 data.js 声明和点表已移除撞车。
· DI 只读：状态机不再写 DI、data-inject 改 AHU.hw 方向正确；views.js 直接读需全仓搜后确认。
· 安全链硬接线：HMI 片段不能证明电气执行；需查接线图/固件输出，长按仍在但只能是辅助。
· 采集失效安全：E-304 已加，但 AI_KEYS 漏 ozone，Q5 破坏“安全判据只用实测值”。
· 报警复位：字段齐全，clear() 与再触发逻辑需补证。

---

## 对账（豆包核事实，非裁决）

| 指控 | 事实核对 | 判定 |
|---|---|---|
| Q5 AI_KEYS 无 ozone | 属实，原表 11 路不含 ozone | 成立 P0 |
| Q5 排残用 pv.ozonePpm 解锁 | 属实，`data.js` purging 分支直读仿真值 | 成立 P0 |
| Q5 断线时臭氧条消失 | 属实，`stillGas=inGas` 时 hidden | 成立 P0 |
| Q1 抬手不缩窗 | 属实，`Math.max` 叠在 4 s 上 | 成立 P1 |
| Q2 name 当去重键 | 属实，`same.find(a=>a.name===name)` | 成立 P1 |
| Q2 agg 覆盖 name 丢明细 | 属实，无 detail 字段 | 成立 P1 |
| Q3 FAULT 无逻辑层守卫 | 属实，setMode 无 FAULT 分支，且 FAULT 无出口 | 成立 P1 |
| Q3 按钮不显示拒因 | 属实，只有 title=faultTip | 成立 P1 |
| Q4 提示级放行安全冲突 | 属实，只拦 `level==='block'` | 成立 P1 |
| Q6 views.js 直读 AHU.hw/ai | **不属实**：全仓 grep 仅 `app.js` 注入层 4 处，views.js 0 处 | 改判，非缺陷 |
| Q6 clear() 能清 active | 属实（`clearAlarmActive` 按 code 清 active，保留 latched） | 部分成立（配合 Q2 需按 key 清） |
