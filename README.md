# Chaos-Module-Brightness

Apache-2.0 原生 Cube 亮度模块，ID `brightness`，旧功能 `CH-DISPLAY-001`。
独立实现；不包含旧 Chaos 实现或固件地址。通过 Chaos SDK 的可选 52 字节宿主表访问亮度，
页面全部通过 `row` 使用 Chaos-UI-Components，无私有 LVGL 控件。

## 页面与行为

只读核对 Figma「亮度」7:434 / 内容 7:687：固定页头，内容起点 (6,86)，
当前亮度卡片 324×112；普通选项 324×106、圆角36、内边距20/14，卡片间距8，
最后自动亮度卡片前间距9。字体、颜色和开关复用共享组件。

- 当前亮度显示固件目标值 `Nnit`，进入页面及操作后读取；不是面板亮度的实测值。
- `600nit` / `1200nit` 点击即应用，保留原有自动亮度开关状态；开启自动时后续光感可再调整。
- `自定义` 按用户要求仅预留，不绑定点击，不跳转、不弹出也不改变亮度。
- 自动亮度跟随固件当前状态；关闭时保留当前目标值，防止落回未初始化的手动值。
- 无 `2000nit` 选项。缺少新宿主能力时显示不可用，不调用缺失接口。
- 停用模块撤销页面和回调，不擅自回滚用户已经应用的系统设置。

## 构建与验证

在持有 Chaos SDK 和精确目标的 Core 工程中：

```sh
python3 build.py --all --approve-cube all
clang -Wall -Wextra -Werror -I /path/to/Chaos-Core/sdk/include src/main.c tests/module.c -o /tmp/brightness-test
/tmp/brightness-test
```

业务只依赖公开的 `cube_plugin.h`；独立开发时把对应版本的 SDK include 路径传给编译器。
支持 p67-3.101.043 和 n67-3.1.190，分别生成精确目标包；不可跨目标复用。
主机单测、Core ARM 模型与精确固件接口验证分别记录在 Core 的 ROADMAP；真机待验。

本地独立 Git 仓库通过 Submodule 纳入 Core。远端尚未创建或推送，发布前需提供可获取的远端。


2026-12-11：通过公共数字输入会话接入纯数字九宫格。确认才应用，返回取消，空值、
超范围和溢出输入保留原设置。键盘模块自身增加“数字测试”；业务页面与按键均由共享组件绘制。
