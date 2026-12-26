# D3 组态矩阵查漏（`hmi/js/config.js`，基线 `main @ 34da520`）

核查范围：12 个维度 / 36 个选项、`computeConfig()`（`config.js:494-526`）、`configConflicts()`（`config.js:545-590`）与 `docs/控制方案.md` §14。

---

## D3.1 维度缺漏

### 必须补的 4 个维度（编号 C-13~C-16）

| 编号 | 维度 | 为什么必须补 | 选项与每选项点位增量（AI/AO/DI/DO） |
|---|---|---|---|
| **C-13** | 防冻方式 | L-07 / E-102 是 C 类零执行体安全联锁（盘管冻裂单次 3~5 万），但当前 12 维完全没有防冻维度，导致组态页「启用联锁」里既没有防冻、`L-06 防冻` 还串了号（见 D3.2）。防冻方式直接决定循环泵、新风阀关断、热水阀是否保持，点位差异大，不配置就没法写固件联锁清单 | ① `热水盘管循环泵`（默认）：`+1 AI / +0 AO / +1 DI / +1 DO`（SPT-101、FRZ-101、循环泵 DO；新风阀关断并入 FV-101 逻辑）<br>② `电伴热 + 防冻开关`：`+1 AI / +0 AO / +1 DI / +1 DO`（SPT-101、FRZ-101、伴热 DO）<br>③ `乙二醇溶液（无泵）`：`+1 AI / +0 AO / +1 DI / +0 DO`（SPT-101、防冻开关 DI）<br>④ `无防冻（停机放水）`：`0/0/0/0`，**必须判阻断级**并写进验收单由谁承担冻裂风险 |
| **C-14** | 排风热回收 | 影响新风/排风阀逻辑、过滤器阻力、洁净区交叉污染；洁净室排风若带臭氧或残留污染物，热回收段会把污染串回新风，必须配置旁通与压差联锁 | ① `无`（默认）：`0/0/0/0`<br>② `板式显热`：`+2 AI / +0 AO / +1 DI / +1 DO`（新风/排风出口温度、交叉污染压差报警、旁通阀 DO）<br>③ `转轮全热`：`+2 AI / +0 AO / +2 DI / +2 DO`（温度×2、转轮运行与故障 DI、转轮与旁通 DO）；**必须新增阻断冲突「转轮全热 + 臭氧消毒」**（臭氧腐蚀吸附剂并串风） |
| **C-15** | 机组容量 / 风量档位 | 当前写死 18000 m³/h、600 m³、43 Hz、64.5 kW 再热、25 次/h；换容量后换气次数、再热功率、风机频率、盘管排数、配电全部要重算。这是「通用平台」的地基，其他 12 维的点位与阈值都挂在它上面 | ① `10000 m³/h（120 m²）`：`0/0/0/0`（阈值改为 6000 m³/h、再热按湿平衡重算）<br>② `18000 m³/h（200 m²，默认）`：`0/0/0/0`<br>③ `30000 m³/h（350 m²）`：`+1 AI / +0 AO / +0 DI / +2 DO`（风量计、再热分级由 3 级增至 5 级；风机改变频须联动 `vfdMode`） |
| **C-16** | 分区多房间 / 多压差回路 | 当前只有 PDT-101 单点、单房间 +10 Pa；多房间时每区都要独立压差测点与回风/排风阀，L-10/L-11/L-12 要按区复制，门禁与消毒排残也要按区算。不声明这一维，用户会误以为平台支持多区 | ① `单区单压差（默认）`：`0/0/0/0`<br>② `两区独立压差`：`+1 AI / +2 AO / +1 DI / +0 DO`（第 2 区 PDT-102、FV-102B/FV-103B、区门磁）<br>③ `三~四区独立压差`：`+2~3 AI / +4~6 AO / +2~3 DI / +0 DO`，并新增「任一区负压转 FAULT」联锁 |

### 你列的候选里，这 4 个不建议单列

