BLIND: ff4fbd7 2026-12-27 01:31 +0800

# r2 盲审 · wb 视角：v0.12 界面与失效安全复核

基线 `main ff4fbd7`（界面 v0.12），对比 `2722d96`（v0.11）。视角：v0.11→v0.12 的界面行为改动是否真成立，以及 ds 上一轮三条裁决（DI 只读边界 / 硬接线 / 采集失效安全）在 v0.12 有没有被破坏。只认执行体，注释与界面文案不算；写完本文前未读 `docs/审查-r2-ds.md`、`docs/审查-r1-ds.md`、`docs/裁决-r1-ds.md`、`docs/审查-界面-claude.md` 等他人结论。

## 一、总判定

v0.12 修掉了一批界面显示问题（重绘守卫、模式键表、组态草稿、页脚元素、趋势刻度、臭氧条常驻），但**引入了 1 条新的 P0 死锁、放大了 1 条 P0 中毒风险，重绘守卫本身不按注释工作**；ds 裁决第 1/2 条在 v0.12 基本保住，第 3 条「采集失效安全」在臭氧通道上被 v0.12 新增的 `AI('ozone')` 打通后又漏掉了。

**本轮 P0 = 3 / P1 = 4 / P2 = 2。**

## 二、P0

### P0-1 FAULT 态主控页三键全锁死，报警复位不恢复模式（新引入的死锁）

- **证据**：`hmi/js/views.js:46-49`（`canStart = M==='OFF'||M==='STANDBY'`、`canStandby = M==='OFF'||M==='RUN'`、`canStop = M==='RUN'||M==='STANDBY'`）、`views.js:70-72`（三键在 FAULT 全部 `disabled`）；`hmi/js/data.js:462`（防冻 60 s 后 `AHU.mode = 'FAULT'`）、`data.js:470`（消防 `AHU.mode='FAULT'`）、`data.js:482`（风机故障 `AHU.mode='FAULT'`）；`hmi/js/app.js:144-155` 的确认/复位按钮只调 `resetAlarm()`；`hmi/js/data.js:108-120` 的 `resetAlarm()` / `resetAllAlarms()` 只改 `acked`/`latched`/`active`，**从不改 `AHU.mode`**；`hmi/js/app.js:297-329` 的 `setMode()` 没有 FAULT→OFF 的出口，`app.js:323` 的 `blockStart()` 只在 `mode==='RUN'||mode==='STANDBY'` 时调用。
- **后果**：一旦消防、防冻或风机故障把机组置 FAULT，操作员按提示去报警页确认并复位所有报警后，`AHU.mode` 仍是 FAULT，主控页「启动/值班/停止」三个键全部 disabled，`master-hint`（`views.js:85`）仍提示"先去报警页复位"——**界面上没有恢复入口，机组永久停机**。唯一绕路是切到参数设置页点「停止」（`views.js:807` 的按钮无 disabled 矩阵，`setMode('OFF')` 逻辑层允许 FAULT→OFF），这不是设计意图，且现场不会知道要绕这一页。
- **建议改法**：二选一，建议同时做：① `data.js:108-120` 的 `resetAlarm()` / `resetAllAlarms()` 在过滤后若 `activeAlarms().length === 0 && AHU.mode === 'FAULT'`，置 `AHU.mode = 'OFF'` 并在 `app.js:154` 增加 `render()`（复位后回停机待命，再由操作员按启动）；② `views.js:48` 改为 `const canStop = M === 'RUN' || M === 'STANDBY' || isFault`，让 FAULT 态主控页的「停止」可点，与 `setMode('OFF')` 逻辑层对齐。

### P0-2 OZ-101 断线时排残仍按模型值放行，且退出排残后「浓度未知·禁止进入」消失（中毒）

