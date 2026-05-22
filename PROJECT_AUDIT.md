# PROJECT_AUDIT

## 结论摘要

当前文件夹里有 STM32 工程，但它只是 `platform/Light` 下的 STM32F103C8Tx / STM32F103C8T6 基础工程，不是已经完整配置好 K210 通信、K210 数据解析、二维云台舵机 PWM 的工程。

当前最完整、业务代码最多的工程是 `Car`，但它是 TI MSPM0G3507 工程，不是 STM32 工程。`Car` 里有 UART 接收、数据帧解析、PWM、电机、按键逻辑，但这些内容面向 MSPM0 小车/灰度巡线模块，不是 STM32 + K210 + 二维云台。

## 当前文件夹内发现的工程

### 1. `Car`

- 工程类型：TI MSPM0 / Keil / IAR / GCC / TICLANG 工程
- Keil 工程：
  - `Car/keil/empty_LP_MSPM0G3507_nortos_keil.uvprojx`
  - `Car/keil/empty_LP_MSPM0G3507_nortos_keil.uvoptx`
- TI SysConfig：
  - `Car/empty.syscfg`
- IAR 工程：
  - `Car/iar/empty_LP_MSPM0G3507_nortos_iar.ewp`
  - `Car/iar/empty_LP_MSPM0G3507_nortos_iar.template.eww`
- GCC / TICLANG 工程描述：
  - `Car/gcc/empty_LP_MSPM0G3507_nortos_gcc.projectspec`
  - `Car/ticlang/empty_LP_MSPM0G3507_nortos_ticlang.projectspec`
- 平台判断依据：
  - Keil 工程文件中设备为 `MSPM0G3507`
  - `Car/ti_msp_dl_config.h` 中有 `CONFIG_MSPM0G350X`
  - 使用 TI DriverLib，例如 `DL_UART_Main_*`、`DL_TimerG_*`、`DL_GPIO_*`
- 重要注意：
  - Keil 工程实际包含的入口文件是 `Car/empty.c`
  - 同目录下还有 `Car/main.c`，但 Keil 工程文件没有把它作为主入口加入工程

### 2. `platform/Light`

- 工程类型：STM32CubeMX + Keil MDK-ARM
- CubeMX 工程：
  - `platform/Light/BreathingLight.ioc`
- Keil 工程：
  - `platform/Light/MDK-ARM/BreathingLight.uvprojx`
  - `platform/Light/MDK-ARM/BreathingLight.uvoptx`
- 平台判断依据：
  - `.ioc` 中 `Mcu.CPN=STM32F103C8T6`
  - `.ioc` 中 `Mcu.UserName=STM32F103C8Tx`
  - Keil 工程文件中设备为 `STM32F103C8`
  - 使用 `STM32Cube FW_F1 V1.8.7`
- 具体芯片：
  - STM32F103C8Tx / STM32F103C8T6，LQFP48，STM32F1 系列

### 3. `source` 与 `tools`

- `source` 主要是 TI MSPM0 SDK 源码和示例库，不像当前用户工程主目录。
- `tools` 主要是 TI MSPM0 相关烧录、Keil/IAR、BSL 等工具文件。
- 未发现它们构成独立 STM32 应用工程。

## STM32 工程检查：`platform/Light`

### 关键源码位置

- `main.c`：
  - `platform/Light/Core/Src/main.c`
- `usart.c` / `uart.c`：
  - 未发现独立的 `usart.c` 或 `uart.c`
  - USART1 初始化函数 `MX_USART1_UART_Init()` 直接写在 `platform/Light/Core/Src/main.c`
  - USART1 GPIO 和 NVIC 初始化在 `platform/Light/Core/Src/stm32f1xx_hal_msp.c`
- `tim.c` / `pwm.c`：
  - 未发现独立的 `tim.c` 或 `pwm.c`
  - TIM1 / TIM2 初始化函数 `MX_TIM1_Init()`、`MX_TIM2_Init()` 直接写在 `platform/Light/Core/Src/main.c`
  - PWM 引脚后初始化在 `platform/Light/Core/Src/stm32f1xx_hal_msp.c`
- `gpio.c`：
  - 未发现独立的 `gpio.c`
  - GPIO 初始化函数 `MX_GPIO_Init()` 直接写在 `platform/Light/Core/Src/main.c`
- 中断文件：
  - `platform/Light/Core/Src/stm32f1xx_it.c`
- HAL 配置：
  - `platform/Light/Core/Inc/stm32f1xx_hal_conf.h`

### 使用的库

- 使用 STM32 HAL 库。
- 证据：
  - `HAL_Init()`
  - `HAL_UART_Init()`
  - `HAL_TIM_PWM_Init()`
  - `HAL_GPIO_Init()`
  - `STM32F1xx_HAL_Driver`

## STM32 与 K210 通信检查

### USART / UART 初始化

已配置 USART1：

- 串口：`USART1`
- 初始化函数：`MX_USART1_UART_Init()`
- 波特率：`115200`
- 数据位：8 bit
- 停止位：1
- 校验：无
- 模式：TX/RX
- 硬件流控：无
- 引脚：
  - TX：PA9
  - RX：PA10