| 候选 | 判断 | 理由 |
|---|---|---|
| 值班风机 | 已有 | `vfdMode` + `sp.vfdStandby`（`data.js:7,81`）+ §5 值班 25 Hz 已覆盖，单列会与风机维度重复 |
| 双风机冗余 | 暂不进 12 维 | 属于「机组台数 / 并联冗余」而非单台选型，需要独立的风量平衡、故障切机与压差再整定，当前单机模型不支持；可列为二期扩展维度 |
| 新风预处理段 | 并入 C-13 | 预热/预冷盘管本质是防冻与新风处理策略，放在 C-13 防冻方式和冷源维度里更合适，单列会产生与 TV-101/TV-102 重叠的 AO |
| 消声段 | 不进组态 | 纯风管部件，**不改 I/O、不改安全联锁集合**，只影响风机静压余量；应在风量选型表注明阻力，而不是占一个组态维度 |

---

## D3.2 点位增量核账（逐条核 36 个选项）

记法：`points` = `config.js` 声明的增量；`pointList` = 同选项列出的实际点位清单。**错账 12 项**，另有跨维度重复计数与位号撞车两组系统性问题。

### 用户点名的四项（重点核对）

| 选项 | 声明增量 | 实际清单 | 结论 |
|---|---|---|---|
| `coldSource.dx`（`config.js:31-39`） | `AI:3 AO:1 DI:3 DO:2` | TT-201 / LP-101 / HP-101（AI 3）、DX 能力需求 AO 1、压缩机运行/故障 DI×2、四通阀 DO 1 | **DI 多算 1、DO 多算 1**（清单只有 DI×2、DO×1）。另 `risk` 写「防结霜强制融霜」，但融霜判据与执行器没进点位；取消 TV-101 后 `base.AO=4` 未扣 1，DX 组态 AO 总数虚高 1。建议 `AI:3 AO:1 DI:2 DO:1` 并按是否含融霜四通阀决定 DO 是否 +1 |
| `dehum.desiccant`（`config.js:205-213`） | `AI:3 AO:1 DI:2 DO:3` | 再生温度 AI×2、转轮前后压差 AI（AI 3）、转轮电机 DO、再生加热 DO、再生风机 DO（DO 3）、**转轮故障 DI（仅 1 个 DI）** | **你的怀疑成立：DI 少算 1**。`R-19 转轮停转禁投再生` 需要「转轮运行反馈 DI」，`R-20 再生超温禁加热` 需要再生风机状态/超温接点；现有 1 个「转轮故障 DI」无法支撑这两条联锁。建议补 `再生风机运行反馈 DI` 与 `转轮转速/运行反馈 DI`，改 `AI:3 AO:1 DI:3~4 DO:3` |
| `coldSource.hp`（`config.js:42-50`） | `AI:2 AO:0 DI:3 DO:2` | TT-201/202 AI×2、HP-01 运行/故障 DI×2、四通阀模式反馈 DI、模式切换 DO、循环泵 DO | **账面一致**。但 `base.AO=4` 仍含 TV-102 热水阀，热泵单供时若不再经 TV-102 应扣减；且 `interlock.on` 同时挂 L-31/L-32/L-35 而 `heatSource` 仍可选市政供热（靠阻断冲突兜底），逻辑靠冲突检测而非点位本身 |
| `vfdMode.vfd_dp`（`config.js:243-251`） | `AI:2 AO:1 DI:3 DO:1` | PDT-102 送风静压 AI、风机电流 AI（AI 2）、变频器运行/故障/远程 DI×3、变频器给定 AO 或 RS485（AO 1）、**无 DO** | **DO 多算 1**；「AO 或 RS485」二选一却同时计 AO，未明确时按最高计也不该再计 DO。另 PDT-102 与 `base.AI:6` 的 PT-101 送风静压功能重复；按 §14.4「通讯不得作安全联锁唯一判据」，还必须单列 1 个**风机运行反馈硬接线 DI** 供 L-09 使用。建议 `AI:1 AO:1（或 0，走 RS485）DI:4 DO:0` |

### 其余 32 个选项逐条核账

