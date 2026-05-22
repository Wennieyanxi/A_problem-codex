# STM32 瞄准模块代码说明

这份文档用于帮助不熟悉 STM32 的队友快速理解当前工程。当前工程基于 `platform/Light` 的 STM32F103C8T6 HAL 工程，目标是作为电赛“简易自行瞄准装置”的 STM32 云台控制程序。

系统分工很简单：TI MSPM0 负责小车循迹和停车；STM32 负责二维云台、K210 视觉数据接收、MPU6050 数据读取、按时间生成激光轨迹。两块主控之间暂时不做复杂通信。

## 1. 工程总体结构

### main.c

`main.c` 是整个程序的入口，相当于“总调度”。它做三件事：

1. 初始化 STM32 芯片和外设，比如 GPIO、定时器 PWM、USART1、I2C2。
2. 根据 `app_config.h` 中的测试模式选择运行哪个硬件测试，或者进入正式比赛流程。
3. 在正式模式下运行系统状态机，让程序在等待、静态瞄准、画圆、画矩形、错误保护之间切换。

如果把整个程序比作一台机器，`main.c` 就是电源按钮和总控制面板。

### servo.c / servo.h

`servo.c/h` 负责二维云台的两个舵机。

当前使用两个 PWM 通道：

- `TIM1_CH1 = PA8`：水平舵机 YAW。
- `TIM2_CH1 = PA0`：俯仰舵机 PITCH。

模块内部把“角度”转换成“PWM 脉宽”，再写入定时器 CCR 寄存器。其他模块不需要关心具体寄存器，只要调用 `Servo_SetYawAngle()` 或 `Servo_SetPitchAngle()` 即可。

常用函数：

- `Servo_Init()`：启动两个 PWM 输出。
- `Servo_SetYawAngle(float angle)`：设置水平舵机角度。
- `Servo_SetPitchAngle(float angle)`：设置俯仰舵机角度。
- `Servo_SetCenter()`：两个舵机回到中位。
- `Servo_Limit()`：角度限幅，防止舵机打到机械极限。

### k210.c / k210.h

`k210.c/h` 负责接收 K210 发来的视觉误差数据。

K210 通过 USART1 向 STM32 发送字符串，例如：

```text
#1,12,-8!
```

STM32 使用串口接收中断，每次收 1 个字节。`k210.c` 内部用状态机找帧头 `#` 和帧尾 `!`，拿到完整一帧后再解析 `found,ex,ey`。

解析成功后会更新这些变量：

- `k210_found`：是否找到目标。
- `k210_ex`：目标在 x 方向的误差。
- `k210_ey`：目标在 y 方向的误差。
- `k210_new_data`：是否收到一帧新数据。

### aim.c / aim.h

`aim.c/h` 负责静态自动瞄准。

它不直接读串口，而是使用 K210 已经解析好的 `ex` 和 `ey`。当前使用简单比例控制：

```c
yaw_angle   += AIM_KP_X * ex;
pitch_angle += AIM_KP_Y * ey;
```

也就是说，如果 K210 认为目标偏右，STM32 就让 yaw 舵机朝一个方向小幅调整；如果目标偏上或偏下，就让 pitch 舵机调整。

为了防止舵机一直抖动，代码里还设置了死区：当误差足够小时，就认为已经瞄准，不再继续微调。

### trajectory.c / trajectory.h

`trajectory.c/h` 负责按时间生成轨迹角度。

因为 STM32 不和 TI 小车实时通信，所以 STM32 不知道小车当前精确位置，只能根据小车一圈实测时间 `CAR_LAP_TIME_MS` 来估算轨迹进度。

当前支持三种轨迹模式：

- `MODE_AIM_CENTER`：静态瞄准靶心。
- `MODE_DRAW_CIRCLE`：按时间生成圆形轨迹。
- `MODE_DRAW_RECT`：按时间生成矩形轨迹。

轨迹模块输出的是目标 yaw / pitch 角度，最后还是由 `servo.c` 转换成 PWM 输出。

### mpu6050.c / mpu6050.h

`mpu6050.c/h` 负责读取 MPU6050 陀螺仪和加速度计。

当前 MPU6050 接在：

- `PB10 = I2C2_SCL`
- `PB11 = I2C2_SDA`

