/*
 * Reversible in-memory DataValue & binary tweaks for TSU on Tesla Atom 2026.300.12.
 * Every offset and byte signature is offline-verified against Atom 2026.300.12 binaries.
 */
#include <QtCore/QObject>
#include <QtGui/QApplication>
#include <QtGui/QWidget>
#include "carwith_values.h"
#include "carwith_tweaks.h"
#include "../common/carwith_build.h"
#include "../common/carwith_protocol.h"

#include <X11/Xatom.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <errno.h>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#undef Bool
#undef Status

namespace carwith {
namespace {

struct TweakEntry {
    const char *name;
    bool onValue;
};

const TweakEntry kEntries[] = {
    {"FEATURE_disablePassengerPlay", false},
    {"FEATURE_ignorePassengerPlaySeatSensor", true},
    {"GUI_arcadePassengerPlayAllowed", true},
    {"GUI_theaterIsLimitedToAudioOnly", false},
    {"GUI_browserIsLimitedToAudioOnly", false},
    {"GUI_pesHornSoundEnabled", true},
    {"FEATURE_enableSeatAdjustment", true},
    {"GUI_suppressSoftwareUpdatePopup", true},
    {"GUI_mobileCameraAccessEnabled", true},
    {"FEATURE_CamViewerServiceEnabled", true},
};

struct TweakFeature {
    int first;
    int count;
};

/* Feature indices (24 total, published in _CARWITH_TWEAKS_V1):
 *  0: theater_drive         1: horn_drive            2: seat_adjust           3: block_ota
 *  4: atom_fullscreen       5: sentry_live_cam       6: qtcar_anti_reboot     7: ota_patch_can_update
 *  8: ota_patch_sched_bar   9: ota_patch_status_icon 10: ota_patch_gear_mgr
 * 11: vent_shutoff         12: vehicle_intro        13: fog_allowed          14: fog_button
 * 15: fog_model            16: paint_wrap           17: game_drive           18: traction_slider
 * 19: accel_3tier          20: summon_1000m         21: auto_shift           22: fsd_ctrl_master
 * 23: tls_master
 */
const TweakFeature kFeatures[] = {
    {0, 5},  /* 0: theater_drive */
    {0, 0},  /* 1: horn_drive */
    {6, 1},  /* 2: seat_adjust */
    {7, 1},  /* 3: block_ota */
    {0, 0},  /* 4: atom_fullscreen */
    {8, 2},  /* 5: sentry_live_cam */
    {0, 0},  /* 6: qtcar_anti_reboot */
    {0, 0},  /* 7: ota_patch_can_update */
    {0, 0},  /* 8: ota_patch_sched_bar */
    {0, 0},  /* 9: ota_patch_status_icon */
    {0, 0},  /* 10: ota_patch_gear_mgr */
    {0, 0},  /* 11: vent_shutoff */
    {0, 0},  /* 12: vehicle_intro */
    {0, 0},  /* 13: fog_allowed */
    {0, 0},  /* 14: fog_button */
    {0, 0},  /* 15: fog_model */
    {0, 0},  /* 16: paint_wrap */
    {0, 0},  /* 17: game_drive */
    {0, 0},  /* 18: traction_slider */
    {0, 0},  /* 19: accel_3tier */
    {0, 0},  /* 20: summon_1000m */
    {0, 0},  /* 21: auto_shift */
    {0, 0},  /* 22: fsd_ctrl_master */
    {0, 0},  /* 23: tls_master */
    {0, 0},  /* 24: autopark_ui (AutoparkManager + AutoparkControlsView) */
    {0, 0},  /* 25: fsd_park_panel (5 park/panel FSD flags) */
    {0, 0},  /* 26: fsd_das_force (2 DAS FSD force flags - HW3/EAP off by default) */
};

unsigned long long monotonicMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)(ts.tv_nsec / 1000000L);
}

const char *kOrigAtomName = "_TSU_TWEAK_ORIG_V2";

static int find_gui_base_cb(struct dl_phdr_info *info, size_t, void *data) {
    if (info->dlpi_name && strstr(info->dlpi_name, "libQtCarGUI.so")) {
        *static_cast<uintptr_t *>(data) = static_cast<uintptr_t>(info->dlpi_addr);
        return 1;
    }
    return 0;
}

