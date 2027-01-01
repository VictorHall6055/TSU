# TSU (Tesla System Utilities)

[English](README.md) · [简体中文](README.zh-CN.md)

**面向 2021 款特斯拉 Model 3（Intel Atom / MCU2，固件版本 `2026.300.12`）的原生车机系统增强与小米 CarWith（ICCOA CarLink）全功能套件。**

<p>
  <img alt="适配芯片：Intel Atom (MCU2)" src="https://img.shields.io/badge/%E9%80%82%E9%85%8D%E8%8A%AF%E7%89%87-Intel%20Atom%20(MCU2)-d97706">
  <img alt="适配系统：2026.300.12" src="https://img.shields.io/badge/%E9%80%82%E9%85%8D%E7%B3%BB%E7%BB%9F-2026.300.12-2563eb">
  <img alt="实测车型：2021 Model 3" src="https://img.shields.io/badge/%E5%AE%9E%E6%B5%8B%E8%BD%A6%E5%9E%8B-2021%20Model%203-b91c1c">
  <img alt="许可证：GPL-3.0" src="https://img.shields.io/badge/%E8%AE%B8%E5%8F%AF%E8%AF%81-GPL--3.0-16a34a">
</p>

> [!IMPORTANT]
> **适配芯片与系统版本声明：**  
> - **唯一实测适配环境**：**2021 款特斯拉 Model 3**，**Intel Atom（MCU2）**车机芯片，系统固件 **`2026.300.12`**。  
> - **不适用范围**：AMD Ryzen（MCU3）车机、其他固件版本（如 `2026.2.11` 或更高版本）的偏移与二进制签名完全不同，**请勿跨版本强行安装**（部署脚本与插件均含严格 MD5 / GNU Build ID 校验，不匹配会自动 fail-closed 拒绝加载）。  
> - **零破坏设计**：零写入只读根分区（`/`、`/usr`、`/etc`）、不修改 `dm-verity`、全程保持 `QtCar` 与 `QtCarServer` 原厂 `AppArmor (enforce)`、全部 ELF 严格校验 **`0 YMM/ZMM`**（Goldmont 零 AVX/AVX2）。  
> - **不提供 Root 方法**：本项目仅面向已具备合法授权 SSH/root 环境的车辆，不提供任何提权漏洞或私钥。

---

## 界面预览

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-home-dark.png" alt="TSU CarWith 主页（夜间模式）"></td>
    <td width="50%" align="center"><img src="docs/images/preview-home-light.png" alt="TSU CarWith 主页（日间模式）"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>CarWith 投屏主页（夜间）</b>：有线 USB AOA + 5 GHz 无线待机连接</sub></td>
    <td align="center"><sub><b>CarWith 投屏主页（日间）</b>：自动跟随车机日夜间模式切换</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-settings-dark.png" alt="TSU 高级设置界面"></td>
    <td width="50%" align="center"><img src="docs/images/preview-settings-advanced.png" alt="TSU 车机增强与辅助功能"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>状态与连接管理</b>：纵向 CPU/内存/磁盘温度监控、BLE 广播与 5 GHz 热点</sub></td>
    <td align="center"><sub><b>高级功能与车机增强</b>：全屏 UI、哨兵摄像头、OTA 屏蔽、D 挡娱乐与辅助驾驶</sub></td>
  </tr>
  <tr>
    <td width="50%" align="center"><img src="docs/images/preview-settings-keypad.png" alt="热点密码屏幕数字键盘"></td>
    <td width="50%" align="center"><img src="docs/images/sponsor_qr.png" width="220" alt="一缕微光 的赞赏码"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>屏幕数字键盘</b>：中控屏直接修改 5 GHz 热点密码并实时生效</sub></td>
    <td align="center"><sub><b>关于页内置赞赏码</b>：车机 TSU 第 8 栏与 Windows 工具均已内置</sub></td>
  </tr>
</table>

---