模块会检查 `WHO_AM_I`，退出睡眠模式，设置陀螺仪量程、加速度计量程和低通滤波。它还能做陀螺仪零偏校准，并把原始数据换算成实际物理量。

注意：当前 MPU6050 只读取、校准、滤波和保存变量，暂时不参与云台控制。预留了 `Gyro_Compensate()`，后续如果 K210 画面抖动严重，再考虑接入补偿。

### key.c / key.h

`key.c/h` 负责启动按键扫描和消抖。

按键是低电平按下，上拉输入。模块内部做了消抖和锁定，避免长按时程序连续触发很多次。

正式模式下，按键用于切换状态；测试轨迹模式下，按键用于在画圆和画矩形之间切换。

## 2. 程序启动流程

STM32 上电后，从 `main()` 开始运行。启动顺序大致如下：

### HAL_Init

`HAL_Init()` 是 HAL 库的基础初始化。它会初始化 SysTick，让 `HAL_GetTick()` 和 `HAL_Delay()` 能正常工作。

简单理解：没有它，后面的延时、计时、HAL 外设驱动都不可靠。

### SystemClock_Config

`SystemClock_Config()` 配置系统时钟。

当前工程使用 HSI 内部 8 MHz 时钟，没有开 PLL。这个时钟会影响定时器 PWM、串口波特率、I2C 时序等。

### MX_GPIO_Init

`MX_GPIO_Init()` 初始化 GPIO 引脚，例如按键输入、普通输出、外设复用引脚等。

按键如果不工作，首先要看这里有没有正确配置成上拉输入。

### MX_TIM 初始化

当前使用：

- `MX_TIM1_Init()`：用于 PA8 的 yaw 舵机 PWM。
- `MX_TIM2_Init()`：用于 PA0 的 pitch 舵机 PWM。

这两个函数只配置定时器参数，真正启动 PWM 输出是在 `Servo_Init()` 中调用 `HAL_TIM_PWM_Start()`。

### MX_USART1 初始化

`MX_USART1_UART_Init()` 初始化 USART1。

当前 K210 使用：

- `PA9 = USART1_TX`
- `PA10 = USART1_RX`
- 波特率 `115200`

STM32 接收 K210 数据时，主程序会调用：

```c
HAL_UART_Receive_IT(&huart1, &k210_rx_byte, 1);
```

这表示开启串口中断接收，每次接收 1 个字节。

### MX_I2C2 初始化

`MX_I2C2_Init()` 初始化 I2C2，用来读取 MPU6050。

当前引脚：

- `PB10 = I2C2_SCL`
- `PB11 = I2C2_SDA`

如果 MPU6050 初始化失败，重点检查这两个引脚、供电、地址和上拉电阻。

### 各应用模块 Init

外设初始化后，程序进入 `App_InitByMode()`。

这个函数会根据 `app_config.h` 中的测试模式决定初始化哪些模块。

例如：

- 舵机测试模式：只启动舵机 PWM。
- K210 测试模式：只启动 USART1 接收。
- MPU6050 测试模式：只初始化并读取 MPU6050。
- 正式模式：初始化舵机、按键、MPU6050、K210 和轨迹模块。

## 3. 主循环状态机

正式比赛流程使用系统状态机。状态机的好处是：每个状态只做自己的事情，程序不会在一个 `while(1)` 里乱成一团。

当前状态包括：

### SYS_IDLE

空闲等待状态。

进入条件：

- 上电初始化成功后进入。
- 从画矩形状态按键返回。

状态行为：

- 不主动控制轨迹。
- 舵机保持当前角度或中位。
- 等待按键启动。

退出条件：

- 按键按下后进入 `SYS_AIM_CENTER`。

### SYS_AIM_CENTER

静态瞄准靶心状态。

进入条件：

- 在 `SYS_IDLE` 下按键。

状态行为：

- 接收 K210 的 `ex` / `ey`。
- 如果 K210 找到目标，调用 `Aim_Update()` 微调云台。
- 如果 K210 没找到目标，保持当前舵机角度。

退出条件：

- 再按一次按键，进入 `SYS_DRAW_CIRCLE`。
- 如果长时间没有收到 K210 数据，进入 `SYS_ERROR`。

### SYS_DRAW_CIRCLE

画圆状态。

进入条件：

- 在 `SYS_AIM_CENTER` 下按键。