- 中断：
  - `.ioc` 中启用了 `USART1_IRQn`
  - `stm32f1xx_hal_msp.c` 中调用了 `HAL_NVIC_EnableIRQ(USART1_IRQn)`
  - `stm32f1xx_it.c` 中存在 `USART1_IRQHandler()`，内部调用 `HAL_UART_IRQHandler(&huart1)`

### 是否已启动接收

没有看到实际启动接收的代码：

- 未发现 `HAL_UART_Receive_IT()`
- 未发现 `HAL_UART_Receive_DMA()`
- 未发现 `HAL_UART_Receive()`
- 未发现 `HAL_UART_RxCpltCallback()`
- 未发现接收缓冲区，例如 `rx_buffer`

因此，虽然 USART1 外设和中断入口已经生成，但应用层没有真正开始接收 K210 数据。

### K210 / 视觉相关内容

在 STM32 工程中未发现明确的 K210 通信内容：

- 未发现 `K210`
- 未发现 `vision`
- 未发现 `camera`
- 未发现 `OpenMV`
- 未发现 `uart_receive`
- 未发现 `#found`
- 未发现有效的 `ex` / `ey` 坐标解析逻辑

结论：STM32 工程还没有配置好与 K210 的应用层通信，只是生成了 USART1 基础外设。

## STM32 是否已有 K210 数据解析代码

没有。

未发现以下内容：

- `#found,ex,ey!` 类似协议解析
- `rx_buffer` 接收缓冲区
- 以 `#` 作为帧头、`!` 作为帧尾的判断
- `ex`、`ey`、坐标、偏差数据解析
- K210 视觉结果结构体或状态变量

## STM32 舵机 PWM 检查

### 已配置的 PWM

STM32 工程中已经有两个 PWM 通道配置：

- TIM1_CH1：
  - 引脚：PA8
  - `Prescaler = 7`
  - `Period = 999`
  - 在当前 8 MHz HSI 时钟下，频率约为 1 kHz
  - 当前主循环中启动并动态修改的是 TIM1_CH1
- TIM2_CH1：
  - 引脚：PA0-WKUP
  - `Prescaler = 0`
  - `Period = 65535`
  - 已初始化为 PWM，但主循环中没有启动 TIM2 PWM

### 是否适合控制二维云台两个舵机

当前不适合直接控制常见舵机。

原因：

- 常见舵机通常需要约 50 Hz PWM，周期约 20 ms，脉宽约 0.5 ms 到 2.5 ms。
- 当前 TIM1_CH1 配置约 1 kHz，更像呼吸灯 PWM，不是舵机 PWM。
- TIM2_CH1 虽然存在，但未启动，也没有设置为标准舵机周期。
- 未发现 `set_servo_angle`、`servo_write`、`pwm_set` 等舵机角度控制函数。
- 当前代码只在主循环中用 `sin()` 改变 TIM1_CH1 占空比，实现呼吸灯效果。

结论：STM32 工程有 PWM 外设基础，但没有配置成二维云台两个舵机可直接使用的 50 Hz 舵机 PWM。

## STM32 启动按键检查

已配置 3 个按键 GPIO：

- `KEY_3`：PA15，上拉输入
- `KEY_2`：PB4，上拉输入
- `KEY_1`：PB6，上拉输入

位置：

- 宏定义在 `platform/Light/Core/Inc/main.h`
- 初始化在 `platform/Light/Core/Src/main.c` 的 `MX_GPIO_Init()`
- `.ioc` 中也标注为 `GPIO_PULLUP`

但没有看到按键扫描或消抖逻辑：

- 未发现 `Key_Scan()` 等按键处理函数
- 未发现按键状态机
- 未发现延时消抖或计数消抖
- 未发现按键用于启动 K210 追踪或云台控制的业务逻辑

结论：STM32 工程已经配置了按键 GPIO，但没有配置启动按键业务逻辑和消抖。

## `Car` 工程补充检查：TI MSPM0G3507

### UART

`Car` 工程配置了两个 UART：

- `MYUART`：
  - 实例：UART0
  - TX：PA10
  - RX：PA11
  - 波特率：115200
  - 开启 RX 中断
- `UART_1`：
  - 实例：UART1
  - TX：PA8
  - RX：PA9
  - 波特率：115200
  - 开启 RX 中断

相关文件：

- `Car/ti_msp_dl_config.h`
- `Car/ti_msp_dl_config.c`
- `Car/BSP/bsp_usart.c`
- `Car/App/app_usart.c`

### 数据解析

`Car` 有串口帧接收和解析，但协议不是 K210 的 `#found,ex,ey!`。

现有协议特征：

- 帧头：`$`
- 帧尾：`#`
- 示例：`$D,x1:0,x2:0,x3:0,x4:0,x5:0,x6:0,x7:0,x8:0#`
- 接收缓冲区：`rx_buff`
- 完整包缓冲区：`new_package`
- 接收函数：`Deal_IR_Usart()`
- 解析函数：`Deal_Usart_Data()`、`Deal_Usart_AData()`
- 中断入口：`UART_1_INST_IRQHandler()`

