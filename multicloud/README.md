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

## Linux P0 首页预览

在独立的 OrcaSlicer 2.6-dev (290f2d75) 安装副本中，覆盖 resources/web/homepage/index.html，复制 multicloud 到副本根目录，运行 `/usr/bin/python3 -IB multicloud/launch.py`。仅供本机测试，勿直接执行共享目录下未审核的脚本。启动器向首页写入两项隔离自检的版本和结果，使用独立 --datadir，不启动其他切片器；需要前述原厂组件和本机约定的安装路径。未编译新内核、未实现两个新增品牌的云登录。verify_home.py 用离线 Chromium 调用侧栏显示函数检查渲染，不代表原生 WebView 验收。

## 验收进度
- [x] 两个外部组件的离线启动与检查；不打包厂商库、DAT、账号或设备数据。
- [ ] 确认第三方接入及再分发条款。源码许可不等于二进制或服务授权。
- [ ] 单独授权，获取本人绑定的设备和在线状态；退出单一品牌不影响其他账号。
- [ ] 验证多人权限与手机共存。跨网发送经人工确认的测试任务，电脑关机，另一成员手机检查任务、清台后重打。分别记录各品牌结果；不以局域网代替。
- [ ] 合入账号与设备页，回归拓竹，发布 Windows/Linux 构建。
