#include <mach/mach_types.h>

extern kern_return_t AngleModelFix_kern_start(kmod_info_t *ki, void *d);
extern kern_return_t AngleModelFix_kern_stop(kmod_info_t *ki, void *d);

extern kern_return_t _start(kmod_info_t *ki, void *data);
extern kern_return_t _stop(kmod_info_t *ki, void *data);

__private_extern__ kmod_start_func_t *_realmain = AngleModelFix_kern_start;
__private_extern__ kmod_stop_func_t *_antimain = AngleModelFix_kern_stop;
__private_extern__ int _kext_apple_cc = __APPLE_CC__;

KMOD_EXPLICIT_DECL(com.ausdauersportler.AngleModelFix, "1.0.0", _start, _stop)