状态行为：

- 不依赖 K210。
- 根据 `CAR_LAP_TIME_MS` 计算当前处于一圈的哪个时间点。
- 输出近似圆形轨迹的 yaw / pitch 角度。

退出条件：

- 再按一次按键，进入 `SYS_DRAW_RECT`。

### SYS_DRAW_RECT

画矩形状态。

进入条件：

- 在 `SYS_DRAW_CIRCLE` 下按键。

状态行为：

- 不依赖 K210。
- 将一圈时间分成四段，分别对应矩形四条边。
- 输出近似矩形轨迹的 yaw / pitch 角度。

退出条件：

- 再按一次按键，回到 `SYS_IDLE`。

### SYS_ERROR

错误保护状态。

进入条件：

- MPU6050 初始化失败。
- MPU6050 读取失败。
- 静态瞄准状态下 K210 数据超时。

状态行为：

- 舵机回中。
- 不继续执行轨迹或自动瞄准。

退出条件：

- 当前逻辑中，如果 MPU6050 状态正常，按键可以回到 `SYS_IDLE`。
- 如果 MPU6050 已经判定异常，需要复位或重新检查硬件。

## 4. K210 串口协议

K210 给 STM32 发送一帧字符串，格式为：

```text
#found,ex,ey!
```

其中：

- `#` 是帧头。
- `!` 是帧尾。
- `found` 是是否识别到目标，`1` 表示识别到，`0` 表示未识别到。
- `ex` 是 x 方向误差，可以是正数、负数或 0。
- `ey` 是 y 方向误差，可以是正数、负数或 0。

示例 1：

```text
#1,12,-8!
```

含义：K210 识别到了目标，目标 x 方向误差是 12，y 方向误差是 -8。

示例 2：

```text
#0,0,0!
```

含义：K210 没有识别到目标，误差无效，先保持舵机当前角度。

如果串口助手测试，注意必须带 `#` 和 `!`，否则 STM32 不会认为这是一帧完整数据。

## 5. 舵机控制

标准舵机一般使用 50 Hz PWM，也就是周期 20 ms。

当前工程配置为：

- PWM 频率：50 Hz。
- PWM 周期：20 ms。
- 脉宽范围：`500 us ~ 2500 us`。
- 中位角：`90°`。

角度到脉宽的关系近似为：

```text
0°   -> 500 us
90°  -> 1500 us
180° -> 2500 us
```

代码会先把角度限制在安全范围内，再按比例换算成脉宽，最后写入定时器 CCR。

因为当前定时器配置成 1 us 计数，所以：

```text
CCR = 脉宽 us
```

例如需要 1500 us 中位脉宽，就写 CCR = 1500。

如果舵机方向反了，不要急着改接线，可以先把控制公式里的误差方向或角度增减方向反过来。

## 6. MPU6050

MPU6050 使用 I2C2：

- `PB10 = SCL`
- `PB11 = SDA`

初始化流程：

1. 读取 `WHO_AM_I`，确认芯片在线。
2. 写电源管理寄存器，退出睡眠模式。
3. 设置陀螺仪量程。
4. 设置加速度计量程。
5. 设置低通滤波参数。

校准流程：

1. 小车和云台保持静止。
2. 连续读取多次陀螺仪数据。
3. 计算 `gyro_x / gyro_y / gyro_z` 的平均零偏。
4. 后续读取时自动减去零偏。

当前 MPU6050 不参与云台控制，只保存数据，方便 Keil Watch 查看。

也就是说，即使陀螺仪读数变化，当前也不会直接改变舵机角度。这样做是为了先保证 K210 瞄准和轨迹稳定，避免多个控制源同时影响云台。

## 7. 轨迹控制

### CAR_LAP_TIME_MS 的作用

`CAR_LAP_TIME_MS` 表示 TI 小车实测跑一圈需要多少毫秒。

当前值是：

```c
#define CAR_LAP_TIME_MS 17300U
```

STM32 根据这个时间估算轨迹进度。例如当前运行了 8650 ms，就认为已经走到一圈的一半。

### 画圆如何按时间生成

画圆时，程序把当前时间转换成一个 0 到 360 度的相位，然后用近似正弦、余弦关系生成 yaw / pitch 目标角度。

简单理解：