const unsigned char kReturnOne6[]    = {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3}; /* mov eax,1; ret */
const unsigned char kRetAlOne3[]     = {0xb0, 0x01, 0xc3};                   /* mov al,1; ret */
const unsigned char kMovEaxOne5[]    = {0xb8, 0x01, 0x00, 0x00, 0x00};       /* mov eax,1 (replace call) */
const unsigned char kXorEax5[]       = {0x31, 0xc0, 0x90, 0x90, 0x90};       /* xor eax,eax; nop3 */
const unsigned char kNop2[]          = {0x90, 0x90};
const unsigned char kNop4[]          = {0x90, 0x90, 0x90, 0x90};
const unsigned char kNop6[]          = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
const unsigned char kJmp1b[]         = {0xeb, 0x1b};
const unsigned char kJmpApCtrl[]     = {0xe9, 0x81, 0x02, 0x00, 0x00, 0x90};
const unsigned char kRet1[]          = {0xc3};
const unsigned char kRetNop4[]       = {0xc3, 0x90, 0x90, 0x90};             /* ret; nop3 */
const unsigned char kXorEaxRetNop4[] = {0x31, 0xc0, 0xc3, 0x90};             /* xor eax,eax; ret; nop */
const unsigned char kXorEsiNop4[]    = {0x31, 0xf6, 0x90, 0x90};             /* xor esi,esi; nop2 */
const unsigned char kJmp13[]         = {0xeb, 0x13};
const unsigned char kJmp07[]         = {0xeb, 0x07};
const unsigned char kJmpBd00[]       = {0xe9, 0xbd, 0x00, 0x00, 0x00, 0x90};
/* Smart Summon 1000.0 (double 0x408f400000000000) pure x86-64 Goldmont 21-byte sequence */
const unsigned char kSummon1000m21[] = {
    0x48, 0xb8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x8f, 0x40, /* mov rax, 1000.0 */
    0x48, 0x89, 0x44, 0x24, 0x28,                               /* mov [rsp+0x28], rax */
    0x48, 0x89, 0xdf,                                           /* mov rdi, rbx */
    0x4c, 0x89, 0xee                                            /* mov rsi, r13 */
};
/* Type14 readDasSmartSummonMessage LeashTravel/Proximity 1000.0f (0x447a0000), preserves cmp dx for jbe */
const unsigned char kSummonType14_18[21] = {
    0xc7, 0x43, 0x18, 0x00, 0x00, 0x7a, 0x44, /* mov dword ptr [rbx+0x18], 1000.0f */
    0x90, 0x90, 0x90, 0x90, 0x90,
    0x66, 0x83, 0xfa, 0x10,                   /* cmp dx, 0x10 */
    0x90, 0x90, 0x90, 0x90, 0x90
};
const unsigned char kSummonType14_1c[21] = {
    0xc7, 0x43, 0x1c, 0x00, 0x00, 0x7a, 0x44, /* mov dword ptr [rbx+0x1c], 1000.0f */
    0x90, 0x90, 0x90, 0x90, 0x90,
    0x66, 0x83, 0xfa, 0x16,                   /* cmp dx, 0x16 */
    0x90, 0x90, 0x90, 0x90, 0x90
};