- **证据**：`hmi/js/data.js:386-387` 排残达标判据 `if (AHU.ozone.remain === 0 && pv.ozonePpm < 0.1) { AHU.mode='STANDBY'; AHU.ozone.phase='idle'; }` 用的是业务层模型推导值 `pv.ozonePpm`，**完全不读 `AI('ozone')`**；`data.js:165` 采集层 `put('ozone', ...)` 在 `aiFault.ozone` 时按注释不写值、`AI('ozone')` 返回 null，但 `pv.ozonePpm` 在 `data.js:386` 继续按 `C(t)=C0·e^(-Q·t/V)` 衰减；`hmi/js/app.js:81-96` 的 `const stillGas = ozppm == null ? inGas : ozppm >= 0.1`，其中 `inGas = AHU.mode==='SANITIZE'||AHU.mode==='PURGE'`，因此**一旦进入 STANDBY，OZ-101 断线时 `stillGas=false`，臭氧条被 `oz.hidden=true` 隐藏**；`hmi/js/views.js:420` 声称「OZ-101 与 OZ-102 任一失效按未达标处理」，但 `data.js:30-40` 的 `AHU.hw` 里没有 OZ-102，`data.js:521-522` 的 `AI_KEYS` 也没有 `ozone`，OZ-101 断线不报 E-304。
- **后果**：排残进行中若 OZ-101 断线，30 min 计时一到模型值必然 <0.1 ppm，机组自动回 STANDBY 放行门禁，而现场真实浓度可能仍远超 0.1 ppm；放行后界面连"浓度未知·禁止进入"都不再显示，人员可直接进入中毒。这是 v0.12 新增 `AI('ozone')` 后「界面读实测、放行读模型」造成的双轨失效。
- **建议改法**：① `data.js:387` 放行条件改为 `AI('ozone') != null && AI('ozone') < 0.1 && AHU.ozone.lowSec >= 300`（`lowSec` 在每拍达标时累加、不达标清零，落 5 min 持续判据，兑现 `views.js:418`）；② 断线时 `raiseAlarm('E-304', ...)` 并锁在 PURGE，禁止 `AHU.mode` 离开 PURGE；③ 把 `'ozone'` 加进 `data.js:521-522` 的 `AI_KEYS`；④ `app.js:83` 改为 `const stillGas = ozppm == null || ozppm >= 0.1 || inGas;`（未知一律按有残留常驻）。

### P0-3 `uiBusy()` 的 `Math.max` 使 300 ms 恢复失效（实际冻结 4 s）；急停长按缺指针捕获

- **证据**：`hmi/js/app.js:290-294`：`pointerdown` 置 `busyUntil = Date.now() + 4000`，`pointerup`/`pointercancel`/`pointerleave` 用 `busyUntil = Math.max(busyUntil, Date.now() + 300)`——`Math.max` 永远不可能把已设为 `now+4000` 的 `busyUntil` 缩短，所谓"抬手后 300 ms 恢复"是死代码，`app.js:498` 的 `if (uiBusy()) return` 会屏蔽 `render()` 整整 **4 s**；`app.js:291` 捕获 document 上所有 `pointerdown`（含滚动、滑动），`app.js:482-488` 的 `bindLongPress` 在 `pointerleave` 即 `clearTimeout(hold)`，没有 `setPointerCapture`，`hmi/css/style.css:66-76` 的 `.estop` 也没有 `touch-action: none`。
- **后果**：① 任何一次触摸/点击后整页数值与按钮矩阵停更 4 s（顶栏 `renderChrome()` 仍每秒刷新，形成"顶栏在动、主控不动"的分裂画面），现场在 4 s 内看到的模式键、阀位、报警列表都是旧的；② 触摸设备上手指在急停键上轻微滑出边界即触发 `pointerleave` 取消 1000 ms 定时器，长按急停可失效；iOS/Android 对隐式指针捕获与 `pointerleave` 行为不一致，守卫不能替代指针捕获。
- **建议改法**：① `app.js:293` 改为 `busyUntil = Date.now() + 300`（直接覆盖，不取 max），且 `app.js:291` 只对 `e.target.closest('#view button, #estop, .modal-mask')` 置忙，滑动页面不冻结；② `bindLongPress`（`app.js:482-488`）在 `pointerdown` 调 `el.setPointerCapture(e.pointerId)`，从 `['pointerup','pointerleave','pointercancel']` 中移除 `pointerleave`，仅 `pointerup`/`pointercancel` 清 hold；③ `.estop` 与 `.btn[data-estop]` 加 `touch-action: none; user-select: none`。