```text
yaw   = 中心角 + 圆半径参数 * cos(相位)
pitch = 中心角 + 圆半径参数 * sin(相位)
```

这里的“圆半径参数”不是实际厘米，而是舵机角度幅度。最终画在靶面上的圆有多大，要靠实测调整。

### 画矩形如何按时间生成

画矩形时，程序把一圈时间分成四段：

1. 第一段：从左到右。
2. 第二段：从上到下。
3. 第三段：从右到左。
4. 第四段：从下到上。

每一段内按时间线性插值，生成对应的 yaw / pitch 角度。

矩形宽度和高度由这些参数控制：

- `RECT_WIDTH_PARAM`
- `RECT_HEIGHT_PARAM`

它们同样是舵机角度参数，不是直接的厘米。

## 8. 后续实测需要调的参数

主要参数集中在 `app_config.h`。

### CAR_LAP_TIME_MS

小车实际跑一圈的时间。

如果画圆或画矩形总是提前完成，说明这个值可能偏小；如果总是滞后，说明这个值可能偏大。

### AIM_KP_X / AIM_KP_Y

静态瞄准比例系数。

- 太小：瞄准慢，目标很久才回到中心。
- 太大：舵机会抖动或来回 overshoot。

建议先小后大，逐步加。

### AIM_DEADZONE_X / AIM_DEADZONE_Y

瞄准死区。

- 太小：舵机会因为视觉噪声一直抖。
- 太大：靶心附近会停得不够准。

### 舵机角度限幅

包括：

- `SERVO_YAW_MIN_ANGLE`
- `SERVO_YAW_MAX_ANGLE`
- `SERVO_PITCH_MIN_ANGLE`
- `SERVO_PITCH_MAX_ANGLE`

这些参数保护机械结构。第一次上电测试时，建议限制保守一点，确认不会撞限位后再扩大范围。

### 陀螺仪滤波系数

`MPU6050_FILTER_ALPHA` 控制一阶低通滤波。

- 值越大：响应更快，但噪声更多。
- 值越小：数据更平滑，但响应更慢。

当前 MPU6050 暂不参与控制，所以这个参数主要影响 Watch 中看到的数据平滑程度。

## 9. 常见问题排查

### 舵机不动

先检查：

1. `TEST_MODE_SERVO` 是否设置为 `1U`。
2. 舵机电源是否足够，舵机通常不能只靠 STM32 板子的 3.3V 供电。
3. GND 是否共地，舵机电源 GND 必须和 STM32 GND 连在一起。
4. PA8 / PA0 是否接到正确舵机信号线。
5. Keil Watch 中角度变量是否在变化。

如果变量在变但舵机不动，优先怀疑供电、接线或 PWM 引脚。

### K210 收不到

先检查：

1. `TEST_MODE_K210` 是否设置为 `1U`。
2. K210 TX 是否接 STM32 PA10，也就是 USART1_RX。
3. K210 GND 是否和 STM32 GND 共地。
4. 波特率是否都是 115200。
5. 串口助手发送的数据是否带帧头帧尾，例如 `#1,12,-8!`。

注意 TX/RX 要交叉连接，不是 TX 接 TX。

### K210 数据解析错误

常见原因：

1. 格式不对，必须是 `#found,ex,ey!`。
2. `found` 只能是 `0` 或 `1`。
3. `ex` / `ey` 可以是负数，但不能带多余空格。
4. 一帧太长会被丢弃，长度由 `K210_FRAME_MAX_LEN` 控制。

推荐测试字符串：

```text
#1,12,-8!
#0,0,0!
```

### MPU6050 初始化失败

先检查：

1. PB10 / PB11 是否接反。
2. MPU6050 是否供电正常。
3. I2C 是否有上拉电阻。有些模块自带上拉，有些没有。
4. 地址是否正确。常见地址和 AD0 引脚有关。
5. Keil Watch 中 `mpu6050_ok` 或 `mpu6050_ready` 是否为 0。

如果初始化失败，正式模式会进入 `SYS_ERROR`，舵机会回中保护。

### 云台方向反了

表现：目标偏右，舵机反而让激光更往左偏；或者目标偏上，激光反而更偏下。

解决思路：

