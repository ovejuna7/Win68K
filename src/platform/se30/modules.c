#include "modules.h"
#include "reservations.h"
extern int quadra_video;
extern void native_sync(void),quadra_sync(void);

/* Called only after platform detection, outside ROM interrupts. Quadra
   uses the interpreter for x86 even when native applications are enabled. */
ModuleSlot *platform_module_slot(void) {
    static ModuleSlot slot;
    if(!slot.host.base) {
        slot.host=(ModuleHost){(uint8_t *)SE30_NATIVE,SE30_DESKTOP-SE30_NATIVE,SE30_NATIVE_FILE,
                               quadra_video?40:30,quadra_video?quadra_sync:native_sync};
    }
    return &slot;
}