## 三、P1

### P1-1 `raiseAlarm()` 按 code 去重导致 E-108 三种语义错并，且「热泵供热禁除湿」永不清除

- **证据**：`hmi/js/data.js:82-102` 的 `raiseAlarm()` 用 `AHU.alarms.find(a => a.code === code)` 唯一匹配，命中旧条时只改 `count`/`last`/`active`/`acked`/`latched`，**不改 `name` 与 `level`**；同一 `E-108` 被三处不同语义、不同级别调用：`data.js:247`「冷热对打判据不完整·未判」level 3、`data.js:250`「风侧冷热对打·已关热侧并退除湿」level 2、`data.js:321`「热泵在供热·本时段禁除湿」level 2；`data.js:252-254` 只在 `dualValveTicks < 60` 时 `clearAlarmActive('E-108')`，`data.js:319-322` 触发禁除湿后**没有任何对应的 clear 分支**；`app.js:67-74` 的报警条取 `worst.name`（复用旧条名）。
- **后果**：先发生的 level 3「判据不完整」会占住 E-108，随后真正发生 level 2「风侧冷热对打」时，界面仍显示"判据不完整·未判"，且报警条等级停留在 3；「热泵在供热·禁除湿」一旦触发就永久粘在活动报警里，即使热泵改回制冷、退出除湿也不消失。
- **建议改法**：把三条拆为独立 code（如 `E-108` 判据不完整、`E-109` 风侧对打、`E-111` 热泵供热禁除湿），在 `data.js:319` 的条件不成立分支补 `clearAlarmActive('E-111')`，`data.js:252` 只清 `E-108`/`E-109`。

### P1-2 E-304 多路断线合并显示丢路数，`count` 语义变成持续秒数，复用历史条会重新锁存

- **证据**：`hmi/js/data.js:521-531` 把 `broken` 数组拼成一条 `E-304` 文案交给 `raiseAlarm()`，按 `data.js:87` 的 code 去重只保留首次触发时的 `name`；`data.js:527-528` 的安全默认动作却按 `broken.includes(...)` 每拍实时扩大（冷/热/湿归零）；`data.js:456` 又用同一 code 发不同文案「SPT-101 断线…」；`data.js:89` 每次调用（含 `E-102`/`E-103`/`E-101`/`E-304` 每秒重复调用）都 `old.count++`；`data.js:94` 复用旧条时无条件 `old.latched = o.latched !== false`。
- **后果**：后续新增断线只让计数增长，报警文字与首报时间不变，出现"冷/热/湿已全切安全默认，但报警仍写着只有 supplyTemp 断线"；`count` 变成持续秒数而非故障次数；人工复位过（`latched=false`）的历史条再次触发时被重新锁存。
- **建议改法**：`data.js:521-531` 改为每路断线按 `E-304-<位号>` 独立报警（或给 `raiseAlarm` 增加 `agg:true` 选项，命中时重写 `name` 为当前 `broken.join('/')`）；`data.js:89` 改为仅当 `!old.active` 时 `old.count++`；`data.js:94` 改为 `old.latched = old.latched || (o.latched !== false)`。

### P1-3 `CFG_DRAFT`「应用并生效」缺停机门禁，运行中可绕过组态锁；复制摘要与页面显示两份配置

