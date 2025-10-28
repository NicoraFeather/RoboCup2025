ps:之前用天问模块的时候不会用串口接收命令，所以就临时用三个GPIO传输消息，后来也没有改，但是在程序烧录的时候引脚电平不是理想的初始状态，比较唐，
之后可以改一下
整体工程量其实还可以，对于嵌入式来说，手敲的总计2500行左右

## 使用的模块
- STM32通用主板(版本随意，原理图一样)
- 大疆板与C610电调、M2006电机(版本随意)
- 天问五幺开发板(链接：<a href="https://detail.tmall.com/item.htm?ali_refid=a3_430673_1006%3A2196948685%3AH%3Ar5xNcdd4Z9koCnFpnoJ9Nw%3D%3D%3Aeb539dcafdf1bcccdc7ef0ca6f63814d&ali_trackid=282_eb539dcafdf1bcccdc7ef0ca6f63814d&id=864176824065&mi_id=00000_JzDNKMc--JNggFHxPZ_mfFs7gPHCzSj2ofLADbCBg&mm_sceneid=1_0_7227879064_0&priceTId=2147866f17616386735553957e0efc&skuId=5708142636962&spm=a21n57.sem.item.3&utparam=%7B%22aplus_abtest%22%3A%22728bcff5bbefac10b874c4b04da72e0c%22%7D&xxc=ad_ztc">ASRPRO开发板-4M</a>
- DT35驱动板V2.1(固件更改过了，分支需要变一下)
- 一拖四串口受控超声波模块(<a href="https://item.taobao.com/item.htm?id=682934979581&mi_id=0000CRTzjTiovoOIVDeSKezbVdwzOxstBHwdIrWvmh8mmSg&spm=tbpc.boughtlist.suborder_itemtitle.1.1ea42e8d29dHUs">一拖四，UART受控</a>)
- 24V蠕动泵(链接:<a href="https://item.taobao.com/item.htm?ali_refid=a3_430673_1006%3A1109399445%3AN%3A32zA6PLct61LiX0yEvm0Vupc8WDLgwq3%3A1228f9bc5372523fd62afad403638f48&ali_trackid=1_1228f9bc5372523fd62afad403638f48&id=12700912961&mi_id=0000rQ5u_ZOFDq0QgpXRd_-axiGeK0ZsCtswYogPoxn3_4M&mm_sceneid=1_0_25599363_0&priceTId=2150479c17616451304551121e1103&skuId=4965506200349&spm=a21n57.sem.item.81&utparam=%7B%22aplus_abtest%22%3A%223ae2f40b3d1bc66a066555a853d0d813%22%7D&xxc=ad_ztc">注意是24V</a>)
- 陶晶驰串口屏(4.3英寸)
- 继电器


## 引脚说明

- uart1:与串口屏通信
- uart2:与上位机通信
- uart3:与大疆板通信
- uart5:与超声波模块通信
- uart4:直接连接调试器，逻辑与uart2基本一致，但会有额外调试消息
- can1:接受DT35消息；发送超声波消息
- Speak_0_Pin:F3-->PA3
- Speak_1_Pin:F4-->PA5
- Speak_2_Pin:F5-->PA6
- Relay_L_Pin:F
- Relay_R_Pin:F

## 通讯结构
1. **上位机 ↔ STM32（UART2）**  
   上位机下发指令：  
   ‑ 发送干旱等级并显示到串口屏  
   ‑ 控制浇水机构伸缩  
   ‑ 启停水泵  
   ‑ 触发语音播报  
   STM32 通过同一串口返回执行结果或状态报文。

2. **STM32 ↔ 串口屏（UART1）**  
   STM32 将实时获取到的土壤干旱等级数据发送给串口屏。

3. **STM32 ↔ 大疆板（UART3）**  
   STM32 发送齿轮伸缩指令，驱动浇水机构的机械臂完成前后位移。

4. **STM32 ↔ 超声波模块（UART5） → CAN1**  
   STM32 通过 UART5 获取超声波测距数据，随后打包至 CAN1 总线，供上位机读取。

5. **STM32 ↔ DT35 驱动板（CAN1）**  
   STM32 监听 DT35 发布的距离信息，据此决策并控制浇水机构伸缩。

6. **STM32 → 水泵（GPIO + 继电器）**  
   STM32 直接驱动 GPIO，经继电器控制水泵通断。

7. **STM32 → 语音播报（3 路 GPIO → 天问五幺开发板）**  
   STM32 通过 3 条 GPIO 输出编码，触发天问五幺开发板播放对应语音片段。

### 通讯结构mermaid流程图
```mermaid
%% --------------- 业务逻辑总览 -----------------
graph TD
    subgraph 上位机
        PC[上位机]
    end

    subgraph STM32
        CORE[STM32 主控]
    end

    subgraph 外设/执行机构
        SCR[串口屏]
        DJI[大疆板<BR>齿轮伸缩]
        PUMP[水泵<BR>继电器]
        VOICE[天问五幺<BR>语音播报]
        US[超声波模块]
        DT35[DT35 驱动板<BR>距离传感器]
    end

    %% UART2 指令通道
    PC <-.UART2指令/响应.-> CORE

    %% UART1 显示干旱
    CORE --UART1--> SCR

    %% UART3 控制齿轮
    CORE --UART3--> DJI

    %% UART5 获取超声 → CAN1 供上位机
    US --UART5--> CORE
    CORE --CAN1--> PC

    %% CAN1 获取 DT35 距离
    DT35 --CAN1--> CORE

    %% GPIO 控制水泵
    CORE --2×GPIO--> PUMP

    %% 3×GPIO 控制语音
    CORE --3×GPIO--> VOICE
```

## 上位机通讯协议
https://bupt-robotteam.feishu.cn/docx/GFKjdEaLaoH9PZxXHRhcclyWnlb

## 代码结构
1. CubeMX 配置
   - 主频 128 MHz
   - 启用 TIM6，2 ms 周期中断
   - 5 路 UART（其中 3 路使用 DMA）
   - 1 路 CAN（开 RX / TX 中断）
   - 5 个 GPIO

2. 启动流程
   1. MX 外设初始化
   2. 复位串口屏、喇叭
   3. 开启 UART 空闲中断
   4. 初始化大疆板（发送多圈位置环命令）
   5. 开启 CAN 邮箱空中断
   6. 初始化超声波模块（Modbus 配置自动输出）
   7. 启动 TIM6 中断 → 进入主循环

3. 主循环  
   轮询任务标志位并执行对应任务

4. 中断回调
   - TIM6 2 ms：把超声波缓存数据写入 CAN 软件 FIFO，并触发 CAN 发送中断
   - UART5 空闲：调试打印
   - UART2 空闲：解析上位机指令 → 设置任务标志
   - CAN RX：解析 DT35 距离数据 → 存入缓存，供齿条伸缩控制使用


```mermaid
flowchart TD
   A["CubeMX 配置\n128 MHz / TIM6 2 ms\n4UART(2DMA) / 1×CAN / 5×GPIO"] --> B[MX 外设初始化]
    B --> C[复位串口屏 & 喇叭]
    C --> D[开启 UART 空闲中断]
    D --> E[初始化大疆板\n发送多圈位置环命令]
    E --> F[开启 CAN 邮箱空中断]
    F --> G[初始化超声波模块\nModbus 自动输出]
    G --> H[启动 TIM6 中断]
    H --> I[主循环\n轮询任务标志并执行]

    subgraph 中断回调
        J[TIM6 2 ms] -->|超声波缓存→CAN FIFO| K[触发 CAN 发送]
        L[UART5 空闲] --> M[调试打印]
        N[UART2 空闲] --> O[解析上位机指令\n设置任务标志]
        P[CAN RX] --> Q[解析 DT35 距离\n存缓存供伸缩]
    end
```

## 主要文件说明
- ASRPRO.c/h: 天问五幺语音模块驱动
- C610.c/h: 大疆板驱动
- callback.c/h: 各种中断回调函数
- can_fifo.c/h: CAN软件FIFO
- irrigation.c/h: 浇水机构控制
- pid.c/h: PID控制器，本来用来控制齿轮位置的，但是不好调，就直接用大疆板
- scr_control.c/h: 屏幕控制
- uart_command.c/h: 上位机指令解析
- ultrasonic.c/h: 超声波模块驱动
- crcLib.c/h: CRC校验

## 宏定义说明
CHANGE_JUG：定义后则会进行蠕动泵初始化，将水充满水管
modbus：定义后则可通过UART2向UART5转发数据，并回传数据，方便进行modbus调试
debug：定义后则会在串口2打印调试信息

可以在cmake中添加宏定义
```cmake
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
        #modbus
        debug
)
```
## 其他
注意天问开发板上电的时候会默认播放引脚全是低电平对应的语音，尽管单片机已经拉高了引脚，这就是使用GPIO控制的坏处（虽然我们正好利用了它上电复位的特性就是了） ，
不用UART的原因仅仅是刚用这块开发板的时候不会

## 经过测试后发现的问题
1. 目前有一个错误，不清楚是上位机还是下位机的问题，这个问题无法稳定复现
表现为：上位机识别到了干旱信息板但是下位机的屏幕显示为000000，且浇水的时候只执行“轻微干旱“
大概率是上位机的问题，尽管已经尝试修复，但是不能保证完全一致
2. 目前有概率出现A区只浇5个的情况，不能稳定复现，不清楚是上位机还是下位机的问题2. 目前有概率出现A区只浇5个的情况，不能稳定复现，不清楚是上位机还是下位机的问题
3. 特别注意，下一届逻辑要改一下，在比赛的时候会要求播报参赛队信息，这应当由上位机发起，而不是在单片机复位的时候发起，比赛开始后其实已经不能按复位键了，我们是在示意裁判开始前就复位并播报了，本次裁判没有追究，但不代表不会追究