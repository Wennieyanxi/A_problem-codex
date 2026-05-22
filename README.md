# 电赛小车 TI 循迹工程

## 当前用途

TI MSPM0G3507 小车循迹调试。

## 主要硬件

- TI MSPM0G3507
- 八路灰度
- TB6612
- 电机
- 编码器

## 常改参数位置

- 循迹控制参数：`Car/App/app_irtracking.c`
- 循迹接口声明：`Car/App/app_irtracking.h`
- 电机控制参数：`Car/App/app_motor.c`
- 电机驱动与编码器相关：`Car/BSP/`
- TI SysConfig 配置：`Car/empty.syscfg`
- MSPM0 外设生成配置：`Car/ti_msp_dl_config.c`、`Car/ti_msp_dl_config.h`

调整参数前建议先记录当前现象，修改后把测试结果写入 `TEST_LOG.md`。

## 烧录说明

目前由队友拉取最新版后烧录。

## 测试记录说明

每次测试写入 `TEST_LOG.md`，记录本版修改内容、测试现象和下一步计划，方便回退和对比。

