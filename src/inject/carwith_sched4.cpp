/*
 * In-process Qt event-loop registration helper for Stage 3 CarWith shell.
 * Runs safely inside QtCar via QTimer::singleShot after ptrace dlopen.
 * Includes fail-closed Build ID validation and P-gear interlock.
 */
#include "carwith_sched4.h"
#include "../common/carwith_build.h"
#include "../common/carwith_protocol.h"
#include "../plugin/carwith_values.h"
#include "../plugin/qtcar_window.h"

#include <QtCore/QList>
#include <QtCore/QSharedPointer>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtCore/QVariant>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <cstdarg>
#include <cstdio>
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>

class AppWidget;
class AppView;
class AppWindow;
class AppInfo;
class AppLauncherInfo;

class CenterDisplay {
public:
    enum DismissBehavior : int { Standard = 7 };
    void discoverApps(bool);
    void addAppView(AppWindow *, AppWidget *);
    void addLauncherToBars(QSharedPointer<AppLauncherInfo>);
};

class AppManager {
public:
    int getAppCount();
    AppInfo *getApp(const QString &);
    AppWindow *getAppWindow(const QString &, bool);
};

class AppViewManagerCoriander {
public:
    AppView *appByName(const QString &);
};

class AppLauncherInfo {
public:
    static QSharedPointer<AppLauncherInfo> makeApp(AppView *, CenterDisplay::DismissBehavior);
};

class AppLauncher {
public:
    void addLauncher(QSharedPointer<AppLauncherInfo>, bool);
    QSharedPointer<const AppLauncherInfo> getLauncherInfo(const QString &);
    void setLauncherAvailable(const QString &);
    void updateVisibleIcons();
};

class ShiftStateDataValueDataHolder;
template<class T> class TypedDataValue {
public:
    QVariant variant() const;
};

namespace VehicleUtils {
bool isGearValid();
bool isGearReverse();
}

extern CenterDisplay *theCenterDisplay;
extern AppManager *theAppManager;
extern AppViewManagerCoriander *theAppViewManager;
extern TypedDataValue<ShiftStateDataValueDataHolder> VAPI_shiftState;

static void logf(const char *fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    std::fprintf(stderr, "carwith-sched4: %s\n", b);
    std::fflush(stderr);
}

static void publish_sched_status(const char *status) {
    Display *d = XOpenDisplay(nullptr);
    if (!d) return;
    Atom a = XInternAtom(d, CARWITH_SCHED_ATOM, False);
    XChangeProperty(d, DefaultRootWindow(d), a, XA_STRING, 8, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(status),
                    int(std::strlen(status)));
    XFlush(d);
    XCloseDisplay(d);
}

static int attempts = 0;
static bool done = false;

namespace carwith {
bool reinstallLayoutController(AppWindow *window);
}

static void fixTsuLabelCase(QObject *obj, int depth) {
    if (!obj || depth > 12) return;
    if (obj->inherits("LabelView")) {
        QVariant tv = obj->property("text");
        if (tv.isValid() && tv.toString() == QString::fromLatin1("Tsu")) {
            obj->setProperty("text", QString::fromLatin1("TSU"));
        }
    }
    const QObjectList &kids = obj->children();
    for (int i = 0; i < kids.size(); ++i) {
        fixTsuLabelCase(kids.at(i), depth + 1);
    }
}