## 核心功能详细介绍

### 1. 阿童木（Intel Atom / MCU2）车机深度性能优化
- **浏览器三挡性能调优**：支持 `1G / 1.5G / 2G` 内存上限切换、`512MB` 磁盘缓存扩容、内置广告拦截规则、网页 `1.22×` 缩放与会话恢复。
- **硬件加速投屏（`0 AVX`）**：自研 Intel Goldmont 128 位 XMM AES-NI 硬件解密 + Intel `iHD` VAAPI 零拷贝硬解；懒加载异步 ALSA 音频输出（空闲 5 秒自动关闭 PCM 与释放 `audioctl` 通道，零后台占用）。
- **一键优化释放内存**：安全清理过长运行日志并释放 Linux PageCache（`drop_caches=1`），快速缓解 Atom 内存吃紧。
- **纵向实时硬件监控**：每 2 秒采集 CPU 占用率与温度、内存占用与温度、`/home` 磁盘占用，异常状态高亮提示。

### 2. 哨兵模式远程查看 & 实时画面突破每日 60MB / 15 分钟流量限值
- **哨兵/召唤实时摄像头 CN 解锁**：采用「`/tmp` bind mount `libQtCarVAPI.so.1.0.0` + 纯内存注入 `QtCarServer`」方案，全程保持 `QtCarServer` 原厂 `AppArmor (enforce)`，彻底避免 `PEERSEC` 套接字拦截。
- **永久突破每日 60MB / 15 分钟数据限值**：在 `QtCarServer` 内存中精准补丁 `WebcamManager::dataLimitReached`（`+0xaad360`）与 `WebcamManager::summonParkLimitReached`（`+0xaad5a0`）恒返回 `false`，并清零 `WEBCAM_dataMeterBytes / TimeMs`，彻底解决「行程前摄像头不可用 · 已达到每日数据限值」断流问题。

### 3. 智能召唤解除 15 米限制 & 地库漂移绕过（纯车机端实现）
针对 `2026.300.12` 国行系统切换至 ASS（高级智能召唤）后近距离围栏缩水至 15 米、地库 GPS 漂移频繁提示「请靠近车辆（`phone_too_far`）」的问题，无需手机端任何模块，在 `summon_1000m` 开关内实现三层联动绕过：
- **GUI 层（`libQtCarGUI.so.1.0.0`）**：`SelfparkManager` 4 处补丁将 `LeashTravel / LeashProximity` 强制为 `1000.0m`。
- **VAPI → DAS 报文层（`libQtCarVAPI.so.1.0.0`）**：补丁 `PhoneLocationStatusMessage::assembleMessage`（`+0x733eb0`，206B 纯 Goldmont 指令），将发给 AP 电脑（DAS）判定手机距离的报文实时同步为车辆自身定位（国行 `LOC_estimatedLat/Lon` / 海外 `LOC_geoLat/Lon`）+ `3.0m` 精度；**同时保持目标点报文 `SummonGoalMessage` 原厂不动**，「来找我」与「前往目标」仍按真实坐标行驶。
- **CarServer 层（`QtCarServer`）**：纯内存放行 `CarAPIUtils::isTooFarFromVehicle` 与 `autoparkRequest` 精度门控，地库低精度定位不再被拒。

### 4. D 挡娱乐功能 & 个性驾驶增强
- **D 挡娱乐放行**：支持**行驶中剧场模式**、**车鱼视听（Vohico）行驶放行**、**行驶中游戏模式**，同时支持**行驶中个性喇叭**与**副驾/主驾座椅调节放行**。
- **辅助驾驶与 FSD 增强**：支持**解除泊车界面限制**（AP 仍判定真实安全带）、**自动换挡**（`isSmartShiftAllowed` / `isAutoshiftDriveReverseAllowed`）、**AP 速度限制放开**、**FSD 控制权 / 驻车控制面板**（保留「特斯拉辅助驾驶」菜单且修复冻结重启）、**红绿灯与停车标志控制**。
- **Atom 原生全屏 UI**：纯内存解锁可视化全屏拖动条，不修改原厂 3D 车模。

