/* 组态层：机型与冷热源可选，选定后自动算出点位增量、联锁增删、通讯对接与施工步骤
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