这更像八路灰度/红外巡线模块数据，不是 K210 视觉坐标。

### PWM

`Car` 有 PWM 输出，但用于小车电机驱动，不是舵机云台：

- `PWM_L1`：TIMG0，PA12 / PA13
- `PWM_R1`：TIMG6，PB6 / PB7
- 控制函数：
  - `Motion_Set_Pwm()`
  - `Motor_Set_Pwm()`
  - `L1_control()`
  - `R1_control()`

### 启动按键

`Car/empty.c` 中有比较完整的按键逻辑：

- 设置按键：`KEY_SET`，GPIOA / PA31，上拉输入
- 启动按键：`KEY_START`，GPIOA / PA1，上拉输入
- 有计数消抖逻辑：
  - `cnt_set >= 20`
  - `cnt_start >= 20`
- 有启动/停止状态变量：
  - `g_run_enable`

但这属于 MSPM0 工程，不属于 STM32 工程。

## 是否已经配置好 STM32 与 K210 通信

没有配置好。

准确地说：

- STM32 工程只配置了 USART1 外设、PA9/PA10 引脚和 USART1 中断入口。
- 没有启动接收。
- 没有 K210 协议解析。
- 没有 `#found,ex,ey!` 帧解析。
- 没有把视觉偏差 `ex`、`ey` 接入云台控制。

## 哪个工程最可能是你要用的

如果目标是 STM32 + K210 + 二维云台舵机，那么最可能作为基础的是：

`platform/Light`

理由：

- 它是明确的 STM32 工程。
- 芯片是 STM32F103C8T6，常见于小车/云台控制。
- 已经有 USART1、TIM1、TIM2、GPIO、按键的 CubeMX/HAL 基础配置。

但它目前只是基础外设/呼吸灯工程，需要继续改造。

`Car` 不适合作为 STM32 工程直接使用，因为它是 TI MSPM0G3507 工程；不过它里面的 UART 中断接收、帧头帧尾解析、按键消抖、PWM 控制思路可以参考后移植到 STM32。

## 目前缺少什么

STM32 工程缺少：

1. K210 串口接收启动代码，例如 `HAL_UART_Receive_IT()` 或 DMA 接收。
2. USART 接收回调，例如 `HAL_UART_RxCpltCallback()`。
3. K210 协议缓冲区，例如 `rx_buffer`、帧状态机、帧完成标志。
4. `#found,ex,ey!` 或实际 K210 输出格式的解析函数。
5. `ex` / `ey` 坐标或偏差变量。
6. 二维云台舵机 PWM 的 50 Hz 定时器配置。
7. 两路舵机角度设置函数，例如 `set_servo_angle(pan, angle)` / `set_servo_angle(tilt, angle)`。
8. 启动按键扫描和消抖逻辑。
9. K210 视觉数据到云台 PWM 的控制逻辑，例如 PID 或比例控制。

## 下一步建议

建议以 `platform/Light` 为基础继续改：

1. 保留 USART1：PA9 作为 STM32 TX，PA10 作为 STM32 RX，波特率 115200。
2. 在 `main.c` 中增加 UART 接收缓冲区，并在初始化后调用 `HAL_UART_Receive_IT(&huart1, &rx_byte, 1)`。
3. 在 `HAL_UART_RxCpltCallback()` 中实现按字节接收状态机：
   - 等待 `#`
   - 缓存中间数据
   - 收到 `!` 后置位一帧完成标志
4. 增加解析函数，解析 K210 输出，例如 `#found,ex,ey!`。
5. 把 TIM1 / TIM2 改成适合舵机的 50 Hz PWM：
   - 两个通道分别控制云台水平和俯仰。
   - 例如 PA8 / PA0 可以先作为两路 PWM 使用，但要确认硬件接线是否方便。
6. 增加 `set_servo_angle()`，把角度转换为 0.5 ms 到 2.5 ms 的 PWM 脉宽。
7. 增加按键扫描函数，对 PA15 / PB4 / PB6 中的一个作为启动按键，使用上拉输入、低电平按下、计数消抖。
8. 主循环中采用“按键启动 -> 接收 K210 -> 解析 ex/ey -> 调整两路舵机”的结构。

## 最终判断

- 有 STM32 工程：有，`platform/Light`。
- STM32 芯片型号：STM32F103C8T6 / STM32F103C8Tx。
- 有 TI MSPM0 工程：有，`Car`，芯片为 MSPM0G3507。
- STM32 与 K210 通信是否已经配置好：没有，只生成了 USART1 基础配置。
- STM32 舵机 PWM 是否已经配置好：没有，当前 PWM 更像呼吸灯，不是标准舵机 PWM。
- STM32 启动按键是否已经配置好：GPIO 已配置，上拉输入；按键扫描和消抖逻辑没有。
- 最适合继续改的工程：`platform/Light`。
