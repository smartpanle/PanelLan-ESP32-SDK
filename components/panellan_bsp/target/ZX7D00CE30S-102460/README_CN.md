# ZX7D00CE30S-102460

[English](README.md) | 中文

ESP32-S31 板型，默认 1024×600 RGB565 显示和 GT911 触摸。配置来自原 `managed_components/ZX7D00CE30S-102460`，原始目录保留。

## 构建

加载支持 ESP32-S31 的 ESP-IDF 环境；本工程使用 ESP-IDF 6.1-rc1 验证。

```sh
idf.py -DBOARD=ZX7D00CE30S-102460 set-target esp32s31
idf.py reconfigure build
```

以上命令切换当前工程配置。GT911、RGB 和分辨率由本板 defaults 初始化，菜单仍可分别调整，不通过选板强制绑定驱动。

## 默认硬件参数

| 项目 | 配置 |
| --- | --- |
| 显示 | 1024×600，PCLK 40 MHz，RGB565 16 线 |
| 行同步 | 脉宽 20，后肩 108，前肩 108 |
| 场同步 | 脉宽 3，后肩 20，前肩 12 |
| DMA | burst 128 字节，无 bounce buffer |
| Flash / PSRAM | 16 MB Flash、QIO；PSRAM 250 MHz、XIP |
| 触摸 | GT911，地址 0x5d，I2C 400 kHz，SDA 47、SCL 46、INT 48、RST 49 |
| 屏幕控制 | 电源使能 GPIO1，复位 GPIO42，背光 GPIO6 |

板级准备函数先关闭背光，打开 LCD 模拟电源，再按原配置释放屏幕复位。RGB565 下未使用的低颜色位 GPIO 保持低电平。RS485、CAN、SDMMC、外部 UART 和蜂鸣器引脚在 `panellan_bsp_pin.h` 中定义，添加引脚定义不等于已实现这些外设的业务驱动。

GT911 显式配置 `.i2c_addr = 0x5d`，使 BSP 向官方驱动提供地址配置；驱动在触摸复位时将 INT 拉低以选择该地址，再释放 RST，最后将 INT 恢复为中断输入。仅使用默认地址而不传入地址配置，会跳过驱动的地址选择流程，可能导致芯片实际地址与 I2C 访问地址不一致。

烧录后应检查初始化是否读出 `TouchPad_ID` 和配置版本；如果仍出现 I2C 读取失败，需要进一步测量 GPIO49 的复位、GPIO48 的地址选择时序，以及 SDA/SCL 上拉和硬件连接，不能仅凭编译结果认定通信正常。

## RGB888 模式

默认使用 RGB565。需要使用全部 24 根数据线时，在 menuconfig 中同时设置：

1. `PanelLan config → Hardware → ZX7D00CE30S: use 24-bit RGB888 bus` 开启。
2. LVGL 色深选择 24 位。

再执行 `idf.py reconfigure build`。如果仅打开 RGB888 而 LVGL 仍为 16 位，板级源码会明确报错，避免驱动帧缓冲格式与 LVGL 不一致。

RGB565 的帧缓冲为每像素 2 字节，RGB888 为每像素 3 字节，因此后者会增加内存占用和带宽需求。两种模式的实际颜色、刷新稳定性和触摸行为仍须在对应硬件上验证；构建通过不代表已完成实机验收。