### 5. 五项纯内存 OTA 屏蔽 & QtCar 防重启补丁
- **5 项纯内存 OTA 拦截**：`va.tesla.cn` 域名黑洞与弹窗抑制、`canUpdate` 强制返回 `0`、状态栏/调度栏更新项屏蔽、挂挡更新拦截，**零写盘、免重启实时生效**。
- **QtCar 防重启补丁**：`/tmp` 挂载 `libQtCarUtils.so.1.0.0` 拦截 `CarConfigChangeProcessRestarter::restartProcess()`，防止切换配置/EAP 模块触发中控意外重启。

### 6. 小米 CarWith（ICCOA CarLink）有线 + 5 GHz 无线投屏 & 独立安装工具
- **双通道投屏**：有线 USB AOA（含 xHCI 限流保护）+ 自愈 `5 GHz` SoftAP（`TeslaCW-5G`）+ 自动接管 `bsa_server` 蓝牙广播（`0xFCFB`）。
- **独立 Windows 一键安装/卸载工具**：[`releases/TSU-Manager.exe`](releases/TSU-Manager.exe)，内嵌完整编译包与持久化脚本（支持 `/opt/games/var/TSU` 重启自启），提供检查连接、一键安装/更新、仅停止、彻底卸载恢复原厂，以及独立「关于」窗口。

---

## 预编译下载（仅限 `2026.300.12` Atom MCU2）

| 文件 | 说明 |
| --- | --- |
| [`releases/TSU-Manager.exe`](releases/TSU-Manager.exe) | Windows 一键安装 / 更新 / 停止 / 彻底卸载恢复原厂工具（含「关于」页与赞赏码） |
| [`releases/TSU-Manager.exe.sha256`](releases/TSU-Manager.exe.sha256) | SHA-256 校验文件 |

---

## 从源码编译

详见 [`docs/BUILD.zh-CN.md`](docs/BUILD.zh-CN.md)：

```powershell
$env:ZIG = "<path-to>\zig.exe"
$env:CARWITH_SDK_INCLUDE = "<path-to>\sdk\usr\include"
$env:CARWITH_QT4_INCLUDE = "<path-to>\qt4\usr\include\qt4"
$env:CARWITH_SYSLIB_DIR = "<path-to>\syslibs\usr\lib"
$env:CARWITH_ICCOA_DIR = "<path-to>\touareg-iccoa"
py -3.13 build_stage4.py
py -3.13 build_manager_exe.py
```

---

## 免责声明 (Disclaimer)

1. 本项目仅用于个人学习、技术研究与交流，**不提供任何 Root 方法、漏洞利用或私钥**。
2. 本版本专用于 **2021 款特斯拉 Model 3（Intel Atom / MCU2）`2026.300.12`** 系统，其他车型、芯片（如 AMD Ryzen）或系统版本请勿直接使用。
3. 所有补丁均在 `/tmp` 或纯内存运行，零写入只读根分区并支持随时一键恢复原厂；但启用驾驶辅助、自动泊车、D 挡娱乐或智能召唤增强功能均存在潜在风险，使用时请务必遵守交通法规并在安全环境下操作（召唤时须保持车辆在肉眼可见范围内）。
4. 因使用本项目产生的一切车机异常、车辆损坏、违章或人身财产损失均由使用者自行承担，作者 **一缕微光** 不承担任何法律及连带责任。
5. 本项目以 GPL-3.0 协议完全免费开源，严禁任何形式的倒卖、加密二次打包或商业收费。

---

## 赞赏支持

如果本项目对你有帮助，欢迎微信扫码支持作者 **一缕微光**：

<p align="left">
  <img src="docs/images/sponsor_qr.png" width="240" alt="一缕微光 的赞赏码">
</p>