| 维度·选项 | 声明 | 清单实数 | 结论 |
|---|---|---|---|
| `coldSource.central_chw`（`config.js:9-17`） | `AI:2 AO:0 DI:2 DO:0` | TT-201、TT-202、**PS-101** 共 AI 3；FS-101 DI 1 | **AI 少算 1、DI 多算 1**（注释「PS-101 并入 AI」但未改数字）。应 `AI:3 DI:1` |
| `coldSource.module_chiller`（`config.js:20-28`） | `AI:3 AO:0 DI:4 DO:2` | AI×2；FS-101 DI 1 + CH-01~03 运行/故障 DI×4 = DI 5；水泵 DO×2 | **AI 多算 1、DI 少算 1**。应 `AI:2 DI:5` |
| `heatSource.district_hw`（`config.js:58-66`） | `AI:2 AO:0 DI:1 DO:0` | TT-203/204、供热季允许 DI | 一致 |
| `heatSource.boiler`（`config.js:69-77`） | `AI:3 AO:0 DI:3 DO:1` | TT-203/204/205、DI×3、DO×1 | 一致 |
| `heatSource.steam_hx`（`config.js:80-88`） | `AI:3 AO:0 DI:2 DO:1` | PT-202 + TT-203/204（AI 3）、疏水器温度 DI 1、循环泵 DO 1；`signal` 另写「一次侧蒸汽调节阀 0~10 V」 | **AO 少算 1**（与自身 `signal` 矛盾）、**DI 少算 1**（第 2 个 DI 未点名）。应 `AI:3 AO:1 DI:2 DO:1` 并点名超压保护 DI |
| `heatSource.electric`（`config.js:91-99`） | `AI:1 AO:0 DI:2 DO:3` | TT-203、超温 DI、风机运行反馈 DI、KM-201~203 DO×3 | 本项一致；但「风机运行反馈 DI」与 `vfdMode.fixed` 重复计数 |
| `humidifier.clean_steam`（`config.js:107-115`） | `AI:1 AO:1 DI:0 DO:0` | PT-201、HV-101 蒸汽阀 AO | 本项一致；HV-101 已在 `base.AO` 中，跨维度重复 |
| `humidifier.electrode`（`config.js:118-126`） | `AI:1 AO:1 DI:2 DO:0` | 加湿罐电流 AI、运行/故障 DI×2、加湿量给定 AO | 本项一致；加湿量给定 AO 与 `base.AO` 的 HV-101 重复 |
| `humidifier.wetfilm`（`config.js:129-137`） | `AI:1 AO:0 DI:2 DO:2` | 湿膜后湿度 AI、水位/水泵故障 DI×2、循环泵/补水阀 DO×2 | 本项一致；但未像 `none` 那样扣除取消的 HV-101 AO |
| `humidifier.none`（`config.js:140-148`） | `AI:0 AO:-1 DI:0 DO:0` | 取消 HV-101 AO | 扣除正确；`interlock.off` 漏 `L-06 加湿阀最小开度` |
| `reheat.electric`（`config.js:156-164`） | `AI:1 AO:0 DI:1 DO:3` | TT-204 再热后温度 AI、超温 DI、KM-103~105 DO×3 | 本项一致；但 **TT-204 与 `heatSource.district_hw` 的 TT-204 热水回水温度撞号** |
| `reheat.hp_cond`（`config.js:167-175`） | `AI:2 AO:1 DI:1 DO:0` | TT-206/207、TV-104 三通阀、板换水流开关 DI | 本项一致；但 `R-18 冷凝热不足切电再热` 没有电再热 DO，逻辑悬空 |
| `reheat.hotwater`（`config.js:178-186`） | `AI:2 AO:1 DI:0 DO:0` | TT-205 再热后温度、TV-103 再热阀、热水回水温度 | 本项一致；但 **TT-205 与 `heatSource.boiler` 的 TT-205 锅炉出水撞号** |
| `dehum.coldcoil`（`config.js:194-202`） | `AI:1 AO:0 DI:0 DO:0` | HT-102 回风含湿量（温湿度换算）AI | **AI 多算 1**：HT-102 已在 `base.AI:6` 的回风温湿度里，且含湿量是换算值不是独立 AI |
| `dehum.none`（`config.js:216-224`） | `0/0/0/0` | 无 | 一致；`interlock.off` 写 `L-31` 但 `coldSource` 里同名另一条 `L-31 冷源不可用禁除湿` 未被取消 |
| `vfdMode.fixed`（`config.js:232-240`） | `AI:1 AO:0 DI:2 DO:1` | 风机电流 AI、运行/故障 DI×2、KM-101 DO | 本项一致；KM-101 已在 `base.DO:4`，运行反馈 DI 与 `heatSource.electric` 重复 |
| `vfdMode.vfd_flow`（`config.js:254-262`） | `AI:3 AO:1 DI:3 DO:1` | 风量计/电流/静压 AI×3、DI×3、给定 AO | **DO 多算 1**（清单无 DO）；静压 AI 与 base 的 PT-101 重复 |
| `chillerComm.modbus_rtu`（`config.js:270-278`） | `0/0/0/0` | 不占 I/O，但 `pointList` 写「建议仍保留 1 个总故障干接点 DI 兜底」 | **建议未计入点位**，而 §14.4 原则要求安全联锁必须有硬接线或本机采集，L-34 依赖冷机状态，应计 `DI:1` |
| `chillerComm.bacnet` / `drycontact` / `none`（`config.js:281-312`） | `DI:1` / `DI:6` / `0` | 与清单一致 | 一致 |
| `bms` 三项（`config.js:319-350`） | 全 `0` | 不占 I/O | 一致 |
| `access.drycontact`（`config.js:357-365`） | `DI:1 DO:1` | 门禁锁定状态 DI、锁门指令 DO | 一致；`risk` 建议加的门磁 DI 未计入 |
| `access.none`（`config.js:368-376`） | `0/0/0/0` | 无 | 一致 |
| `filterDP.analog` / `switch`（`config.js:384-403`） | `AI:3` / `DI:3` | 初效/中效/高效 ×3 | 点数一致，但 `interlock.on` 写「E-301~303 堵塞报警」**编码错**：高效是 E-203、E-303 是送风湿度超限 |
| `ozone.yes`（`config.js:411-419`） | `AI:1 AO:1 DI:1 DO:1` | OZ-101 AI、OZ-102 DI、**OZ-103 发生器故障 DI**、DO-07；无 AO 项 | **DI 少算 1**（清单 2 个 DI）、**AO 多算 1**（清单无 AO 项）。应 `AI:1 AO:0 DI:2 DO:1` |
| `ozone.no`（`config.js:422-430`） | `AI:-1 AO:-1 DI:-2 DO:-1` | 删除 OZ-101/102/103 与 DO-07 | 与修正后的 `yes` 不对称（修正后应 `AI:-1 AO:0 DI:-2 DO:-1`） |
| `roles` 两项（`config.js:438-457`） | 全 `0` | 不占 I/O | 一致 |

