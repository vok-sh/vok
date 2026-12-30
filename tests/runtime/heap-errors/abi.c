// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

#include "../../../runtime/heap.h"
#include <stdint.h>
#include <string.h>

extern uint64_t vok_heap_ref_handle(Vok_Heap *, Vok_Ref);
extern Vok_Ref vok_heap_handle_ref(Vok_Heap *, uint64_t);
extern void vok_value_forget(void);
extern void *vok_services_create_with_limits(const void *);
extern int32_t vok_services_destroy(void **);
extern int32_t vok_world_services_create(void *, uint64_t, void **);
extern int32_t vok_world_services_release(void **);
extern Vok_Heap *vok_world_services_heap(void *);
extern int32_t vok_services_enter(void *, void *, const Vok_HeapValueRoot *, uint32_t);
extern int32_t vok_services_leave(void *);
extern int32_t vok_services_ref_put(Vok_Context *, const Vok_HeapType *, const void *, Vok_Ref *);
extern int32_t vok_services_ref_payload(Vok_Context *, Vok_Ref, const Vok_HeapType *, void **);
extern int32_t vok_services_ref_lend(Vok_Context *, Vok_Ref, const Vok_HeapType *, void **);
extern int32_t vok_services_ref_return(Vok_Context *, Vok_Ref);

/* Taking the C addresses checks the header ABI and keeps the tested entries in the link. */
uintptr_t heap_api(const char *name) {
#define ENTRY(symbol) if (!strcmp(name, #symbol)) return (uintptr_t)&symbol;
    ENTRY(vok_heap_create)
    ENTRY(vok_heap_put)
    ENTRY(vok_heap_read)
    ENTRY(vok_heap_swap)
    ENTRY(vok_heap_replace)
    ENTRY(vok_heap_lend)
    ENTRY(vok_heap_return)
    ENTRY(vok_heap_payload)
    ENTRY(vok_heap_ref_same_type)
    ENTRY(vok_heap_ref_handle)
    ENTRY(vok_heap_handle_ref)
    ENTRY(vok_heap_upgrade)
    ENTRY(vok_heap_pin)
    ENTRY(vok_heap_take)
    ENTRY(vok_heap_collect)
    ENTRY(vok_heap_destroy)
    ENTRY(vok_heap_hold)
    ENTRY(vok_heap_release_hold)
    ENTRY(vok_heap_live_objects)
    ENTRY(vok_heap_live_bytes)
    ENTRY(vok_value_held)
    ENTRY(vok_value_forget)
    ENTRY(vok_services_create_with_limits)
    ENTRY(vok_services_destroy)
    ENTRY(vok_world_services_create)
    ENTRY(vok_world_services_release)
    ENTRY(vok_world_services_heap)
    ENTRY(vok_services_enter)
    ENTRY(vok_services_leave)
    ENTRY(vok_services_ref_put)
    ENTRY(vok_services_ref_payload)
    ENTRY(vok_services_ref_lend)
    ENTRY(vok_services_ref_return)
#undef ENTRY
    return 0;
}
