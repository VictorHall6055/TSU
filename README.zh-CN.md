# TSU (Tesla SuperUser)

[简体中文](README.md) · [中文镜像](README.zh-CN.md)

**面向 2021 款特斯拉 Model 3（Intel Atom / MCU2，车机固件 `2026.300.12`）的超级权限（SuperUser）车机增强与小米 CarWith（ICCOA CarLink）全功能原生套件。**  
零只读根分区（`/`、`/usr`、`/etc`）写入、不修改 `dm-verity`、全程保持 `QtCar` 与 `QtCarServer` 原厂 `AppArmor (enforce)`、所有编译产物严格校验 **`0 YMM/ZMM`**（Intel Goldmont 零 AVX/AVX2），全部增强功能均支持实时开关或一键恢复原厂。

<p>
  <img alt="适配芯片：Intel Atom (MCU2)" src="https://img.shields.io/badge/%E9%80%82%E9%85%8D%E8%8A%AF%E7%89%87-Intel%20Atom%20(MCU2)-d97706">
  <img alt="适配系统：2026.300.12" src="https://img.shields.io/badge/%E9%80%82%E9%85%8D%E7%B3%BB%E7%BB%9F-2026.300.12-2563eb">
  <img alt="实测车型：2021 Model 3" src="https://img.shields.io/badge/%E5%AE%9E%E6%B5%8B%E8%BD%A6%E5%9E%8B-2021%20Model%203-b91c1c">
  <img alt="许可证：GPL-3.0" src="https://img.shields.io/badge/%E8%AE%B8%E5%8F%AF%E8%AF%81-GPL--3.0-16a34a">
  <img alt="不提供 root 方法" src="https://img.shields.io/badge/root%20%E6%96%B9%E6%B3%95-%E4%B8%8D%E6%8F%90%E4%BE%9B-475569">
</p>

> [!IMPORTANT]
> **适配芯片与系统版本声明（请务必确认）：**  
> - **唯一实测适配环境**：**2021 款特斯拉 Model 3**，**Intel Atom（MCU2）**车机芯片（Atom A3950 / HD 505 `iHD`），系统固件 **`2026.300.12`**。  
> - **不适用范围**：AMD Ryzen（MCU3）车机及其他固件版本（如 `2026.2.11` 或更高版本）的偏移量与二进制签名完全不同，**请勿跨版本强行安装**（部署脚本与插件均含严格 MD5 / GNU Build ID 校验，不匹配会 fail-closed 拒绝加载）。  
> - **关于 root**：本项目仅面向你本人车辆已具备合法授权 root/SSH 环境的场景，**不提供任何 root 方法**——没有漏洞利用、没有提权教程、没有私钥。

---

## 界面预览（TSU v2.0.0 · 8 分栏原生界面）

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-home-dark.png" alt="TSU CarWith 投屏主页（夜间模式）"></td>
    <td width="50%" align="center"><img src="docs/images/preview-tab0-status-dark.png" alt="分栏 1 · 状态"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>CarWith 投屏主页</b>：有线 USB AOA + 5 GHz 无线待机连接（Intel VAAPI 硬解）</sub></td>
    <td align="center"><sub><b>分栏 1 · 状态</b>：纵向 CPU/内存/磁盘与温度监控、一键优化加速、BLE 广播与 5 GHz 热点</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-tab2-fullscreen-sentry.png" alt="分栏 3 · 全屏与哨兵"></td>
    <td width="50%" align="center"><img src="docs/images/preview-tab3-ota-dark.png" alt="分栏 4 · OTA 屏蔽"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>分栏 3 · 全屏与哨兵</b>：Atom 原生全屏 UI 与哨兵/召唤实时摄像头（CN 解锁 + 突破 60M 限流）</sub></td>
    <td align="center"><sub><b>分栏 4 · OTA 屏蔽</b>：5 项纯内存零写盘免重启 OTA 拦截</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-tab5-autopilot-dark.png" alt="分栏 6 · 辅助与 FSD"></td>
    <td width="50%" align="center"><img src="docs/images/preview-tab6-system-light.png" alt="分栏 7 · 系统与维护（日间模式）"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>分栏 6 · 辅助与 FSD</b>：智能召唤 1000m（绕过 15m/地库漂移）、解除泊车限制、FSD 与红绿灯控制</sub></td>
    <td align="center"><sub><b>分栏 7 · 系统与维护（日间模式）</b>：Atom 浏览器 1G/1.5G/2G + 512MB 缓存 + 广告拦截 + 维护/重启</sub></td>
  </tr>