/* Atom 2026.300.12 verified original byte signatures (fail-closed) */
const unsigned char kOrigPushR15R14[4]     = {0x41, 0x57, 0x41, 0x56};
const unsigned char kOrigPushR14R13[4]     = {0x41, 0x56, 0x41, 0x55};
const unsigned char kOrigPushR13R12[4]     = {0x41, 0x55, 0x41, 0x54};
const unsigned char kOrigSetneSil[4]       = {0x40, 0x0f, 0x95, 0xc6};
const unsigned char kOrigSetgSil[4]        = {0x40, 0x0f, 0x9f, 0xc6};
const unsigned char kOrigAndR14Fe[4]       = {0x41, 0x83, 0xe6, 0xfe};
const unsigned char kOrigFogJe[6]          = {0x0f, 0x84, 0x99, 0x01, 0x00, 0x00};
const unsigned char kOrigJe13[2]           = {0x74, 0x13};
const unsigned char kOrigJe07[2]           = {0x74, 0x07};
const unsigned char kOrigAccelJne1[6]      = {0x0f, 0x85, 0xbc, 0x00, 0x00, 0x00};
const unsigned char kOrigAccelJne2[6]      = {0x0f, 0x85, 0x39, 0xff, 0xff, 0xff};
const unsigned char kMovEaxOne7[]          = {0xb8, 0x01, 0x00, 0x00, 0x00, 0x90, 0x90}; /* mov eax,1; nop2 */
const unsigned char kOrigExtVizMovzx[7]    = {0x0f, 0xb6, 0x05, 0xdb, 0x60, 0x5a, 0x01};
const unsigned char kOrigApJe9a[2]         = {0x74, 0x9a};
const unsigned char kOrigApJne1b[2]        = {0x75, 0x1b};
const unsigned char kOrigApJe67[2]         = {0x74, 0x67};
const unsigned char kOrigApJa3d[2]         = {0x77, 0x3d};
const unsigned char kOrigApCtrlJne[6]      = {0x0f, 0x85, 0x80, 0x02, 0x00, 0x00};
const unsigned char kOrigSummon18[21]      = {
    0xf3, 0x0f, 0x10, 0x45, 0x18, 0x4c, 0x89, 0xee, 0x48, 0x89, 0xdf,
    0xf3, 0x0f, 0x5a, 0xc0, 0xf2, 0x0f, 0x11, 0x44, 0x24, 0x28
};
const unsigned char kOrigSummon1c[21]      = {
    0xf3, 0x0f, 0x10, 0x45, 0x1c, 0x4c, 0x89, 0xee, 0x48, 0x89, 0xdf,
    0xf3, 0x0f, 0x5a, 0xc0, 0xf2, 0x0f, 0x11, 0x44, 0x24, 0x28
};
const unsigned char kOrigType14_18[21]     = {
    0x0f, 0x57, 0xc0, 0x66, 0x85, 0xc9, 0x0f, 0x85, 0x9b, 0x01, 0x00, 0x00,
    0x66, 0x83, 0xfa, 0x10, 0xf3, 0x0f, 0x11, 0x43, 0x18
};
const unsigned char kOrigType14_1c[21]     = {
    0x0f, 0x57, 0xc0, 0x66, 0x85, 0xc9, 0x0f, 0x85, 0x6c, 0x01, 0x00, 0x00,
    0x66, 0x83, 0xfa, 0x16, 0xf3, 0x0f, 0x11, 0x43, 0x1c
};

unsigned char g_vohico_allow_replacement[8] = {0};

struct PatchDef {
    const char *symbol;
    unsigned int offset;
    unsigned int length;
    const unsigned char *replacement;
    const unsigned char *expectedOrig;
    int feature;
};

