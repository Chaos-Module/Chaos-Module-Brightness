# Chaos-Module-Brightness

继承 Core AGENTS.md 的 Apache-2.0、独立业务仓、精确目标、ABI 和小粒度提交要求。
本仓是 CBA1 原生 C Cube 包，源码位于 src/main.c；不创建空 Rust crate。
只能使用公开 Chaos Cube SDK；不得加入固件地址、寄存器或私有 LVGL 布局。
全部 UI 通过宿主 row 调用 Chaos-UI-Components。以 Figma 7:434 的亮度设计为准，
用户明确移除 2000nit；自定义入口只显示，不绑定事件。
先提交本仓，再更新 Core gitlink。主机/ARM 模型通过不等于真机通过。