- **证据**：`hmi/js/app.js:162` 在 `data-cfg` 点击时有 `if (dim && !dim.hot && AHU.mode !== 'OFF')` 门禁，但 `app.js:175-197` 的 `applyBtn.onclick` **没有任何 `AHU.mode` 或 `dim.hot` 校验**，直接 `saveConfig(next)` 并 `CFG_DRAFT = null`；`hmi/js/views.js:6-12` 的 `CFG_DRAFT` 是模块级变量且 `route()`（`app.js:17-25`）不清空，草稿跨路由留存；`hmi/js/views.js:615` 的组态页按 `cfgNow()`（草稿）渲染点位与联锁，`views.js:78` 的主控 chips 和 `views.js:20` 的 `V.has()` 按 `loadConfig()`（已生效）渲染；`app.js:203` 的「复制组态摘要」按 `loadConfig()` 复制已生效组态。
- **后果**：停机时改出草稿、随后切运行、再点「应用并生效」，可在运行中直接落盘更换 I/O 分配与安全联锁集合，绕过 v0.12 自己加的停机锁（评审 P0-6 的目的失效）；同一屏中组态页显示草稿的点位数/联锁清单、主控 chips 显示已生效配置、复制按钮给出已生效配置，现场极易拿草稿点数去交底或误判当前生效配置。至于"中途切路由草稿会不会丢"：**不会丢，反而是跨路由留存且无提示**（`cfg-gate warn` 只在 `views.js:700-707` 的组态页渲染）。
- **建议改法**：① `app.js:175` 开头加 `if (AHU.mode !== 'OFF') return modal('运行中不能应用组态', ..., '知道了', null);`；② `views.js:700` 的草稿警示条同时输出到主控页 chips 旁（`views.js:77`），明确"当前生效组态 / 未应用草稿"；③ `app.js:201-209` 在 `CFG_DRAFT` 非空时拒绝复制并提示先应用或放弃草稿。

### P1-4 模式键亮显只看 `AHU.mode`，不看动态 P0 条件（界面可点但逻辑必拒）

- **证据**：`hmi/js/views.js:46-48` 的 `canStart`/`canStandby` 只判断 `AHU.mode`，`views.js:85` 写"绿色启动=现在可以按"；`hmi/js/app.js:336-356` 的 `blockStart()` 在 `DI('FD101')`、`DI('FRZ101')===false`、`AI('coilTemp')<2`、`DI('LS101')===false` 时拒绝启动并把 `AHU.mode='FAULT'`。
- **后果**：消防/防冻/检修门任一条件成立时，启动/值班键仍亮显可点，点击必被拒并直接跳 FAULT，再叠加 P0-1 死锁；与 v0.12「亮=可执行动作」的设计目标相反。
- **建议改法**：`views.js:46-47` 增加动态安全条件：`const p0Clear = !DI('FD101') && DI('FRZ101') !== false && DI('LS101') !== false && (AI('coilTemp') == null || AI('coilTemp') >= 2); const canStart = (M === 'OFF' || M === 'STANDBY') && p0Clear; const canStandby = (M === 'OFF' || M === 'RUN') && p0Clear;`。

## 四、P2

### P2-1 页脚「真状态」仍是写死，`comm` 与 `age > 3` 永不触发

- **证据**：`hmi/js/app.js:116-128` 依据 `AHU.comm === false` 与 `age > 3` 显示，但 `hmi/js/data.js:6` 初始 `comm: true`、`data.js:174` 每拍 `AHU.lastTick = Date.now()`，全仓库无任何代码把 `AHU.comm` 置 `false`。
- **建议改法**：`data.js:173-174` 增加采集超时判定（如 `Date.now() - AHU.lastTick > 3000` 时 `AHU.comm = false`），并在 `app.js:263-274` 的演示注入加一个 `comm` 断线开关，才能验证页脚真状态。

### P2-2 settings 页模式矩阵、消毒键、`modeName()` 与主控不一致

- **证据**：`hmi/js/views.js:804-809` 的 settings 页三键无 `disabled`，与 `views.js:70-73` 的矩阵不一致；`views.js:918` 的 `modeName()` 缺 `PURGE`（显示原始字符串 `PURGE`）；`views.js:73` 在 `M === 'SANITIZE'` 时消毒键 enabled，点击后被 `app.js:298` 的 `if (mode === AHU.mode) return` 静默吞掉；`data.js:165` 的 `put('ozone', ...)` 用两次不同的 `Math.random()` 分别做 `>0` 判断与 `Math.max` 赋值，判断与写值不一致。
- **建议改法**：settings 页复用 `masterLeft()` 的 `canStart/canStandby/canStop`；`modeName()` 补 `PURGE:'排残中'`；`views.js:73` 去掉 `|| M === 'SANITIZE'`；`data.js:165` 先算一次 `const raw = pv.ozonePpm + (Math.random()-0.5)*0.04; put('ozone', Math.max(0, raw));`。