/* 62 offline-verified Atom 2026.300.12 in-memory patches */
const PatchDef kPatchDefs[] = {
    /* 0..1: Feature 0 - "行驶中观看剧场" */
    {"_ZN12VideoManager28allowVideoPlaybackInAllGearsEv", 0, 6, kReturnOne6, nullptr, 0},
    {"_ZN12VideoManager30allowVideoAppWindowsInAllGearsEv", 0, 6, kReturnOne6, nullptr, 0},
    /* 2..5: Feature 1 - "行驶中个性喇叭" (2026.300.12 verified) */
    {"_ZN12VehicleUtils35customPedestrianWarningSoundAllowedEb", 0, 6, kReturnOne6, nullptr, 1},
    {"_ZN23ExternalSpeakerSettings27externalSpeakerStateChangedEv", 0x24, 5, kMovEaxOne5, nullptr, 1},
    {"_ZN21ExternalSoundDropdown23updateButtonAvailabiltyEv", 0x2a, 5, kXorEax5, nullptr, 1},
    {"_ZN21ExternalSoundDropdown17updateActiveStateEv", 0x8a, 5, kXorEax5, nullptr, 1},
    /* 6..7: Feature 0 - Theater launcher gates */
    {"_ZN12VehicleUtils18theaterModeAllowedEv", 0, 6, kReturnOne6, nullptr, 0},
    {"_ZN14TheaterManager14theaterAllowedEi", 0, 6, kReturnOne6, nullptr, 0},
    /* 8..14: Feature 1 - Second layer Boombox gates (2026.300.12 verified) */
    {"_ZN23ExternalSpeakerSettings18updateButtonStatesEv", 0x92, 5, kMovEaxOne5, nullptr, 1},
    {"_ZN23ExternalSpeakerSettings18updateButtonStatesEv", 0x10b, 5, kMovEaxOne5, nullptr, 1},
    {"_ZN23ExternalSpeakerSettings18updateButtonStatesEv", 0x121, 5, kMovEaxOne5, nullptr, 1},
    {"_ZN23ExternalSpeakerSettings18updateButtonStatesEv", 0x22d, 5, kMovEaxOne5, nullptr, 1},
    {"_ZN19ExternalSoundPlayer9playSoundEv", 0x25, 5, kXorEax5, nullptr, 1},
    {"_ZN22ExternalSpeakerManager12playASSSoundEb", 0xd5, 5, kXorEax5, nullptr, 1},
    {"_ZN23ExternalSpeakerSettings18makeBoomboxButtonsEv", 0x25b, 5, kXorEax5, nullptr, 1},
    /* 15: Feature 0 - startTheater() FrontDisplay bit clear (+0x728: 41 83 e6 fe -> nop4) */
    {"_ZN14TheaterManager12startTheaterERK11TheaterItemi", 0x728, 4, kNop4, kOrigAndR14Fe, 0},
    /* 16: Feature 0 - Vohico vtable allowInDrive slot (filled dynamically below) */
    {"VohicoChromiumWebAppWindow::allowInDrive vtable", 0, 8, g_vohico_allow_replacement, nullptr, 0},
    /* 17..18: Feature 4 - Atom MCU2 Fullscreen UI (2026.300.12 verified: bypass static boot cache!) */
    {"_ZN12VehicleUtils28supportsExtendedAutopilotVizEv", 0, 3, kRetAlOne3, nullptr, 4},
    {"_ZN12VehicleUtils45allowExtendedAutopilotVizForCurrentShiftStateEv", 0xf6, 7, kMovEaxOne7, kOrigExtVizMovzx, 4},
    /* 19..25: Feature 5 - Sentry Mode & Summon Live Camera GUI gates (full 7 functions verified) */
    {"_ZN12VehicleUtils22hasMobileDashcamViewerEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils26mobileDashcamViewerEnabledEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils16hasWebcamFeatureEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils15hasWebcamLocaleEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils21hasWebcamCapabilitiesEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils13webcamEnabledEv", 0, 6, kReturnOne6, nullptr, 5},
    {"_ZN12VehicleUtils20webcamSupportsSummonEv", 0, 6, kReturnOne6, nullptr, 5},
    /* 23: Feature 6 - QtCar Anti-Reboot patch (libQtCarUtils.so.1.0.0 2026.300.12 verified) */
    {"_ZN31CarConfigChangeProcessRestarter14restartProcessEv", 0, 4, kRetNop4, kOrigPushR15R14, 6},
    /* 24..27: Features 7..10 - OTA Update & Popup Blockers (Atom 2026.300.12 verified) */
    {"_ZN20SoftwareInstallPopup9canUpdateEv", 0, 4, kXorEaxRetNop4, kOrigPushR14R13, 7},
    {"_ZN21ScheduleStatusBarItem22updateAvailableChangedEv", 0x94, 4, kXorEsiNop4, kOrigSetneSil, 8},
    {"_ZN24SoftwareUpdateStatusItem10updateIconEv", 0x2a, 4, kXorEsiNop4, kOrigSetgSil, 9},
    {"_ZN21SoftwareUpdateManager11gearChangedEv", 0, 4, kRetNop4, kOrigPushR13R12, 10},

    /* === NEW patches adapted from VictorHall6055/patch-manager for Atom 2026.300.12 === */
    /* 28: Feature 11 - 副驾驶出风口关闭 */
    {"_ZN12VehicleUtils19supportsVentShutoffEv", 0, 3, kRetAlOne3, nullptr, 11},
    /* 29: Feature 12 - 车辆欢迎动画 */
    {"_ZN12VehicleUtils20supportsVehicleIntroEv", 0, 3, kRetAlOne3, nullptr, 12},
    /* 30: Feature 13 - 前雾灯开关许可 */
    {"_ZN12VehicleUtils21frontFogLightsAllowedEv", 0, 3, kRetAlOne3, nullptr, 13},
    /* 31: Feature 14 - 前雾灯按钮显示 (FogLightsContainer ctor +0x69 je -> nop6) */
    {"_ZN18FogLightsContainerC1EP11DisplayView5Style", 0x69, 6, kNop6, kOrigFogJe, 14},
    /* 32: Feature 15 - 前雾灯车型检测 */
    {"_ZN12VehicleUtils17hasFrontFogLightsEv", 0, 3, kRetAlOne3, nullptr, 15},
    /* 33..35: Feature 16 - 喷漆车间自定义车膜 (ColorizerEditingView CN checks) */
    {"_ZN20ColorizerEditingView20updateCopiedSkinBtnsEv", 0x1b, 2, kJmp13, kOrigJe13, 16},
    {"_ZN20ColorizerEditingView19onCachedFileChangedEv", 0x17, 2, kJmp07, kOrigJe07, 16},
    {"_ZN20ColorizerEditingView16onUsbAssetLoadedEv", 0x17, 2, kJmp07, kOrigJe07, 16},
    /* 36..38: Feature 17 - 行驶中允许游戏 */
    {"_ZN12GamesManager30gameIsEnabledInDriveShiftStateERKN16GamesInfoManager4GameE", 0, 6, kReturnOne6, nullptr, 17},
    {"_ZN18EmbeddedGameWindow12allowInDriveEv", 0, 6, kReturnOne6, nullptr, 17},
    {"_ZN31ArcadePassengerSeatSensorFilter20startOccupancyChecksEv", 0, 1, kRet1, nullptr, 17},
    /* 39: Feature 18 - 牵引力控制滑块 */
    {"_ZN12VehicleUtils24hasTractionControlSliderEv", 0, 3, kRetAlOne3, nullptr, 18},
    /* 40..41: Feature 19 - 加速模式显示三档 */
    {"_ZN18AccelerationSwitch12switchLabelsEb", 0x4e, 6, kJmpBd00, kOrigAccelJne1, 19},
    {"_ZN18AccelerationSwitch12switchLabelsEb", 0x115, 6, kNop6, kOrigAccelJne2, 19},
    /* 42..45: Feature 20 - 智能召唤距离 1000m (全部 4 处，与 patch-manager 100% 一致:
     * updateSmartSummonState +0x201/+0x235 写 [rsp+0x28] 供 r12 DataValue::setValue 读取，
     * readDasSmartSummonMessage +0x5b1/+0x5d0 覆写 Type14 LeashTravel/Proximity 1000.0f) */
    {"_ZN15SelfparkManager22updateSmartSummonStateERK21DasSmartSummonMessage", 0x201, 21, kSummon1000m21, kOrigSummon18, 20},
    {"_ZN15SelfparkManager22updateSmartSummonStateERK21DasSmartSummonMessage", 0x235, 21, kSummon1000m21, kOrigSummon1c, 20},
    {"_ZN15SelfparkManager25readDasSmartSummonMessageER21DasSmartSummonMessage", 0x5b1, 21, kSummonType14_18, kOrigType14_18, 20},
    {"_ZN15SelfparkManager25readDasSmartSummonMessageER21DasSmartSummonMessage", 0x5d0, 21, kSummonType14_1c, kOrigType14_1c, 20},
    /* 46..47: Feature 21 - 自动换挡 (GUI side; VAPI side handled by tsu_file_patches.sh) */
    {"_ZN12VehicleUtils19isSmartShiftAllowedEv", 0, 3, kRetAlOne3, nullptr, 21},
    {"_ZN12VehicleUtils30isAutoshiftDriveReverseAllowedEv", 0, 3, kRetAlOne3, nullptr, 21},
    /* 48..52: Feature 22 - FSD 控制权基础 (5项: 含 hasFullSelfDriving 保证"特斯拉辅助驾驶"选项可见;
     * 排除 hasFsdDestinationBehavior — 否则延迟注入时 FsdDestinationBehaviorModel 为 NULL 会在开启时 SIGSEGV) */
    {"_ZN12VehicleUtils13hasFSDControlEv", 0, 3, kRetAlOne3, nullptr, 22},
    {"_ZN12VehicleUtils33isCarLocalizedToFsdApprovedRegionEv", 0, 3, kRetAlOne3, nullptr, 22},
    {"_ZN12VehicleUtils15allowFSDControlEv", 0, 3, kRetAlOne3, nullptr, 22},
    {"_ZN12VehicleUtils18allowAutoEnableFsdEv", 0, 3, kRetAlOne3, nullptr, 22},
    {"_ZN8DasUtils18hasFullSelfDrivingEv", 0, 3, kRetAlOne3, nullptr, 22},
    /* 54..58: Feature 25 - FSD 驻车启动与面板 (5项按需开启) */
    {"_ZN12VehicleUtils9hasFsdAppEv", 0, 3, kRetAlOne3, nullptr, 25},
    {"_ZN12VehicleUtils19hasStartFsdFromParkEv", 0, 3, kRetAlOne3, nullptr, 25},
    {"_ZN12VehicleUtils27startFsdFromFsdPanelEnabledEv", 0, 3, kRetAlOne3, nullptr, 25},
    {"_ZN12VehicleUtils32enableStartFsdFromParkPreferenceEv", 0, 3, kRetAlOne3, nullptr, 25},
    {"_ZN8DasUtils23startFsdFromParkEnabledEv", 0, 3, kRetAlOne3, nullptr, 25},
    /* 59: Feature 26 - DAS 全自动驾驶强制启用 (1项, 仅真 FSD 硬件) */
    {"_ZN8DasUtils22fullSelfDrivingEnabledEv", 0, 3, kRetAlOne3, nullptr, 26},
    /* 58..61: Feature 23 - 红绿灯和停车标志 (GUI 4处; VAPI 5处 handled by tsu_file_patches.sh) */
    {"_ZN12VehicleUtils18hasFSDStopsControlEv", 0, 3, kRetAlOne3, nullptr, 23},
    {"_ZN12VehicleUtils24isFSDStopsControlAllowedEv", 0, 3, kRetAlOne3, nullptr, 23},
    {"_ZN12VehicleUtils23isStopsLocationApprovedEv", 0, 3, kRetAlOne3, nullptr, 23},
    {"_ZN12VehicleUtils15hasFSDStopsMapsEv", 0, 3, kRetAlOne3, nullptr, 23},
    /* 62..66: Feature 24 - 解除泊车界面限制 (AutoparkManager + AutoparkControlsView Atom 2026.300.12 verified) */
    {"_ZN15AutoparkManager19isAutoparkAvailableEv", 0x9c, 2, kNop2, kOrigApJe9a, 24},
    {"_ZN15AutoparkManager21isAutoUnparkAvailableEv", 0x3b, 2, kJmp1b, kOrigApJne1b, 24},
    {"_ZN15AutoparkManager13statusChangedEv", 0x1a7, 2, kNop2, kOrigApJe67, 24},
    {"_ZN15AutoparkManager27startAvailableAutoparkSpaceEv", 0x29, 2, kNop2, kOrigApJa3d, 24},
    {"_ZN20AutoparkControlsView13statusChangedEv", 0x119a, 6, kJmpApCtrl, kOrigApCtrlJne, 24},
};

