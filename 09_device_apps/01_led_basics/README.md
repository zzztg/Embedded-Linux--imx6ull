# 09-01 从板载 LED 认识 Linux 硬件接口

第一课练习找接口、读状态。目标是从实际输出判断 Linux 给应用提供了哪些 LED，以及为什么 User LED 的亮度接口当前不存在。

## 从单片机的板级配置开始

单片机程序控制 LED 时，板级代码给出 GPIO 和有效电平，GPIO 驱动负责设置引脚。Linux 也有这些信息和操作。设备树告诉内核板上有哪些硬件、接在哪里以及是否启用。驱动根据板级信息初始化设备。LED 设备注册后，应用就可以通过 `/sys/class/leds/<名称>/brightness` 读写亮度。`sysfs` 是内核把设备及其属性表示为目录和文件的方式。[Linux 设备树文档](https://docs.kernel.org/devicetree/usage-model.html) · [Linux LED 类文档](https://docs.kernel.org/leds/leds-class.html)

```text
设备树描述板级接线和启用状态
              ↓
驱动初始化设备并注册 LED
              ↓
应用通过 /sys/class/leds/<名称>/ 访问属性
```

## 在板端读三项属性

在 FluentSerial 中确认出现板端 `root@100ask` 提示符后执行。

```sh
ls /sys/class/leds
cat /sys/class/leds/mmc0::/brightness
cat /sys/class/leds/mmc0::/max_brightness
cat /sys/class/leds/mmc0::/trigger
```

2026-11-27 通过 FluentSerial MCP 在目标板读到 `mmc0::` 和 `mmc1::`。其中 `mmc0::` 归属存储控制器，当时的 `brightness` 是 `0`、`max_brightness` 是 `255`、`trigger` 列表的当前项为 `[mmc0]`。当前亮度可以随活动变化。最大值描述接口允许的取值范围。触发器是内核自动更新该 LED 状态的来源，方括号标记当前项。[Linux LED 类文档](https://docs.kernel.org/leds/leds-class.html)

## 对照 User LED

```sh
ls -d /sys/bus/platform/drivers/leds-gpio
tr '\000' '\n' < /proc/device-tree/leds/status
```

串口实测第一条找到了 `leds-gpio` 驱动，第二条读出 `disabled`。这里的 `tr` 把设备树字符串中的结束字节转换成换行，方便看输出。包含 User LED 的设备树节点当前被禁用，因此系统没有从它注册名为 `cpu` 的 LED。本轮对所有硬件属性只做了读取。

请用自己的话说出两条命令各验证了什么。如果 C 程序现在尝试访问 `/sys/class/leds/cpu/brightness`，它会在哪一步失败？

理解检查：已正确判断 `open()` 会因路径不存在而失败。用 `O_WRONLY` 打开时返回 `-1`，`errno` 为 `ENOENT`。程序没有取得有效文件描述符，应报告错误并跳过 `write()`。
