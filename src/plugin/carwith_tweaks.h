#ifndef CARWITH_TWEAKS_H
#define CARWITH_TWEAKS_H

#include <X11/Xlib.h>

namespace carwith {

/*
 * Reversible in-memory QtCar DataValue & binary tweaks for TSU on Tesla Atom 2026.300.12.
 * All patches are fail-closed verified against Atom 2026.300.12 symbols/bytes and
 * auto-reverted when disabled or unloaded. Nothing is enabled by default.
 */
class CarWithTweaks {
public:
    explicit CarWithTweaks(Display *dpy);
    ~CarWithTweaks();
    CarWithTweaks(const CarWithTweaks &) = delete;
    CarWithTweaks &operator=(const CarWithTweaks &) = delete;

    void tick();
    void restoreAll();
    void detach();

private:
    enum { kEntryCount = 10, kFeatureCount = 27, kPatchCount = 71 };
    enum { kOrigUnknown = 3, kOrigAbsent = 2 };
    struct BytePatch {
        const char *symbol;
        unsigned int offset;
        unsigned int length;
        const unsigned char *replacement;
        const unsigned char *expectedOrig;
        unsigned char original[24];
        unsigned char *address;
        int feature;
        bool available;
        bool active;
        bool isData;
    };

    Display *d_;
    Atom atomOrig_ = None;
    Atom atomSettings_ = None;
    BytePatch patches_[kPatchCount];
    unsigned char orig_[kEntryCount];
    bool wanted_[kFeatureCount];
    bool havePrefs_ = false;
    unsigned long long lastPollMs_ = 0;

    void pollSettings();
    void applyAll();
    void restoreFeature(int feature);
    void loadOriginals();
    void saveOriginals();
    void applyPatch(int index, bool enable);
    void syncPatches();
};

} // namespace carwith

#endif /* CARWITH_TWEAKS_H */