static_assert(sizeof(kPatchDefs) / sizeof(kPatchDefs[0]) == 71, "kPatchCount mismatch");

} // namespace

CarWithTweaks::CarWithTweaks(Display *dpy) : d_(dpy) {
    memset(orig_, kOrigUnknown, sizeof(orig_));
    memset(wanted_, 0, sizeof(wanted_));
    if (d_) {
        atomOrig_ = XInternAtom(d_, kOrigAtomName, False);
        atomSettings_ = XInternAtom(d_, CARWITH_TWEAKS_ATOM, False);
        loadOriginals();
    }
    uintptr_t gui_base = 0;
    dl_iterate_phdr(find_gui_base_cb, &gui_base);
    memset(patches_, 0, sizeof(patches_));
    for (int i = 0; i < kPatchCount; ++i) {
        patches_[i].symbol = kPatchDefs[i].symbol;
        patches_[i].offset = kPatchDefs[i].offset;
        patches_[i].length = kPatchDefs[i].length;
        patches_[i].replacement = kPatchDefs[i].replacement;
        patches_[i].expectedOrig = kPatchDefs[i].expectedOrig;
        patches_[i].feature = kPatchDefs[i].feature;
        patches_[i].isData = false;
        if (i == 16) continue; /* Vohico vtable handled below */
        void *fn = dlsym(RTLD_DEFAULT, kPatchDefs[i].symbol);
        patches_[i].available = (fn != nullptr && patches_[i].length <= sizeof(patches_[i].original));
        patches_[i].address = fn ? reinterpret_cast<unsigned char *>(fn) + kPatchDefs[i].offset : nullptr;
        if (patches_[i].available && patches_[i].expectedOrig != nullptr) {
            if (memcmp(patches_[i].address, patches_[i].expectedOrig, patches_[i].length) != 0 &&
                memcmp(patches_[i].address, patches_[i].replacement, patches_[i].length) != 0) {
                std::fprintf(stderr, "[TSUTweaks] FAIL-CLOSED: unexpected bytes at %s+0x%x\n",
                             patches_[i].symbol, patches_[i].offset);
                patches_[i].available = false;
            }
        }
    }
    if (gui_base != 0) {
        /* Atom 2026.300.12 verified: TheaterWindow::allowInDriveEv = 0x2940ab0, Vohico vtable slot = 0x49babf0 */
        uintptr_t retOne = gui_base + 0x2940ab0;
        memcpy(g_vohico_allow_replacement, &retOne, sizeof(retOne));
        patches_[16].symbol = "VohicoChromiumWebAppWindow::allowInDrive vtable";
        patches_[16].offset = 0;
        patches_[16].length = 8;
        patches_[16].replacement = g_vohico_allow_replacement;
        patches_[16].feature = 0;
        patches_[16].address = reinterpret_cast<unsigned char *>(gui_base + 0x49babf0);
        patches_[16].available = true;
        patches_[16].isData = true;
    }
}