</table>

---

## 预编译下载（仅限 `2026.300.12` Atom MCU2）

> [!TIP]
> 请直接前往仓库右侧 **[Releases](https://github.com/VictorHall6055/TSU/releases)** 下载最新打包好的独立 Windows 一键安装/卸载工具 `TSU-Manager.exe`（内置全部编译产物、`0 YMM/ZMM` 校验通过的持久化脚本与独立「关于」窗口）。

| 文件 | 用途 | 适用范围 |
| --- | --- | --- |
| `TSU-Manager.exe`（[Releases](https://github.com/VictorHall6055/TSU/releases) / [`releases/`](releases)） | Windows 一键检查状态 / 安装更新 / 仅停止运行 / 彻底卸载恢复原厂 | **仅限 2026.300.12 Intel Atom (MCU2)** |
| `TSU-Manager.exe.sha256` | SHA-256 校验文件 | 校验安装包完整性 |

---

## 核心功能详细介绍

### 1. 阿童木（Intel Atom / MCU2）车机深度性能优化
针对老款 Intel Atom 车机内存吃紧、浏览器卡顿、软解发热的痛点，在不写只读根分区的前提下进行全链路调优：
- **Atom 浏览器三挡调优（`1G / 1.5G / 2G`）**：通过 Linux cgroup v1 实时调整 `chromium` / `chromium-gpu` / `chromium-app` / `chromium-fullscreen` 内存配额；支持 **`512MB` 磁盘缓存 + `256MB` 媒体缓存**扩容、Chromium 原生 `URLBlocklist` **广告与追踪拦截**、`1.22×` 缩放降低 GPU 渲染负载与会话恢复。
- **一键优化加速**：安全清空过长运行日志并释放 Linux PageCache（`drop_caches=1`），快速释放可用内存。
- **Goldmont 硬件 AES-NI + Intel VAAPI 硬解**：自研 128 位 XMM 硬件解密（[`src/stage4/mbedtls_aesni_atom.c`](src/stage4/mbedtls_aesni_atom.c)）+ Intel `iHD` VAAPI 零拷贝硬解；懒加载异步 ALSA 音频输出（空闲 5 秒自动关闭 PCM 与释放 `audioctl` 通道，零后台占用）。
- **纵向三行硬件监控**：每 2 秒采集 CPU 核数/占用率/温度、内存占用/温度、`/home` 磁盘占用与状态色进度条。

### 2. 哨兵模式远程查看 & 实时画面突破每日 60MB / 15 分钟流量限值
- **哨兵/召唤实时摄像头 CN 解锁**：采用「`/tmp` bind mount `libQtCarVAPI.so.1.0.0` + 纯内存注入 `QtCarServer`」方案（[`src/rootd/carwith_rootd.c`](src/rootd/carwith_rootd.c) 与 [`scripts/tsu_file_patches.sh`](scripts/tsu_file_patches.sh)），全程保持 `QtCarServer` 原厂 **`AppArmor (enforce)`**，彻底消除 `PEERSEC` 套接字拒绝。
- **永久突破每日 60MB / 15 分钟流量限值**：在 `QtCarServer` 内存中精准补丁 `WebcamManager::dataLimitReached`（`+0xaad360`）与 `WebcamManager::summonParkLimitReached`（`+0xaad5a0`）恒返回 `false`，并清零 `WEBCAM_dataMeterBytes / TimeMs`，彻底解决手机召唤/哨兵查看时报错 **「行程前摄像头不可用 · 已达到每日数据限值」** 的断流问题。

### 3. 智能召唤解除 15 米限制 & 地库漂移绕过（纯车机端实现）
针对 `2026.300.12` 国行系统切换至 ASS（高级智能召唤）后近距离围栏缩至 15 米、地库 GPS 漂移导致频繁提示「请靠近车辆（`phone_too_far`）」的问题，无需手机端任何模块，在 `summon_1000m` 开关内实现车机端三层联动绕过：
- **GUI 层（`libQtCarGUI.so.1.0.0`）**：`SelfparkManager` 4 处补丁（[`src/plugin/carwith_tweaks.cpp`](src/plugin/carwith_tweaks.cpp)）将 `LeashTravel / LeashProximity` 强制输出为 `1000.0m`。
- **VAPI → DAS 报文层（`libQtCarVAPI.so.1.0.0`）**：在 `PhoneLocationStatusMessage::assembleMessage`（`+0x733eb0`，206B 纯 Goldmont 指令）将发给 AP 电脑（DAS）判定手机距离的报文实时同步为车辆自身定位（国行取 `LOC_estimatedLat/Lon`，海外取 `LOC_geoLat/Lon`）+ `3.0m` 精度；**同时保持目标点报文 `SummonGoalMessage` 原厂不动**，「来找我」与「前往目标」仍按真实坐标行驶。
- **CarServer 层（`QtCarServer`）**：纯内存放行 `CarAPIUtils::isTooFarFromVehicle`（`+0x927050`）与 `autoparkRequest` 精度门控（`+0x9280f2`），地库低精度定位不再被拦截。

### 4. D 挡娱乐功能 & 辅助驾驶/FSD 增强
- **D 挡娱乐放行**：支持 **行驶中观看剧场**（`FEATURE_disablePassengerPlay=false`、`GUI_theaterIsLimitedToAudioOnly=false` 等）、**车鱼视听（Vohico）行驶放行**（`/tmp` bind mount `ChromiumWebAppAdapter`）、**行驶中游戏模式**、**行驶中个性喇叭**（不改动原厂 `GUI_disableHorn`）与 **座椅调节放行**。
- **辅助驾驶与 FSD 增强**：支持 **解除泊车界面限制**（AP 仍判定真实安全带）、**自动换挡**（GUI + VAPI）、**AP 速度限制放开**、**FSD 控制权与驻车控制面板**（完整保留「特斯拉辅助驾驶」菜单且修复冻结重启）、**红绿灯与停车标志控制**。
- **Atom 原生全屏 UI（免重启）**：纯内存解锁可视化全屏拖动条，不修改原厂 3D 车模，挂挡自动收起。

### 5. 五项纯内存 OTA 屏蔽 & QtCar 防重启补丁
- **5 项纯内存 OTA 屏蔽**：`va.tesla.cn` 域名黑洞与 `SoftwareUpdateManager::schedulerPopup` 弹窗抑制、`canUpdate()` 强制返回 `0`、状态栏/调度栏更新项屏蔽、挂挡更新弹窗拦截，**零写盘、免重启实时生效**。
- **QtCar 防重启补丁**：`/tmp` bind mount `libQtCarUtils.so.1.0.0` 拦截 `CarConfigChangeProcessRestarter::restartProcess()`，防止切换配置或 EAP 模块触发中控意外重启。

### 6. 小米 CarWith（ICCOA CarLink）有线 + 5 GHz 无线投屏
- **有线 USB AOA + 5 GHz 自愈热点**：内置 `cw0` SoftAP（`TeslaCW-5G`，信道 149）与内置 DHCP/NAT（显式阻断通往车机内网 `192.168.90.0/24` 的转发）；自动监听并接管 `bsa_server` 蓝牙广播（`0xFCFB`）。
- **三种原生比例画布与原生交互**：全屏优先 / 分屏优先 / 自适应铺满、XRender 双线性滤波、原生多指触控透传、左方向盘滚轮切歌/暂停、倒车/盲区自动避让与延时恢复。

### 7. 持久化机制与硬重启自启
- 持久化安装目录：`/opt/games/var/TSU/`（自动保存 SHA-256 校验的运行包、`boot.sh`、`uninstall.sh`、`settings.conf` 与配对密钥 `link_state/`，每 30 秒增量同步）。
- **休眠唤醒 / 软重启 QtCar**：自动保持与恢复；**双滚轮硬重启**后可在你已有的 root 启动脚本中加入一行即可 5 秒自动恢复：
  ```sh
  [ -f /opt/games/var/TSU/boot.sh ] && sh /opt/games/var/TSU/boot.sh >/tmp/tsu-boot.log 2>&1 &
  ```

---

## 从源码构建

详见 **[构建指南（简体中文）](docs/BUILD.zh-CN.md)** · **[Build guide (English)](docs/BUILD.md)**：

```powershell
py -3.13 -m pip install -r requirements-build.txt
$env:ZIG = "<path-to>\zig.exe"    # Zig 0.14.1
$env:CARWITH_SDK_INCLUDE = "<path-to>\sdk\usr\include"
$env:CARWITH_QT4_INCLUDE = "<path-to>\qt4\usr\include\qt4"
$env:CARWITH_SYSLIB_DIR = "<path-to>\syslibs\usr\lib"
$env:CARWITH_ICCOA_DIR = "<path-to>\touareg-iccoa"
py -3.13 .\build_stage4.py
py -3.13 .\build_manager_exe.py
```

---

## ⚠️ 免责声明（Disclaimer）

> [!CAUTION]
> **在编译、安装或使用本软件前，请务必仔细阅读并充分理解以下条款：**
>
> 1. **非官方独立项目**：本项目为独立的非商业爱好者技术研究项目，**与特斯拉（Tesla, Inc.）、小米集团（Xiaomi）、ICCOA/CarLink 联盟、博通（Broadcom）及任何整车或手机厂商均无任何关联，亦未获得其授权、赞助或认可**。
> 2. **不提供任何 root 方法**：本仓库**不包含、不分发、也不提供**任何车机漏洞利用、提权教程、私钥或绕过车辆访问控制的方法。请仅在你本人拥有或拥有合法修改授权的车辆与设备上使用。
> 3. **“按现状”提供与风险自担**：在汽车中控信息娱乐系统上运行第三方软件可能导致中控重启、界面异常、网络连接中断、OTA 异常或影响原厂质保。本软件按 **“现状（AS IS）”** 提供，**不附带任何明示或默示的担保**；作者 **一缕微光** 不对因使用或无法使用本软件所导致的任何车辆损坏、数据丢失、质保失效、法律纠纷或人身财产损失承担任何责任。
> 4. **行车安全与合规要求**：
>    - **安装、调试、切换实验性开关、进入维护模式（Service Mode）以及执行重启操作，必须且只能在安全停车并挂入 P 挡的状态下进行。**
>    - **严禁驾驶员在行车过程中观看视频或操作设置/调试界面。** 开启「智能召唤 1000m」等增强功能时，**务必保持车辆在肉眼可见范围内且确保周围环境安全**；D 挡娱乐、OTA 屏蔽等增强功能均默认关闭，请严格遵守所在地区的交通法规，一切安全与合规责任由使用者自行承担。
> 5. **版本限制与开源禁止倒卖**：所有二进制偏移与 Build ID 仅在 **2021 款 Model 3 Intel Atom（MCU2）车机版本 `2026.300.12`** 上实车验证，严禁在 AMD Ryzen（MCU3）或未验证固件上强行加载。本项目以 **GPL-3.0** 协议完全免费开源，严禁任何形式的倒卖、加密二次打包或商业收费。

---

## ❤️ 支持与赞赏

如果 **TSU (Tesla SuperUser)** 对你有帮助，欢迎请作者喝一杯咖啡！

<table align="center">
  <tr>
    <td align="center" width="300">
      <a href="https://buymeacoffee.com/victorhall6055" target="_blank">
        <img src="https://img.shields.io/badge/Buy%20Me%20A%20Coffee-Sponsor-FFDD00?style=for-the-badge&logo=buy-me-a-coffee&logoColor=black" alt="Buy Me A Coffee" width="240" />
      </a>
      <br/><br/>
      <a href="https://buymeacoffee.com/victorhall6055">BUY ME A COFFEE</a>
    </td>
    <td align="center" width="300">
      <img src="docs/images/sponsor_qr.png" alt="微信赞赏码 1" width="220" />
    </td>
    <td align="center" width="300">
      <img src="docs/images/sponsor_p4can.jpg" alt="微信赞赏码 2" width="220" />
    </td>
  </tr>
</table>