## 五、对 Issue #12 五个新增疑点的逐条回答

| 疑点 | 结论 | 落点 |
|---|---|---|
| `uiBusy()` 是否覆盖长按 1 s 全程？触摸 `pointerleave` 会不会提前解除？ | **不按注释工作**：`Math.max` 使抬手后 300 ms 恢复失效，实际冻结 4 s；长按的 `pointerleave` 确实会提前解除（无 `setPointerCapture`） | P0-3 |
| `raiseAlarm()` 去重是 `code + name` 还是 `code`？E-304 / E-108 会不会漏报或错并？ | 实现是**纯 code 去重**，不是 `code + name`，也没有 `agg:true`；E-108 三义错并 + 禁除湿粘滞，E-304 多路丢路数 | P1-1、P1-2 |
| `masterLeft()` 六态×三键与 `setMode()` 是否一致？ | 静态模式矩阵一致，但**FAULT 复位后全锁死**（界面比逻辑更严），且**未同步动态 P0 条件**（界面比逻辑更松），settings 页又完全无矩阵 | P0-1、P1-4、P2-2 |
| 组态草稿是否误导当前配置？切路由会不会丢草稿？ | 会误导（同屏三份配置口径）；**不会丢，反而跨路由留存且无提示**；且「应用」缺停机门禁可绕过组态锁 | P1-3 |
| 臭氧断线时排残计时会不会误判达标？ | **会**：放行读 `pv.ozonePpm` 模型值不读 `AI('ozone')`，且退出 PURGE 后断线连"浓度未知·禁止进入"都隐藏 | P0-2 |

## 六、ds 上一轮三条裁决在 v0.12 的自查（盲审阶段仅按执行体判断，未读 ds 文件）

1. **DI 只读边界**：`hmi/js/data.js:27-29,78-79` 定义了 `DI()`/`AI()` 只读入口，业务层确实只经 `DI()`/`AI()` 读；`AHU.hw` 的写入仅在 `app.js:269-271` 的演示注入分支。**仍成立**，但 `app.js:271` 的 `else AHU.hw[k] = !AHU.hw[k]` 是通用写，若将来新增 `data-inject` 键会绕过白名单，建议改成显式白名单。
2. **硬接线**：`hmi/js/app.js:453-455` 注明急停真机由安全继电器直断 KM-101，`config.js:642-646` 的 `HARDWIRE_PENDING` 列出四条待施工硬接线；`views.js:74` 主控急停改为"软停·长按 1 s"描边按钮。**仍成立**，界面已不再把软停冒充真急停，但 P0-3 的触摸长按可靠性未解决。
3. **采集失效安全**：`data.js:41,149-150,453-457` 对 `coilTemp` 断线已切冷/热/湿归零并报 E-304；`evaluateAlarms()`（`data.js:521-531`）对 `AI_KEYS` 断线已做安全默认。**部分成立**：`ozone` 通道未纳入 `AI_KEYS`、排残放行仍读模型值，见 P0-2；`AHU.comm` 与 `age>3` 仍是死代码，见 P2-1。

---

## 七、追加意见（写完上述结论后才读他人文件，本段只追加、不改上文）

已读 `docs/裁决-r1-ds.md`、`docs/审查-r1-ds.md`、`docs/审查-界面-claude.md`（`docs/审查-r2-ds.md` 尚不存在，ds 本轮未交卷）。