1. 先确认 K210 的 `ex` / `ey` 正负方向。
2. 如果 yaw 方向反了，调整 `AIM_KP_X` 的符号，或在 `Aim_Update()` 中反向使用 `ex`。
3. 如果 pitch 方向反了，调整 `AIM_KP_Y` 的符号，或在 `Aim_Update()` 中反向使用 `ey`。

不要一开始就大幅提高 Kp，否则方向反时会快速跑飞。

### 画圆提前或滞后

如果轨迹和小车运动不同步，优先调整：

```c
CAR_LAP_TIME_MS
```

- 轨迹提前跑完：增大 `CAR_LAP_TIME_MS`。
- 轨迹落后小车：减小 `CAR_LAP_TIME_MS`。

如果圆太大或太小，调整：

```c
CIRCLE_RADIUS_PARAM
```

如果矩形太宽或太窄，调整：

```c
RECT_WIDTH_PARAM
RECT_HEIGHT_PARAM
```

## 10. 测试模式说明

为了方便逐项验证硬件，`app_config.h` 里提供了测试模式：

```c
#define TEST_MODE_SERVO      0U
#define TEST_MODE_K210       0U
#define TEST_MODE_MPU6050    0U
#define TEST_MODE_TRAJECTORY 0U
#define TEST_MODE_FULL       1U
```

同一时间只能有一个是 `1U`。

推荐调试顺序：

1. 先开 `TEST_MODE_SERVO`，确认两个舵机能动。
2. 再开 `TEST_MODE_K210`，确认串口协议能解析。
3. 再开 `TEST_MODE_MPU6050`，确认陀螺仪能读。
4. 再开 `TEST_MODE_TRAJECTORY`，确认画圆和画矩形舵机轨迹。
5. 最后开 `TEST_MODE_FULL`，进入正式流程。

这样排查问题会简单很多：哪个模式失败，就先只修那个硬件或模块。

## 11. 陀螺仪抗抖补偿

当前 K210 仍然是瞄准主控制来源，STM32 先根据 K210 的 `ex / ey` 计算基础 yaw / pitch 角度。MPU6050 不会取代 K210，也不会在没有目标时强行控制云台。

陀螺仪补偿只做一件事：在 K210 已经识别到目标时，根据滤波后的角速度数据计算一个很小的角度偏移，再叠加到 K210 算出的舵机角度上。这个偏移有最大限幅，也会随时间衰减，避免陀螺仪零漂越积越大。

相关参数在 `app_config.h`：

```c
#define GYRO_COMP_ENABLE             0U
#define GYRO_STABLE_CHECK_ENABLE     1U
#define GYRO_YAW_GAIN                0.0f
#define GYRO_PITCH_GAIN              0.0f
#define GYRO_COMP_MAX_ANGLE          3.0f
#define GYRO_COMP_DECAY              0.90f
#define GYRO_SHAKE_THRESHOLD         20.0f
```

默认 `GYRO_COMP_ENABLE = 0U`，也就是不真正叠加到舵机角度。这样做是为了避免陀螺仪方向还没确认时把云台补偿反了。

建议调试顺序：

1. 保持 `GYRO_COMP_ENABLE = 0U`，先确认 K210 静态瞄准稳定。
2. 在 Keil Watch 里观察 `gyro_x / gyro_y / gyro_z`，轻轻晃动云台，确认哪个轴对应 yaw，哪个轴对应 pitch。
3. 先把 `GYRO_YAW_GAIN`、`GYRO_PITCH_GAIN` 设置成很小的值，例如 `0.01f` 或 `-0.01f`。
4. 再把 `GYRO_COMP_ENABLE = 1U`，观察补偿方向是否正确。
5. 如果越补越抖，说明方向反了，把对应 gain 改成相反数。
6. 如果补偿太猛，减小 gain 或减小 `GYRO_COMP_MAX_ANGLE`。
7. 如果补偿残留太久，减小 `GYRO_COMP_DECAY`，例如从 `0.90f` 改成 `0.80f`。

`MPU6050_IsShaking()` 用于判断当前陀螺仪角速度是否超过 `GYRO_SHAKE_THRESHOLD`。它主要用于调试和后续扩展，例如目标锁定时判断云台是否还在晃。当前它不会直接阻止 K210 瞄准。
## 12. 水平 360 度位置控制舵机说明

当前水平 yaw 舵机按“360 度位置控制舵机”处理。这里一定要注意：它不是普通连续旋转 360 舵机。

