# OrcaSlicer MultiCloud · P0

团队目标：保留拓竹、闪铸 AD5X、快造 U1 的官方云和手机 App。这里是 Linux x86-64 独立验证工具，不是可登录的发行版。上游基线 fa21be18c6b6970599be332819992f654b23bb64。AGPL-3.0，见 ../LICENSE.txt。

## 复现
仅用可信原厂组件，需 Arch Linux、Python 3、bubblewrap、G++。三个参数均为绝对路径。FF 指向解包的 Flash Studio 1.7.9 根目录；SRC 指向 [原厂 1.7.9](https://github.com/FlashForge/Orca-Flashforge/tree/70f2359ba8b4bc8ff9e54818a4bb1d05e56e7856/src/slic3r/GUI/FlashForge) 的 FlashNetwork.h、FlashNetworkIntfc.h、FlashNetworkIntfc.cpp 所在目录；SM 指向 Snapmaker Orca 解包目录。不要使用 FlashForge 默认分支（要求 3.0.0）。

```bash
cd multicloud
python3 -B -m unittest
bash check.sh flash "$FF/bin"
TMPDIR="${TMPDIR:-$HOME/.cache}" bash init.sh "$SRC" "$FF"
bash check.sh snap "$SM/resources"
```

脚本在独立网络和临时 HOME 中运行厂商组件，不挂载个人配置；编译器在沙箱外执行。exports.txt 取自上述标签 FlashNetworkIntfc.cpp 的 INIT_FUNC_PTR 第二参数。实测 3.4.0、119 个符号全部解析、FLASH_INIT_OK。快造 CLI 1.11.2 启动并通过本机 /api/health（ipc_server、web_server、回环地址），参考 [GatewayProtocol](https://github.com/Snapmaker/OrcaSlicer/blob/4e2cec3ab81a332c18b27d05e69ddbc63438189a/src/slic3r/Utils/GatewayProtocol.cpp)。没有向打印机发指令。

## 无需构建的巡检（2026-12-23）

从本目录运行 `bash check.sh flash "$FF/bin"`，需保留原厂相邻 resources/data/FLASHNETWORK9.DAT。输出 initialized=true 才算 SDK 初始化成功。快造可直接 `bash check.sh snap-image /绝对路径/Snapmaker.AppImage`（只使用可信官方文件；依赖 squashfs-tools，读取偏移时在宿主运行 AppImage runtime）。临时提取 CLI 和 web/flutter_web，结束后清理。只提取 CLI 的实测结果为健康检查失败。healthy=true 不代表已经登录。C++ 初始化示例保留用于交叉验证。

## Windows / Linux x64 安装目录预检

`python preflight.py "闪铸安装根目录" "快造安装根目录"`（Windows 可用 `py -3` 替换 `python`，Linux 使用解包目录）。仅检查原厂 SDK、配置和 Gateway、网页入口文件是否存在且非空，不读账号，不证明云可用。退出码 0 表示文件齐全，1 表示缺件。Windows 路径按官方源码推定，待原生实测。

## 品牌云设置与中文启动

正常启动不运行组件探针、不展示样机卡片。Linux 预览版用独立安装副本的 multicloud/launch.py 和 --datadir，首次使用简体中文。已有语言偏好与隐身设置不覆盖。预检工具仅供手动诊断。

原生构建在偏好设置 → 在线 → 云服务提供商下，使用 orca、bbl、flashforge、snapmaker 独立保存选择。隐身模式下禁用云开关。Linux 端按开关显示独立面板入口；保存开关不等于已联网；不按机型筛选。原版二进制不会显示新增原生设置，需从分支编译。

## Linux 云面板 · 开发版

`bash build-panel.sh "$SRC" "$RUNTIME"`：使用上文 1.7.9 对应头文件及包装源码；运行环境需要 GTK3、PyGObject、WebKit2 4.1、squashfs-tools。RUNTIME 是独立 MultiCloud 安装根目录，非系统安装目录。应用进程与面板都使用同一独立数据目录。原生入口需重新编译，过渡期可在应用图标菜单选择单次预览，需先由用户关闭隐身模式。原厂软件不必运行，仍依赖可信的本机安装文件。

- 快造（Linux 原生构建）：首页侧栏「快造云 · 设备」「快造账号」切换同一 SnapPane，不另开切片器；返回近期文件隐藏面板，关闭品牌或开启隐身会停用组件。账号页仍由厂商提供，不等于拓竹式原生账号卡。仅允许本机 Gateway 同源导航，跨域授权流程待实测。上传页目前仅校验 HTML，不传文件。`bash check.sh snap-pages "$SM_IMAGE"` 在断网沙箱验证页面。正常窗口在线时使用独立目录，不导入其他软件的授权信息。
- 闪铸（Linux 源码）：FlashPane 在首页右侧显示原生账号、短信验证码、设备列表、刷新及清除本机会话控件。独立 SDK 子进程通过 stdin/stdout 交换 JSON，不将验证码写入临时文件或命令行。仍保留旧 GTK 探针。当前本地组件位置沿用 ~/AppImages/flash-studio-1.7.9，发行包路径发现待完善。实际短信授权和云端设备仍待本人联调。
- 验证工具 verify_flash_ipc.py 在断网及临时 HOME 下驱动真实 SDK，验证 ready、未登录列表拒绝、无效输入、清除本机会话和 EOF 退出。test_flash_embed.cpp 编译后同样断网运行，验证一个 wx 顶层窗口、真实 SDK ready 和空登录拒绝。上述结果不证明真实账号授权、手机共存或云传输成功。
- 独立预览曾由用户确认快造登录及设备显示。嵌入版只通过断网 wx 组件测试（test_embed.cpp，test_gateway.py 在临时 HOME 和 /vendor 挂载下运行），未验证整机登录、手机共存、传输或打印。关闭窗口不会向打印机发送指令。Windows 尚无对应面板。

## 验收进度
- [x] 两个外部组件的离线启动与检查；不打包厂商库、DAT、账号或设备数据。
- [ ] 确认第三方接入及再分发条款。源码许可不等于二进制或服务授权。
- [ ] 单独授权，获取本人绑定的设备和在线状态；退出单一品牌不影响其他账号。
- [ ] 验证多人权限与手机共存。跨网发送经人工确认的测试任务，电脑关机，另一成员手机检查任务、清台后重打。分别记录各品牌结果；不以局域网代替。
- [ ] 合入账号与设备页，回归拓竹，发布 Windows/Linux 构建。