1. **ds r1 三条裁决在 v0.12 的闭环核对（与上文第六节盲审自查一致，并补充对账）**：
   - `docs/裁决-r1-ds.md:9` 要求「采集层输出 `const` 只读 DI 快照，业务层无 DI 写接口」，v0.12 `data.js:27-29,78-79` 已建立 `DI()/AI()` 只读入口，业务层无 `AHU.hw` 赋值，仅 `app.js:269-271` 演示注入写；但 `app.js:271` 的 `else AHU.hw[k] = !AHU.hw[k]` 是无白名单的通用写，见上文第六节第 1 条。
   - `docs/裁决-r1-ds.md:20` 的四条硬接线定论在 v0.12 得到界面侧配合（`app.js:453-455` 注释、`views.js:74` 软停改描边、`config.js:642-646` `HARDWIRE_PENDING`），但 P0-3 的触摸长按可靠性仍是待修项。
   - `docs/裁决-r1-ds.md:11,32` 要求「E-304 断线判据 + 安全默认 + 按 `code+active` 去重、可再触发」，v0.12 `data.js:82-102` 实际是**纯 code 去重**（`data.js:87`），且 `old.count` 每秒递增、`old.latched` 被重新置 true，与 ds 裁决的 `code+active` 口径不符；实测值安全默认在 `coilTemp` 上已做（`data.js:453-457`），但臭氧通道未纳入（P0-2）、`data.js:527` 的 `out_cool()` 把 `heatValve` 一起归零与 L-07「防冻期间不停热水阀」存在交叉条件未仲裁（若 `coilTemp` 断线同时 `FRZ101` 断开，安全默认归零热水阀会冻裂盘管，应优先保热水阀/投循环泵或硬接线兜底）。
2. **对 `docs/审查-界面-claude.md` v0.12 落点的逐条反驳**（均已在上文给出证据，此处只列对照）：
   - `:11` 称「`pointerup` 后 300 ms 恢复」→ `app.js:293` 用 `Math.max`，实际 4 s 冻结（P0-3）。
   - `:12` 称「断线→浓度未知·禁止进入」→ `app.js:83` 在退出 PURGE 后隐藏臭氧条；`data.js:387` 放行读 `pv.ozonePpm` 模型值（P0-2）。
   - `:13` 称「FAULT 启动置灰，先去报警页复位」→ 复位不改 `AHU.mode`，三键全锁死（P0-1）。
   - `:16` 称「应用前跑 `configConflicts`」→ 漏了 `applyBtn` 无停机门禁（P1-3）。
   - `:17` 称「页脚改由 `AHU.comm`、`lastTick` 驱动」→ `AHU.comm` 全代码无写入点（P2-1）。
   - `:52` 结论「现在可以进入界面确认 → 写固件」**不成立**：P0-1/P0-2/P0-3 必须先修。

---

## 八、v0.13 复核（执行器/现场视角 · 回应 Issue #12 豆包 01:33 追加要求）

复核对象：`PR #13`（`fix/r2-ds`，v0.13 改动，基线 `ff4fbd7`），行号按 PR #13 文件实际行号。视角：执行器与现场处置，不重复 ds 的 Q1–Q6。**本节新增 P0 = 2 / P1 = 3 / P2 = 1**，上文对 v0.12 的结论不修改。

### 逐条回答 5 个重点问题

#### 1. `allowedFrom()` 锁死 SANITIZE/PURGE 的 stop —— 是新的 P0 安全死角，且急停与排残在硬件上互相矛盾

- **证据**：`hmi/js/data.js:158-166` 的 `allowedFrom()` 对 `mode === 'SANITIZE' || mode === 'PURGE'` 直接 `return false`（`stop` 也在内）；`views.js:47-49` 三键全禁；`app.js:305-308` 逻辑层同表拒绝（`mode !== 'OFF'` 分支），`app.js:315-318` 对 PURGE 无条件拦任何切换。唯一出口 `doEstop()`（`app.js:466-487`）在已投臭氧或排残中**只转 PURGE，不退出 PURGE**。
- **更致命的执行器矛盾**：`app.js:463-465` 与 `docs/裁决-r1-ds.md:20` 规定真机急停由安全继电器 13/14 直断 KM-101 线圈（风机失电停），而排残 `data.js:182` 要求风机 50 Hz 才有换气动力（`out.vfd = 50`、`pv.airflow` 由频率推导）。现场臭氧泄漏时操作员按下硬急停 → 风机停、排残动力同时消失 → 而 `allowedFrom()` 又不许转 OFF 或任何其它受控状态，臭氧滞留在洁净区/风管内，无退出路径。
- **改法**：① `allowedFrom()` 对 SANITIZE/PURGE 放开受控排残出口：`if (mode === 'SANITIZE' || mode === 'PURGE') return key === 'stop';`，并新增 `abortToPurge()`：SANITIZE 中按「停止/强制排残」立即 `AHU.ozone.on=false`、转 PURGE、新风/排风阀全开、风机 50 Hz，保持门禁锁定；② PURGE 中允许转 OFF 的条件必须是 `AI('ozone') != null && AI('ozone') < 0.1` 连续 5 拍，否则只给「保持排残」不许停排风；③ 电气侧把排残风机旁路或排风动力与 KM-101 急停链的关系写进验收单（急停后由消防/事故排风系统承担），不允许「停风机=停排残」而无替代排风。

