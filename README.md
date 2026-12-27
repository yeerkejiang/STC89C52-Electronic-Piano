# STC89C52 简易电子琴

基于 STC89C52RC 的 12 键电子琴课程设计，包含 V2.5 固件、V4 直插版硬件工程、原理图、Gerber 和物料清单。

![PCB 装配预览](hardware/顶层装配预览.png)

## 功能

- 12 个琴键，支持低、中、高音区和按键指示灯。
- 自由演奏、录制回放、记忆挑战，以及自动演奏、跟练和挑战模式。
- OLED 显示菜单、音符和练习信息。
- 开源整理版提供《小星星》和莫扎特《土耳其进行曲》片段。原项目中其他受版权保护的曲目及含这些曲目的生成文件未纳入仓库。

## 仓库内容

- `firmware/`：C51 固件、资源生成与烧录脚本。
- `hardware/`：嘉立创 EDA 专业版 V4 工程、原理图、Gerber、BOM、装配预览和检查记录。硬件细节见 [修改与验收报告](hardware/修改与验收报告.md)。

## 编译固件

需要 Windows、Keil C51、Python 及 Pillow：

```powershell
python -m pip install Pillow
cd firmware
python build.py
```

脚本默认使用 `D:/keil5/C51` 和 `C:/Windows/Fonts/msyh.ttc`；若路径不同，请修改 `build.py`。脚本生成 `tables.h`、`assets.bin` 和 `piano2.hex`，这些文件不纳入版本库。生成的字模使用本机字体，请自行遵守相应字体许可。

## 烧录

安装 `pyserial` 和 `stcgal`：

```powershell
python -m pip install pyserial stcgal
cd firmware
python upload.py
```

板上 Type-C 用于供电，程序下载使用独立 TTL 接口；请按原理图连接 5V、RXD、TXD 和 GND。脚本要求仅有一个 CH340 串口设备，并在烧写固件后同步和校验资源数据。具体上电时机按工具提示操作。仅同步资源可运行 `python upload.py --assets`。

## 验证状态

开源整理版已在本机使用 Keil C51 编译、链接，均为 0 错误、0 警告；该整理版尚未重新烧录或进行实板回归。硬件设计检查记录见 `hardware/检查记录/`，打板和接线前请自行核对器件、供电、封装及生产文件。

## 许可与致谢

项目自主编写的代码和原创设计资料采用 [MIT License](LICENSE)。第三方工具、字体、器件库及其权利不因本项目许可而改变。莫扎特作品的公版乐谱来源：[Mutopia Project](https://www.mutopiaproject.org/ftp/MozartWA/KV331/KV331_3_RondoAllaTurca/)；《小星星》为传统旋律。参考资料不随仓库分发。
