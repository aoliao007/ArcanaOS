# ArcanaOS 电脑端模拟器 / PC simulator

不插设备也能看到界面效果：把**固件里真实的绘制代码**（`main/ui`、`main/font`、`main/arcana` 和 epdiy 的绘图函数）用电脑上的 gcc 编译，画进与真机格式相同的 framebuffer（1216×684、4bpp、竖屏旋转），再导出成图片和视频。

Preview the UI without a device: the firmware's **real drawing code** (`main/ui`, `main/font`, `main/arcana` and epdiy's drawing routines) is compiled with a host gcc, drawn into a framebuffer in the device format (1216×684, 4bpp, portrait rotation) and exported as images and video.

## 需要 / Requirements

- 主机 gcc：Windows 用 [w64devkit](https://github.com/skeeto/w64devkit)，macOS / Linux 用系统自带的 gcc 或 clang。/ A host gcc.
- Python 3 + Pillow，ffmpeg。

## 用法 / Usage

```sh
tools/sim/demo.sh build/sim/demo      # 截图 + MP4 + GIF / screenshots + MP4 + GIF
```

| 文件 / File | 作用 / Role |
|---|---|
| `epd_sim_draw.c` | epdiy 的纯绘制函数（原样摘出）/ epdiy drawing routines, verbatim |
| `sim_core.c` | framebuffer、PGM 导出、字体与设置替身 / framebuffer, PGM export, shims |
| `sim_registry.c` | 只有标题的页面表，用来画菜单 / title-only page table for the menu |
| `sim_screens.c` | 首页几种状态的截图 / home page states |
| `sim_demo.c` | 演示流程的每一帧 / demo flow frames |
| `make_demo.py` | 套设备外框、模拟墨水屏刷新、合成视频 / bezel, e-paper transitions, video |

## 局限 / Limits

- 只模拟画面，不模拟刷新时序、触摸和硬件；墨水屏的闪烁和残影是示意效果。
  Pixels only: no refresh timing, touch or hardware; flashes and ghosting are illustrative.
- 阅读页用的是 `arcana_reader_view` 的简单分行器；真机正文排版仍由 `book_layout` 负责。
  The reading page uses arcana_reader_view's simple breaker; on the device, body layout is book_layout.