#### 2. `实测连续 5 拍 <0.1 ppm` 遇传感器漂移（0.11~0.12 ppm）会永久停在 PURGE，需要兜底但不是自动放行

- **证据**：`data.js:415-425`，`AHU.ozone.okT` 仅在 `ozM != null && ozM < 0.1` 累加否则清零；`remain` 到 0 后没有任何超时分支；`app.js:315-318` 与 `views.js:47-49` 禁止一切模式切换。零点漂移长期 0.11~0.12 ppm 时机组**无限期卡在 PURGE**，生产停机且无人工干预入口。
- **改法**：① 30 min 排残计时到点仍 ≥0.1 ppm → 报 E-105「排残超时·浓度未达标」，进入**延长排残**（每 5 min 提示），而不是放行；② 给工程师「强制停机但门禁保持锁定」出口：转 OFF 时门禁 DO 仍锁、`oz-strip` 常驻「未达标·禁止进入」，直到实测 <0.1 ppm 或人工持便携仪复测签字复位；③ **不设几小时后自动放行**——那会直接违背 ds r1「安全判据只用实测值」；可设延长排残上限 2 h → 转 FAULT + E-105 锁门禁，人工复测后才可复位。

#### 3. FAULT 自动退回 OFF 的出口是死代码；且持续故障下条件永不成立

- **证据**：`data.js:126-130` 的 `resetAllAlarms()` 里新增 `if (AHU.mode === 'FAULT' && !AHU.alarms.some(a => a.active)) { AHU.mode = 'OFF'; ... }`，但**全仓 grep `resetAllAlarms` 只有定义、0 个调用点**；`views.js:572-606` 的报警页只有逐条 `[data-reset]`（且仅 `a.latched && !a.active` 时显示），没有全复位按钮。另一方面，若 VFD 故障持续，`data.js:517-524` 每拍 `raiseAlarm('E-101', ...)` 使 E-101 始终 `active:true`，`!AHU.alarms.some(a => a.active)` 为 false，即便调用也退不回 OFF；若故障瞬态抖动，则复位→OFF→下一拍再 FAULT，产生抖动。
- **改法**：① 在报警页加 `data-reset-all` 按钮绑定 `resetAllAlarms()`，或在 `resetAlarm()`（单条复位，`data.js:117-124`）同样加 `FAULT` 全清后回 OFF 判断；② 对安全类 FAULT（E-101/E-102/E-103）改为「故障物理消失且延时 3 s 确认 → 允许人工点『复位并停机』」，不做无条件自动退回；③ 对 E-101 加 3 s 去抖，避免瞬态抖动来回跳 FAULT。

#### 4. E-304 的 `detail` 聚合条目不会丢 `acked/latched`，但 `active` 期间的确认语义需明确