CarWithTweaks::~CarWithTweaks() {
    restoreAll();
}

void CarWithTweaks::loadOriginals() {
    if (!d_ || atomOrig_ == None) return;
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0, extra = 0;
    unsigned char *data = nullptr;
    if (XGetWindowProperty(d_, DefaultRootWindow(d_), atomOrig_, 0, kEntryCount, False,
                           XA_CARDINAL, &type, &fmt, &n, &extra, &data) == Success && data) {
        if (type == XA_CARDINAL && fmt == 32 && n == kEntryCount && extra == 0) {
            const unsigned long *vals = reinterpret_cast<const unsigned long *>(data);
            for (int i = 0; i < kEntryCount; ++i) {
                unsigned long v = vals[i];
                orig_[i] = (v <= kOrigUnknown) ? (unsigned char)v : (unsigned char)kOrigUnknown;
            }
        }
        XFree(data);
    }
}

void CarWithTweaks::saveOriginals() {
    if (!d_ || atomOrig_ == None) return;
    bool any = false;
    unsigned long vals[kEntryCount];
    for (int i = 0; i < kEntryCount; ++i) {
        vals[i] = orig_[i];
        if (orig_[i] != kOrigUnknown) any = true;
    }
    if (any) {
        XChangeProperty(d_, DefaultRootWindow(d_), atomOrig_, XA_CARDINAL, 32,
                        PropModeReplace, reinterpret_cast<const unsigned char *>(vals), kEntryCount);
    } else {
        XDeleteProperty(d_, DefaultRootWindow(d_), atomOrig_);
    }
    XFlush(d_);
}