### 两处系统性问题（比单条错账更影响报价）

1. **基数 `base = { AI:6, AO:4, DI:4, DO:4 }`（`config.js:495`）与方案 §3 的 36 点（AI13/AO7/DI8/DO8）对不上**：base 注释写「四阀；风机与三风阀」，但三台风阀 FV-101/102/103 的 AO 未计入 base（AO 少 3）；DI 4 / DO 4 未点名且与 §3.3/§3.4 的 8 DI / 8 DO 脱节。因此默认组态显示的「46 点」（`views.js:653`）建立在错误基数上。
2. **跨维度位号撞车与重复计数**：TT-204 同时是「热水回水温度」（`heatSource.district_hw`）与「再热后温度」（`reheat.electric`）；TT-205 同时是「锅炉出水」（`heatSource.boiler`）与「再热后温度」（`reheat.hotwater`）；风机运行反馈 DI、KM-101 DO、HV-101 AO、PT-101/PDT-102 静压、HT-102 含湿量均在 base 与选项中重复计。必须先统一全局位号表，再算点位增量。

---

## D3.3 非法组合补漏

### 先纠现有账目：`config.js` 实际只有 13 条，不是 14 条；4 条阻断里 1 条恒假

- `configConflicts()`（`config.js:545-590`）共 **13 次 `add()`**：`block` 4 次（`:550, :553, :559, :571`）、`warn` 9 次。你口头说 14 条 4 阻断，方案 §14.3 写 14 条 3 阻断，三方不一致。
- **`:559` 的阻断条件 `has('reheat', 'none')` 恒为 false**：`reheat` 维度只有 `electric / hp_cond / hotwater` 三个选项，**根本不存在 `none`**，所以「冷水除湿却不配再热」**永远不会触发**——实际能触发的阻断只有 3 条（与 §14.3 一致，但与你说的 4 条不符）。
- **`:556` 的 `has('reheat', 'none') === false` 恒为 true**：只要选「转轮除湿 + 定频风机」就无条件弹提示，与再生热源是否具备无关。
- **`:568`、`:586` 的 `=== false` 写法可读性风险**：`has('dehum','coldcoil') === false` 在 `dehum=none` 时也成立，`has('chillerComm','none') === false` 在 `chillerComm=bacnet/drycontact` 时成立，应改为显式枚举。