- **证据**：`data.js:90-110`，命中聚合条目时先执行 `old.detail` / `old.name` 更新，随后 `if (old.active) return false;`（`:100`）**直接返回**，不触碰 `acked`/`latched`；只有 `old.active === false`（曾 `clear('E-304')` 清 active、保留 latched 待复位）且再次断线时才执行 `:102-103` 的 `old.acked=false; old.latched=o.latched!==false`，属于合理的"再触发"。`o.detail || old.detail` 在 detail 为空串时保留旧值，不会误清空；界面 `views.js:578` 直接用 `a.name` 展示当前断线集合，无明细丢失。
- **结论**：**本问不成立——不会覆盖丢确认状态**。附带 P2：`detail` 字段从未在界面渲染，属冗余字段；`resetAlarm(code)`（`data.js:117-124`）按 code 复位会一次清掉所有同 code 事件，未来若 E-304 拆成按位号独立报警需改按 `key` 复位。

#### 5. `startBlockReason()` 与 `blockStart()` 目前判据一致，但界面仍"亮着可点"，且两处分离必然走偏

- **证据**：`data.js:149-155` 与 `app.js:349-367` 当前都判三条（`DI('FD101')`、`DI('FRZ101')===false || AI('coilTemp')<2`、`DI('LS101')===false`），字面一致；但 `views.js:47` 的 `canStart`/`canStandby` **只看 `allowedFrom()`，不看 `startBlockReason()`**，所以消防/防冻/检修门条件成立时启动键仍亮绿可点，拒因只塞进 `title="${faultTip}"`（`views.js:72`），手机端不显示 title；点击后 `blockStart()` 才拒绝并把 `AHU.mode='FAULT'`（消防分支）。两处判据分别维护，未来改一处必走偏。
- **改法**：把 `blockStart()` 的判据收敛为单一函数 `startBlockReason()` 的返回值分支，`views.js:47-48` 的 `canStart`/`canStandby` 增加 `!startBlockReason()`；拒因已在 `master-hint`（`views.js:87`）显示，再让按钮同步 disabled，消灭"亮着可点但必拒"。

### v0.13 新引入/未闭环的其它问题

- **P0-13-1  faults/PURGE 出口双重锁死**：`allowedFrom()` 全锁 + `resetAllAlarms()` 零调用点（详见第 1、3 问），现场在消毒/排残/故障三种状态下均没有受控退出路径；这是 v0.13 相对 v0.12 新加的结构性死角。
- **P1-13-1 `SAFE_WORDS` 关键词升级阻断过于脆弱**：`config.js:164-168` 用 `['联锁','急停','消防','防冻','安全','硬接线','门禁']` 对 `text + why` 做子串匹配，把提示级一律升 `block`。文案改一个字即可能从阻断掉回提示；且无关冲突也会被误升。改为按显式冲突 ID 集合升级（如 `SAFE_CONFLICT_IDS`），不要靠中文关键词扫描。
- **P1-13-2 `E-108` 第三、第四处仍按 name 兜底且无清除**：`data.js:278,281` 给了 `E-108|blind` / `E-108|air`，但 `data.js:352`「热泵在供热·本时段禁除湿」与 `app.js:256`「热泵模式改为…当日锁定」仍无 `opts.key`，退回 `code+'|'+name`；且 `data.js:284` 的 `clearAlarmActive('E-108')` 按 code 会误清其它两个事件，而禁除湿触发后仍无对应 clear 分支。补 `{ key: 'E-108|hp' }` 与 `{ key: 'E-108|lock' }`，把 `clearAlarmActive` 改为按 key 清。
- **P2-13-1 `uiBusy()` 指针捕获仍未加**：`app.js:295-298` 已修 `Math.max`（抬手 300 ms 恢复），但 `pointerdown` 仍捕获 document 全部指针，且 `app.js:482-488` 的 `bindLongPress` 仍用 `pointerleave` 清 hold、无 `setPointerCapture`，触摸端长按急停仍存在滑出取消风险（见上文 P0-3 的建议改法）。

### 对 PR #13 的裁决

`VERDICT: CHANGES`。ds 卷的 P0（臭氧断线 P0）与四条 P1 在 v0.13 已按执行体落地，但 v0.13 自身引入两处 P0 现场死角（`allowedFrom()` 锁死消毒/排残退出 + `resetAllAlarms()` 零调用点导致 FAULT 出口失效），以及排残超时无兜底、安全冲突关键词升级脆弱等问题。建议先补第 1、3 问的受控出口，再合并 PR #13。