void CarWithTweaks::pollSettings() {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0, extra = 0;
    unsigned char *data = nullptr;
    if (XGetWindowProperty(d_, DefaultRootWindow(d_), atomSettings_, 0, kFeatureCount,
                           False, XA_CARDINAL, &type, &fmt, &n, &extra, &data) != Success || !data)
        return;
    if (type == XA_CARDINAL && fmt == 32 && n > 0 && extra == 0) {
        const unsigned long *vals = reinterpret_cast<const unsigned long *>(data);
        unsigned long cnt = (n < (unsigned long)kFeatureCount) ? n : (unsigned long)kFeatureCount;
        for (unsigned long f = 0; f < cnt; ++f) wanted_[f] = (vals[f] != 0);
        havePrefs_ = true;
    }
    XFree(data);
}

void CarWithTweaks::restoreFeature(int f) {
    const TweakFeature &ft = kFeatures[f];
    bool changed = false;
    for (int i = ft.first; i < ft.first + ft.count; ++i) {
        if (orig_[i] == kOrigUnknown) continue;
        if (orig_[i] <= 1) {
            const QVariant cur = readQtCarValue(kEntries[i].name);
            if (cur.isValid() && cur.type() == QVariant::Bool &&
                cur.toBool() == (orig_[i] != 0)) {
                orig_[i] = kOrigUnknown;
                changed = true;
                continue;
            }
            if (!writeQtCarBool(kEntries[i].name, orig_[i] != 0)) {
                std::fprintf(stderr, "[TSUTweaks] could not restore %s\n", kEntries[i].name);
                continue;
            }
        }
        orig_[i] = kOrigUnknown;
        changed = true;
    }
    if (changed) saveOriginals();
}

void CarWithTweaks::applyAll() {
    bool originalsChanged = false;
    for (int f = 0; f < kFeatureCount; ++f) {
        const TweakFeature &ft = kFeatures[f];
        if (!wanted_[f]) {
            bool any = false;
            for (int i = ft.first; i < ft.first + ft.count; ++i)
                if (orig_[i] != kOrigUnknown) any = true;
            if (any) restoreFeature(f);
            continue;
        }
        for (int i = ft.first; i < ft.first + ft.count; ++i) {
            const TweakEntry &e = kEntries[i];
            if (orig_[i] == kOrigUnknown) {
                const QVariant cur = readQtCarValue(e.name);
                if (cur.isValid() && cur.type() == QVariant::Bool) {
                    orig_[i] = cur.toBool() ? 1 : 0;
                    originalsChanged = true;
                } else {
                    orig_[i] = kOrigAbsent;
                    originalsChanged = true;
                    std::fprintf(stderr, "[TSUTweaks] %s unavailable on this QtCar\n", e.name);
                    continue;
                }
            }
            if (orig_[i] == kOrigAbsent) continue;
            const QVariant cur = readQtCarValue(e.name);
            if (cur.isValid() && cur.type() == QVariant::Bool && cur.toBool() == e.onValue)
                continue;
            if (!writeQtCarBool(e.name, e.onValue)) {
                std::fprintf(stderr, "[TSUTweaks] write rejected for %s\n", e.name);
                orig_[i] = kOrigAbsent;
                originalsChanged = true;
            }
        }
    }
    if (originalsChanged) saveOriginals();
}