两种舵机区别很大：

- 360 度位置控制舵机：PWM 表示目标角度，舵机会转到指定位置，例如 0°、180°、360°。
- 连续旋转型 360 舵机：PWM 表示转速和方向，不表示角度，本工程的角度控制方法不适用。

所以使用前必须确认舵机类型。如果买到的是连续旋转型，`Servo_SetYawRelativeAngle()` 这套逻辑无法保证角度位置，也可能一直转。

代码里把 yaw 角度分成两套概念：

```text
physical angle：舵机真实物理角度，范围 0°~360°
relative angle：程序控制用相对角度，范围 -180°~+180°
```

当前配置在 `app_config.h`：

```c
#define SERVO_YAW_IS_360_POSITION_SERVO  1U
#define SERVO_YAW_CENTER_PHYSICAL_ANGLE  180.0f
#define SERVO_YAW_MIN_REL_ANGLE          -180.0f
#define SERVO_YAW_MAX_REL_ANGLE          180.0f
#define SERVO_YAW_MIN_US                 500U
#define SERVO_YAW_MAX_US                 2500U
#define SEARCH_YAW_RANGE                 60.0f
```

程序推荐使用相对角控制 yaw：

```c
Servo_SetYawRelativeAngle(0.0f);    // 中位，对应 physical 180°
Servo_SetYawRelativeAngle(30.0f);   // 相对中位向一侧转 30°
Servo_SetYawRelativeAngle(-30.0f);  // 相对中位向另一侧转 30°
```

内部换算关系是：

```text
physical_angle = SERVO_YAW_CENTER_PHYSICAL_ANGLE + relative_angle
```

例如中心物理角是 180° 时：

```text
relative 0°     -> physical 180°
relative +90°   -> physical 270°
relative -90°   -> physical 90°
relative +180°  -> physical 360°
relative -180°  -> physical 0°
```

为了防止线被扯断，软件不会使用取模方式绕回去。也就是说，不会把 `+180°` 后面的下一步自动当成 `-180°`，这种跨边界动作会被限制在边界附近。

搜索模式 `Aim_SearchUpdate()` 也不会直接扫满 ±180°，而是限制在：

```c
-SEARCH_YAW_RANGE ~ +SEARCH_YAW_RANGE
```

默认 `SEARCH_YAW_RANGE = 60.0f`，建议先用 60° 做安全测试，确认线束、支架和舵机都没问题后，再逐步扩大到 90° 或更大。不要第一次就设成 180°。
## 13. K210 搜索逻辑

最终推荐 K210 协议仍然是：

```text
#found,ex,ey!
```

推荐 K210 每 50 ms 固定发送一帧：

```text
#1,ex,ey!   // 找到目标
#0,0,0!     // 没找到目标
```

这里一定不要混淆：

```text
#0,0,0! 表示没有找到目标，ex / ey 无效
#1,0,0! 表示找到目标，而且误差已经接近 0
```

STM32 现在同时支持两种丢失判断：

1. 收到 `#0,0,0!`：立即进入 `AIM_SEARCH` 搜索模式。
2. 超过 `K210_LOST_TIMEOUT_MS` 没收到任何有效新帧：也进入 `AIM_SEARCH` 搜索模式。

K210 模块每次成功解析一帧后，都会更新：

```c
k210_last_rx_ms = HAL_GetTick();
```

`K210_IsLost()` 会用当前时间和 `k210_last_rx_ms` 比较，判断是否超时。

Aim 模块当前有三个模式：

```c
AIM_SEARCH
AIM_TRACK
AIM_LOCKED
```

- `AIM_SEARCH`：未找到目标或 K210 超时，yaw 在 `±SEARCH_YAW_RANGE` 内往复扫描，pitch 保持 `SEARCH_PITCH_DEFAULT_ANGLE`。
- `AIM_TRACK`：K210 找到目标，使用滤波后的 `ex / ey` 微调云台。
- `AIM_LOCKED`：连续 `AIM_LOCK_COUNT_REQUIRED` 帧都落在死区内，认为已经瞄准。

激光不应该由 K210 的 `found` 直接决定。推荐由 STM32 的 `aim_locked` 决定：只有连续多帧误差都小于 `AIM_DEADZONE_X / AIM_DEADZONE_Y`，才认为可以开激光或进入稳定命中状态。