### 补漏清单（C-01~C-12）

| 编号 | 组合 | 后果 | 阻断 / 提示 |
|---|---|---|---|
| C-01 | `vfdMode=vfd_dp 或 vfd_flow` + `heatSource=electric 或 reheat=electric`，且无独立风机运行反馈硬接线 DI | R-14「无风禁加热」靠通讯读变频器运行态，违反 §14.4「安全联锁不得以通讯为唯一判据」；通讯一断即电加热干烧 | **阻断** |
| C-02 | `coldSource=central_chw 或 module_chiller` + `chillerComm=none` + `dehum=coldcoil` | L-34 被取消，冷机状态完全不可见，冷水除湿在冷站停机时长期空转，房间湿度爬升 | **阻断** |
| C-03 | `reheat=hp_cond` + `coldSource≠hp`（集中冷冻水 / 模块机 / DX） | 冷凝热回收依赖热泵制冷的 45~50 ℃ 冷凝水，非热泵冷站没有该热源，且 `R-18 切电再热` 无电再热 DO，再热功能悬空 | **阻断** |
| C-04 | `coldSource=hp` + `reheat=hp_cond` + 无电再热备用 DO | 夏季除湿时冷量与冷凝热同源，热泵一停冷凝热立刻消失，10 s 内无备用再热，送风温度跌落 | **阻断** |
| C-05 | `dehum=desiccant` + `ozone=yes`（且无再生排风与新风物理隔离） | 臭氧经再生排风/转轮串入新风洁净区，并腐蚀转轮吸附剂；现有 14 条未覆盖 | **阻断** |
| C-06 | `C-14 排风热回收=转轮全热` + `ozone=yes` | 同上，臭氧串风且腐蚀热回收转轮 | **阻断** |
| C-07 | `humidifier=wetfilm` + `ozone=yes` | 湿膜与臭氧同风管，臭氧加速滤材老化，湿膜又是微生物高风险点，消毒与加湿回路难解耦 | **提示**（必须交底并明确消毒前湿膜处置） |
| C-08 | `vfdMode=vfd_dp` + `filterDP=switch` | 压差回路以静压为反馈，但过滤器只有开关量，无法区分「滤器堵塞」与「风量不足」，变频器会一直顶频率掩盖堵塞 | **提示** |
| C-09 | `heatSource=electric` + `reheat=electric` | 两套电加热共享配电容量与超温保护，R-14/R-15 在程序中均无执行体，需合并核算与硬串保护 | **提示** |
| C-10 | `dehum=desiccant` + `humidifier=clean_steam` | 转轮除湿与纯蒸汽加湿同时作用于含湿量回路，若不解耦会互抢 | **提示** |
| C-11 | `bms=none` + `ozone=yes` + `access=drycontact` | 无上位归档，门禁锁门失败与消毒放行无长期记录，无法追责 | **提示** |
| C-12 | `C-13 防冻方式=无防冻` + `coldSource=central_chw 或 module_chiller` | 冬季盘管冻裂风险（3~5 万/台），必须写明由谁承担并强制停机放水程序 | **阻断** |

另修现有 `config.js` 两条硬 bug：`:559` 补 `reheat` 的 `none` 选项或改判「除湿无再热」，`:556` 改为按再生热源判断而非恒真条件。
