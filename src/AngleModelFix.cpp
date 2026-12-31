#include <Headers/kern_api.hpp>
#include <Headers/kern_util.hpp>
#include <Headers/plugin_start.hpp>
#include <IOKit/IOPlatformExpert.h>
#include <IOKit/IORegistryEntry.h>
#include <libkern/c++/OSData.h>
#include <libkern/c++/OSSymbol.h>
#include <sys/proc.h>

static mach_vm_address_t orgCopyPropertyChar = 0;
static mach_vm_address_t orgCopyPropertySym = 0;

static bool isTargetBrowserProcess(const char *name) {
    if (!name || !name[0]) return false;
    static const char *const kTargets[] = {
        "Chrome", "Chromium", "Brave", "Edge", "Vivaldi",
        "Opera", "Arc", "Electron", "WebKit", "Safari", "Helper"
    };
    for (size_t i = 0; i < arrsize(kTargets); i++) {
        if (strstr(name, kTargets[i]) != nullptr) {
            return true;
        }
    }
    return false;
}

static OSObject *maybeSpoofModel(const IORegistryEntry *self, const char *keyStr) {
    if (!keyStr || keyStr[0] != 'm' || keyStr[1] != 'o' || keyStr[2] != 'd' ||
        keyStr[3] != 'e' || keyStr[4] != 'l' || keyStr[5] != '\0') {
        return nullptr;
    }
    if (!self || OSDynamicCast(IOPlatformExpertDevice, self) == nullptr) {
        return nullptr;
    }
    if (proc_selfpid() > 0) {
        char procname[64] = {};
        proc_selfname(procname, sizeof(procname));
        if (isTargetBrowserProcess(procname)) {
            static constexpr char kFakeModel[] = "iMac20,1";
            DBGLOG("amf", "spoofing model -> %s for proc '%s'", kFakeModel, procname);
            return OSData::withBytes(kFakeModel, sizeof(kFakeModel));
        }
    }
    return nullptr;
}

static OSObject *wrapCopyPropertyChar(const IORegistryEntry *self, const char *aKey) {
    if (OSObject *spoofed = maybeSpoofModel(self, aKey)) {
        return spoofed;
    }
    return FunctionCast(wrapCopyPropertyChar, orgCopyPropertyChar)(self, aKey);
}

static OSObject *wrapCopyPropertySym(const IORegistryEntry *self, const OSSymbol *aKey) {
    if (aKey) {
        if (OSObject *spoofed = maybeSpoofModel(self, aKey->getCStringNoCopy())) {
            return spoofed;
        }
    }
    return FunctionCast(wrapCopyPropertySym, orgCopyPropertySym)(self, aKey);
}

static void onPatcherLoad(void *, KernelPatcher &patcher) {
    KernelPatcher::RouteRequest requests[] = {
        KernelPatcher::RouteRequest("__ZNK15IORegistryEntry12copyPropertyEPK8OSSymbol", wrapCopyPropertySym, orgCopyPropertySym),
        KernelPatcher::RouteRequest("__ZNK15IORegistryEntry12copyPropertyEPKc", wrapCopyPropertyChar, orgCopyPropertyChar),
    };
    if (patcher.routeMultipleLong(KernelPatcher::KernelID, requests, arrsize(requests))) {
        SYSLOG("amf", "routed IORegistryEntry::copyProperty (OSSymbol + char*)");
    } else {
        SYSLOG("amf", "failed to route IORegistryEntry::copyProperty");
    }
}

static const char *bootargOff[] { "-amfoff" };
static const char *bootargDebug[] { "-amfdbg" };
static const char *bootargBeta[] { "-amfbeta" };

PluginConfiguration ADDPR(config) {
    xStringify(PRODUCT_NAME),
    parseModuleVersion(xStringify(MODULE_VERSION)),
    LiluAPI::AllowNormal | LiluAPI::AllowSafeMode | LiluAPI::AllowInstallerRecovery,
    bootargOff,
    arrsize(bootargOff),
    bootargDebug,
    arrsize(bootargDebug),
    bootargBeta,
    arrsize(bootargBeta),
    KernelVersion::Monterey,
    KernelVersion::Tahoe,
    []() {
        lilu.onPatcherLoadForce(onPatcherLoad);
    }
};
