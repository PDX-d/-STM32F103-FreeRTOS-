# STM32F103 + FreeRTOS 数字示波器

基于 STM32F103RCTx 的多功能测量仪，集成波形采集、数字万用表、
信号发生器和 LCD 界面。STM32CubeIDE 工程名为 `p15`。

## 功能与硬件

| 模块 | 实现 |
| --- | --- |
| 波形采集 | TIM3 触发 ADC1 规则组，DMA 双缓冲，每帧 1024 点 |
| 触发与时基 | 自动和单次触发，10 µs/格至 500 ms/格，软件设定上限 500 kS/s |
| 数字万用表 | TIM2 触发 ADC1 注入组，通过内部参考电压换算测量值 |
| 波形发生器 | TIM5 触发 DAC，支持正弦波、上升斜坡和方波 |
| 人机交互 | SPI1 驱动 LCD，按键切换面板、调节时基和光标 |

具体引脚和时钟配置见 [p15.ioc](p15.ioc)。测量换算系数与模拟前端有关，
移植到其他硬件时请核对分压、增益和偏置。

## 编译前准备

使用 Windows、STM32CubeIDE 1.19.0 和工程内的 FreeRTOS V11.1.0。
工程依赖第三方 LCD 库。**克隆后需先补齐以下两个文件才能完整构建。**

| 本地路径 | 获取方式与用途 |
| --- | --- |
| `Drivers/lcd.a` | 从原开发板配套资料或 LCD 库提供方获取匹配版本，供链接使用 |
| `Drivers/lcd_tool.exe` | 从同一可信来源获取配套工具，Debug 构建前会自动执行 |

这两个文件和工具生成的 `Drivers/fp.h` 已加入 `.gitignore`。
无需复制其他电脑的 `fp.h`。首次编译前请确认工具来源可信，
并检查工程的预构建步骤。

## 导入和构建

1. 克隆仓库，在 STM32CubeIDE 中选择 **File → Import → General → Existing Projects into Workspace**。
2. 选择包含 `.project` 的仓库根目录，导入 `p15`。若工作区已有同名工程，可改用空工作区。
3. 按上表补齐 LCD 依赖，选择 **Debug** 配置，执行 **Project → Build Project**。
4. 构建成功后，固件位于 `Debug/p15.elf`。若出现缺少 `fp.h` 的错误，请先检查预构建工具的输出。

原开发环境已通过 Debug 编译和链接。尚未验证实板采样、显示和测量精度。

## 源码导航

- [Core/Src/main.c](Core/Src/main.c) 初始化外设和各任务模块，启动调度器。
- [User/ADCWaveform.c](User/ADCWaveform.c) 管理触发、采集和波形处理。
- [User/dmm.c](User/dmm.c) 管理万用表量程和数据邮箱。
- [User/waveform_generator.c](User/waveform_generator.c) 配置 DAC 输出和频率。
- [User/GUI](User/GUI) 实现面板与标签绘制。
- [User/Task](User/Task) 和 [User/Keys](User/Keys) 管理显示、蜂鸣器和按键。
- [Core/Inc/result.h](Core/Inc/result.h) 定义应用接口返回值 `ResultT`。

## 重新生成 CubeMX 代码

工程使用 CubeMX 6.15.0。重新生成前请先提交当前改动，开启保留用户代码选项。
生成后检查 `adc.c` 和 `tim.c` 中的 ADC1、TIM2、TIM3 句柄仍为
`static`，相应头文件未重新导出这些句柄，并确认
`ADC1_2_IRQHandler` 通过 `Adc_HandleInterrupt()` 转发中断。