static void patchPreserveAcronymCase(const char *sym, size_t off, unsigned char dstRegByte) {
    /* Replaces 13-byte sequence:
     *   ba 01 00 00 00   mov edx, 1
     *   48 89 <reg>      mov rdi, rbx/rbp
     *   e8 xx xx xx xx   call StringUtils::toCamelCase@plt
     * with inline Qt 4.8.7 QString copy-ctor (verbatim copy, preserves "TSU"):
     *   48 89 <reg>      mov rdi, rbx/rbp
     *   48 8b 06         mov rax, [rsi]
     *   48 89 07         mov [rdi], rax
     *   f0 ff 00         lock inc dword ptr [rax]
     *   90               nop
     */
    void *fn = dlsym(RTLD_DEFAULT, sym);
    if (!fn) return;
    unsigned char *addr = reinterpret_cast<unsigned char *>(fn) + off;
    if (addr[0] != 0xba || addr[1] != 0x01 || addr[5] != 0x48 ||
        addr[6] != 0x89 || addr[7] != dstRegByte || addr[8] != 0xe8) {
        return;
    }
    const unsigned char repl[13] = {
        0x48, 0x89, dstRegByte,
        0x48, 0x8b, 0x06,
        0x48, 0x89, 0x07,
        0xf0, 0xff, 0x00,
        0x90
    };
    long ps = sysconf(_SC_PAGESIZE);
    if (ps <= 0) return;
    uintptr_t s = reinterpret_cast<uintptr_t>(addr) & ~(uintptr_t)(ps - 1);
    uintptr_t e = (reinterpret_cast<uintptr_t>(addr) + 13 + ps - 1) & ~(uintptr_t)(ps - 1);
    if (mprotect(reinterpret_cast<void *>(s), e - s, PROT_READ | PROT_WRITE | PROT_EXEC) == 0) {
        std::memcpy(addr, repl, 13);
        __builtin___clear_cache(reinterpret_cast<char *>(addr), reinterpret_cast<char *>(addr) + 13);
        mprotect(reinterpret_cast<void *>(s), e - s, PROT_READ | PROT_EXEC);
        logf("patched %s+0x%zx (inline QString copy -> preserves uppercase TSU)", sym, off);
    }
}

static bool registerAppEntry(const char *appName, const char *iconPath, bool reinstallController) {
    const QString name = QString::fromUtf8(appName);
    AppInfo *ai = theAppManager->getApp(name);
    if (!ai) {
        theCenterDisplay->discoverApps(true);
        ai = theAppManager->getApp(name);
        logf("after discoverApps(%s) ai=%p", appName, (void *)ai);
    }
    if (!ai) return false;

    const bool hadView = (theAppViewManager->appByName(name) != nullptr);
    AppWindow *w = theAppManager->getAppWindow(name, true);
    logf("[%s] getAppWindow=%p hadView=%d", appName, (void *)w, hadView ? 1 : 0);
    if (!w) return false;

    if (hadView) {
        if (reinstallController) {
            const bool swapped = carwith::reinstallLayoutController(w);
            logf("[%s] reinstallLayoutController(direct) swapped=%d", appName, swapped ? 1 : 0);
        }
    } else {
        theCenterDisplay->addAppView(w, nullptr);
        logf("[%s] addAppView returned", appName);
    }

    AppView *v = theAppViewManager->appByName(name);
    if (!v) return false;

    QSharedPointer<AppLauncherInfo> info = AppLauncherInfo::makeApp(v, CenterDisplay::Standard);
    if (info.isNull()) return false;

    *reinterpret_cast<QString *>(reinterpret_cast<char *>(info.data()) +
                                 CARWITH_APPLAUNCHER_INFO_ICON_OFFSET) =
        QString::fromLatin1(iconPath);

    AppLauncher *launcher = nullptr;
    QObject *centerObj = reinterpret_cast<QObject *>(theCenterDisplay);
    const QList<QObject *> children = centerObj->children();
    for (int i = 0; i < children.size(); ++i) {
        QObject *ch = children.at(i);
        if (ch->inherits("AppLauncher")) {
            launcher = reinterpret_cast<AppLauncher *>(ch);
            break;
        }
    }
    if (!launcher) return false;

    auto existing = launcher->getLauncherInfo(name);
    if (!existing.isNull()) {
        *reinterpret_cast<QString *>(reinterpret_cast<char *>(const_cast<AppLauncherInfo *>(existing.data())) +
                                     CARWITH_APPLAUNCHER_INFO_ICON_OFFSET) =
            QString::fromLatin1(iconPath);
    } else {
        theCenterDisplay->addLauncherToBars(info);
    }
    launcher->setLauncherAvailable(name);
    launcher->updateVisibleIcons();
    fixTsuLabelCase(reinterpret_cast<QObject *>(theCenterDisplay), 0);
    logf("REGISTERED %s entry now=%d", appName, launcher->getLauncherInfo(name).isNull() ? 0 : 1);
    return !launcher->getLauncherInfo(name).isNull();
}