void CarWithTweaks::applyPatch(int index, bool enable) {
    BytePatch &p = patches_[index];
    if (!p.available || !p.address) return;
    if (enable == p.active) return;
    const long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) return;
    uintptr_t start = reinterpret_cast<uintptr_t>(p.address) & ~(uintptr_t)(pageSize - 1);
    uintptr_t end = (reinterpret_cast<uintptr_t>(p.address) + p.length + pageSize - 1) &
                    ~(uintptr_t)(pageSize - 1);
    int rwProt = p.isData ? (PROT_READ | PROT_WRITE) : (PROT_READ | PROT_WRITE | PROT_EXEC);
    int roProt = p.isData ? PROT_READ : (PROT_READ | PROT_EXEC);
    if (mprotect(reinterpret_cast<void *>(start), end - start, rwProt) != 0) {
        std::fprintf(stderr, "[TSUTweaks] mprotect failed for %s: %s\n", p.symbol, strerror(errno));
        return;
    }
    if (enable) {
        if (p.expectedOrig && memcmp(p.address, p.replacement, p.length) == 0) {
            memcpy(p.original, p.expectedOrig, p.length);
        } else {
            memcpy(p.original, p.address, p.length);
        }
        memcpy(p.address, p.replacement, p.length);
    } else {
        memcpy(p.address, p.original, p.length);
    }
    if (!p.isData) {
        __builtin___clear_cache(reinterpret_cast<char *>(p.address),
                                reinterpret_cast<char *>(p.address) + p.length);
    }
    mprotect(reinterpret_cast<void *>(start), end - start, roProt);
    p.active = enable;
    if (index >= 23) {
        std::fprintf(stderr, "[TSUTweaks] patch[%d] %s %s\n",
                     index, p.symbol, enable ? "APPLIED" : "RESTORED");
    }
}

static void invokeOnClassTree(QObject *root, const char *clsName, void (*fn)(void *), int depth) {
    if (!root || !fn || depth > 14) return;
    if (root->inherits(clsName)) {
        fn(static_cast<void *>(root));
    }
    const QObjectList &kids = root->children();
    for (int i = 0; i < kids.size(); ++i) {
        invokeOnClassTree(kids.at(i), clsName, fn, depth + 1);
    }
}

static void refreshOtaUiWidget(const char *clsName, const char *symName) {
    void *fnPtr = dlsym(RTLD_DEFAULT, symName);
    if (!fnPtr) return;
    auto fn = reinterpret_cast<void (*)(void *)>(fnPtr);
    QWidgetList tops = QApplication::topLevelWidgets();
    for (int i = 0; i < tops.size(); ++i) {
        invokeOnClassTree(tops.at(i), clsName, fn, 0);
    }
    if (QCoreApplication::instance()) {
        invokeOnClassTree(QCoreApplication::instance(), clsName, fn, 0);
    }
}

void CarWithTweaks::syncPatches() {
    bool schedChanged = false;
    bool iconChanged = false;
    for (int i = 0; i < kPatchCount; ++i) {
        int f = patches_[i].feature;
        bool want = (f >= 0 && f < kFeatureCount) ? wanted_[f] : false;
        bool was = patches_[i].active;
        applyPatch(i, want);
        if (patches_[i].active != was) {
            if (i == 25) schedChanged = true;
            if (i == 26) iconChanged = true;
        }
    }
    if (schedChanged) {
        refreshOtaUiWidget("ScheduleStatusBarItem", "_ZN21ScheduleStatusBarItem22updateAvailableChangedEv");
    }
    if (iconChanged) {
        refreshOtaUiWidget("SoftwareUpdateStatusItem", "_ZN24SoftwareUpdateStatusItem10updateIconEv");
    }
}

void CarWithTweaks::tick() {
    if (!d_) return;
    const unsigned long long now = monotonicMs();
    if (now - lastPollMs_ < 200ULL) return;
    lastPollMs_ = now;
    pollSettings();
    syncPatches();
    applyAll();
}

void CarWithTweaks::restoreAll() {
    if (!d_) return;
    for (int f = 0; f < kFeatureCount; ++f) restoreFeature(f);
    if (atomOrig_ != None) {
        saveOriginals();
        XFlush(d_);
    }
    for (int i = 0; i < kPatchCount; ++i) applyPatch(i, false);
}

void CarWithTweaks::detach() {
    d_ = nullptr;
    atomOrig_ = None;
}

} // namespace carwith