void CarWithWaker4::attempt() {
    if (done) return;
    ++attempts;

    if (!carwith::verify_qtcar_build_ids()) {
        done = true;
        publish_sched_status("FAIL_BUILD_ID");
        logf("aborting registration due to fail-closed Build ID mismatch");
        return;
    }

    const int speed = carwith::readQtCarInt("GUI_vehicleSpeed", 0);
    if (VehicleUtils::isGearReverse() || speed != 0) {
        done = true;
        publish_sched_status("REFUSED_NOT_IN_PARK");
        logf("SECURITY INTERLOCK: refused (reverse=%d speed=%d)",
             VehicleUtils::isGearReverse() ? 1 : 0, speed);
        return;
    }

    if (VehicleUtils::isGearValid()) {
        bool ok = false;
        const int shift = VAPI_shiftState.variant().toInt(&ok);
        if (!ok || shift != CW_GEAR_P) {
            done = true;
            publish_sched_status("REFUSED_NOT_IN_PARK");
            logf("SECURITY INTERLOCK: refused because vehicle is not in Park (ok=%d shift=%d)",
                 ok ? 1 : 0, shift);
            return;
        }
    } else {
        logf("gear rail in parked/charging standby (speed=%d, reverse=0) -> standstill verified", speed);
    }

    if (!theCenterDisplay || !theAppManager || !theAppViewManager) {
        logf("attempt %d: globals null cd=%p am=%p avm=%p",
             attempts, (void *)theCenterDisplay, (void *)theAppManager, (void *)theAppViewManager);
        if (attempts < 30) QTimer::singleShot(1000, this, SLOT(attempt()));
        else publish_sched_status("FAIL_GLOBALS_NULL");
        return;
    }

    int count = theAppManager->getAppCount();
    logf("attempt %d: count=%d (gear=P)", attempts, count);
    if (!registerAppEntry(CARWITH_APP_NAME, CARWITH_ICON_PATH, true)) {
        if (attempts < 10) QTimer::singleShot(1500, this, SLOT(attempt()));
        else {
            done = true;
            publish_sched_status("FAIL_APP_NOT_DISCOVERED");
        }
        return;
    }

    /* Preserve uppercase acronyms ("TSU") instead of toCamelCase -> "Tsu" */
    patchPreserveAcronymCase("_ZN9AppWindow13localizedNameEv", 0xae, 0xdf);
    patchPreserveAcronymCase("_ZNK15AppLauncherInfo13localizedNameEv", 0x21e, 0xef);

    /* Also register standalone 'TSU' app (best-effort; never blocks CarWith) */
    (void)registerAppEntry(CARWITH_SETTINGS_APP_NAME, CARWITH_SETTINGS_ICON_PATH, false);

    done = true;
    publish_sched_status("OK");
}

extern "C" __attribute__((visibility("default"))) int carwith_schedule() {
    logf("carwith_schedule called");
    if (!carwith::verify_qtcar_build_ids()) {
        publish_sched_status("FAIL_BUILD_ID");
        return 0;
    }
    attempts = 0;
    done = false;
    static CarWithWaker4 *waker = nullptr;
    if (!waker) waker = new CarWithWaker4();
    QTimer::singleShot(0, waker, SLOT(attempt()));
    return 1;
}

#include "moc_carwith_sched4.cpp"
