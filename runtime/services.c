// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "services.h"
#include "memory.h"
#include "resources_internal.h"
#include <uv.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif
#endif

typedef struct {
    int32_t (*can_destroy)(Vok_IO *);
    int32_t (*destroy)(Vok_IO *);
    int32_t (*run)(Vok_IO *, int32_t wait);
    uint64_t (*pending)(const Vok_IO *, int standing);
} Vok_IOOps;

struct Vok_Services {
    const void *owner;
    Vok_Resources *resources;
    Vok_IO *io;
    const Vok_IOOps *io_ops;
    Vok_WorldServices *worlds;
    Vok_ServiceCall *calls;
    Vok_ServiceLimits limits;
    uint32_t world_count,closing;
};
typedef int32_t (*Vok_ArenaTraceFn)(const void *payload, Vok_Heap *heap);
typedef void (*Vok_ArenaDropFn)(Vok_Context *context, void *payload);
struct Vok_TypedArena {
    uint8_t *base;
    uint64_t reserved;
    uint64_t committed;
    uint32_t base_bias;
    uint32_t used;
    uint32_t stride;
    uint32_t elem_size;
    uint32_t elem_align;
    uint32_t live_count;
    uint32_t free_head;
    uint32_t bit_words;
    uint64_t *occupied_bits;
    uint64_t *mark_bits;
    Vok_ArenaTraceFn trace;
    Vok_ArenaDropFn drop;
};
struct Vok_WorldServices {
    Vok_Services *services;
    Vok_WorldServices *previous,*next;
    Vok_Heap *heap;
    uint64_t epoch,references,active_calls,pending;
    uint64_t leaving;  /* of pending: the closes that nothing waits for (vok_services_tcp_leave) */
    uint8_t *arena_bases[VOK_ABI_WORLD_ARENA_CAP]; /* inline base table for O(1) hoisted byte-offset loads */
    struct Vok_TypedArena arenas[VOK_ABI_WORLD_ARENA_CAP];
    uint64_t arena_active_mask;
    uint64_t arena_allocs_since_gc;
    uint64_t arena_next_collect;
    uint64_t arena_mark_count;
    uint64_t arena_mark_cap;
    uint64_t *arena_mark_stack;
    const void *arena_pending_initial;
    Vok_ArenaTraceFn arena_pending_trace;
    int32_t arena_mark_error;
    uint8_t arena_marking;
    uint8_t arena_hook_installed;
    uint8_t arena_has_drop;
    uint8_t arena_budget_set;
    int64_t arena_budget_at_gc;
    int64_t arena_budget_step;
};
/* Generated code links its root frame onto ctx->world_services->heap->roots itself (compiler/managed.vok
 * enterManaged), at these offsets. */
VOK_ABI_ASSERT(offsetof(Vok_Context,world_services)==VOK_ABI_CONTEXT_WORLD_SERVICES,"generated root push: context World offset");
VOK_ABI_ASSERT(offsetof(Vok_WorldServices,services)==0,"quickHeap: World services offset");
VOK_ABI_ASSERT(offsetof(Vok_WorldServices,heap)==VOK_ABI_WORLD_HEAP,"generated root push: World heap offset");
VOK_ABI_ASSERT(offsetof(Vok_WorldServices,arena_bases)==VOK_ABI_WORLD_ARENAS,"typed arena: World arena_bases offset");
VOK_ABI_ASSERT(sizeof(Vok_WorldServices)>=VOK_ABI_WORLD_ARENAS+VOK_ABI_WORLD_ARENA_CAP*8,"typed arena: World size covers arena_bases");
VOK_ABI_ASSERT(_Alignof(Vok_Context)>=8&&_Alignof(Vok_WorldServices)>=8,"generated ref read: context and World alignment");
VOK_ABI_ASSERT(offsetof(Vok_Services,calls)==40,"quickHeap: services calls offset");
static int32_t owner(Vok_Services *services){
    if(!services)return VOK_SERVICES_ARGUMENT;
    if(services->owner!=vok_thread())return VOK_SERVICES_THREAD;
    return services->closing?VOK_SERVICES_BUSY:0;
}
static int32_t world_owner(Vok_WorldServices *world){
    return world?owner(world->services):VOK_SERVICES_ARGUMENT;
}
static Vok_IO *ensure_io(Vok_Services *services){
    if(services->io)return services->io;
    static const Vok_IOOps ops={
        vok_io_can_destroy,
        vok_io_destroy,
        vok_io_run,
        vok_io_pending,
    };
    Vok_IO *io=vok_io_create(services->limits.pending);
    if(!io)return NULL;
    services->io=io;services->io_ops=&ops;return io;
}
Vok_Services *vok_services_create(Vok_ServiceLimits limits){
    if(!limits.worlds||limits.worlds>1000000||!limits.pending)return NULL;
    Vok_Services *services=calloc(1,sizeof(*services));if(!services)return NULL;
    services->resources=vok_resources_create(limits.resources,limits.borrows);
    if(!services->resources){free(services);return NULL;}
    services->owner=vok_thread();services->limits=limits;return services;
}
Vok_Services *vok_services_create_with_limits(const Vok_ServiceLimits *limits){
    return limits?vok_services_create(*limits):NULL;
}
static void (*vok_services_destroy_hook)(Vok_WorldServices *) = NULL;
void vok_services_on_destroy(void (*fn)(Vok_WorldServices *)){
    __atomic_store_n(&vok_services_destroy_hook, fn, __ATOMIC_RELEASE);
}
void vok_services_run_destroy_hook(Vok_WorldServices *world){
    void (*hook)(Vok_WorldServices *)=__atomic_load_n(&vok_services_destroy_hook,__ATOMIC_ACQUIRE);
    if(hook)hook(world);
}
int32_t vok_services_destroy(Vok_Services **pointer){
    if(!pointer)return VOK_SERVICES_ARGUMENT;
    Vok_Services *services=*pointer;int32_t error=owner(services);if(error)return error;
    if(services->world_count||services->calls)return VOK_SERVICES_BUSY;
    /* Check both owners before mutating either. No callback can interleave on
     * this thread; ordinary destructors run only after IO has been destroyed. */
    error=vok_resources_can_destroy(services->resources);if(error)return error;
    if(services->io){error=services->io_ops->can_destroy(services->io);if(error)return error;}
    services->closing=1;
    if(services->io){error=services->io_ops->destroy(services->io);if(error){services->closing=0;return error;}}
    error=vok_resources_destroy(services->resources);free(services);*pointer=NULL;return error;
}
int32_t vok_services_run(Vok_Services *services,int32_t wait){
    int32_t error=owner(services);if(error)return error;
    if(!services->io)return 0;
    return services->io_ops->run(services->io,wait);
}
uint64_t vok_services_io_pending(Vok_Services *services,int standing){
    if(owner(services)||!services->io)return 0;
    return services->io_ops->pending(services->io,standing);
}
static int32_t arena_gc_begin(void *raw_world);
static int32_t arena_gc_drain(void *raw_world, Vok_Heap *heap);
static void arena_gc_end_mark(void *raw_world);
static int64_t arena_gc_sweep(void *raw_world, Vok_Context *context);
static int32_t arena_gc_edge(void *raw_world, Vok_Heap *heap, int64_t arena_id, int64_t handle);
static int32_t arena_validate_edge(void *raw_world, int64_t arena_id, int64_t handle);
static int64_t arena_live_objects(void *raw_world);
static int64_t arena_live_bytes(void *raw_world);
static int32_t arena_has_live_or_pending(void *raw_world);
static void arena_visit(void *raw_world, void (*each)(void *user, const Vok_HeapType *type, uint64_t bytes), void *user);
static const Vok_ArenaOps vok_arena_ops = {
    arena_gc_begin, arena_gc_drain, arena_gc_end_mark, arena_gc_sweep,
    arena_gc_edge, arena_validate_edge, arena_live_objects, arena_live_bytes,
    arena_has_live_or_pending, arena_visit
};
int32_t vok_world_services_create(Vok_Services *services,uint64_t epoch,Vok_WorldServices **output){
    if(output)*output=NULL;int32_t error=owner(services);if(error)return error;
    if(!output||!epoch)return VOK_SERVICES_ARGUMENT;
    if(services->world_count>=services->limits.worlds)return VOK_SERVICES_LIMIT;
    for(Vok_WorldServices *world=services->worlds;world;world=world->next)
        if(world->epoch==epoch)return VOK_SERVICES_WORLD;
    Vok_WorldServices *world=calloc(1,sizeof(*world));if(!world)return VOK_SERVICES_MEMORY;
    world->heap=vok_heap_create();
    if(!world->heap){free(world);return VOK_SERVICES_MEMORY;}
    vok_heap_set_arenas(world->heap,world,&vok_arena_ops);
    world->services=services;world->epoch=epoch;world->references=1;
    world->next=services->worlds;if(world->next)world->next->previous=world;
    services->worlds=world;services->world_count++;*output=world;return 0;
}
int32_t vok_world_services_retain(Vok_WorldServices *world){
    int32_t error=world_owner(world);if(error)return error;
    if(world->references==UINT64_MAX)return VOK_SERVICES_LIMIT;
    world->references++;return 0;
}
int32_t vok_world_services_barrier(Vok_WorldServices *world,Vok_ServiceBarrier *output){
    if(output)memset(output,0,sizeof(*output));int32_t error=world_owner(world);if(error)return error;
    if(!output)return VOK_SERVICES_ARGUMENT;
    output->world=world->epoch;output->active_calls=world->active_calls;output->pending=world->pending;
    output->live_objects=vok_heap_live_objects(world->heap);output->live_bytes=vok_heap_live_bytes(world->heap);
    if(world->active_calls)output->blockers|=VOK_BARRIER_CALL;
    if(world->pending)output->blockers|=VOK_BARRIER_IO;
    error=vok_heap_can_destroy(world->heap);
    if(error==VOK_HEAP_BUSY)output->blockers|=VOK_BARRIER_HEAP_LEASE;else if(error)return error;
    error=vok_resources_world_idle(world->services->resources,world->epoch);
    if(error==VOK_RESOURCE_BUSY)output->blockers|=VOK_BARRIER_RESOURCE;else if(error)return error;
    return 0;
}
static void vok_world_arenas_destroy(Vok_WorldServices *world){
    if(!world)return;
    Vok_Context destroy_ctx;
    memset(&destroy_ctx,0,sizeof(destroy_ctx));
    for(uint32_t i=0;i<VOK_ABI_WORLD_ARENA_CAP;i++){
        struct Vok_TypedArena *a=&world->arenas[i];
        if(a->base&&a->drop&&a->stride&&a->used>a->stride&&a->occupied_bits){
            uint32_t stride=a->stride;
            uint32_t max_slot=(a->used/stride)-1u;
            for(uint32_t slot=1u;slot<=max_slot;slot++){
                uint32_t w=slot>>6;
                if(w>=a->bit_words)break;
                uint64_t b=1ULL<<(slot&63u);
                if(a->occupied_bits[w]&b){
                    a->drop(&destroy_ctx,a->base+(uint64_t)slot*(uint64_t)stride);
                    a->occupied_bits[w]&=~b;
                }
            }
        }
        if(a->base){
#ifdef _WIN32
            VirtualFree(a->base-a->base_bias,0,MEM_RELEASE);
#else
            munmap(a->base-a->base_bias,(size_t)(a->reserved+a->base_bias));
#endif
        }
        free(a->occupied_bits);
        free(a->mark_bits);
        memset(a,0,sizeof(*a));
        world->arena_bases[i]=NULL;
    }
    free(world->arena_mark_stack);
    world->arena_mark_stack=NULL;
    world->arena_mark_count=0;
    world->arena_mark_cap=0;
    world->arena_active_mask=0;
    world->arena_has_drop=0;
    world->arena_budget_set=0;
    world->arena_budget_at_gc=0;
    world->arena_budget_step=0;
}
int32_t vok_world_services_release(Vok_WorldServices **pointer){
    if(!pointer)return VOK_SERVICES_ARGUMENT;
    Vok_WorldServices *world=*pointer;int32_t error=world_owner(world);if(error)return error;
    if(world->references>1){world->references--;*pointer=NULL;return 0;}
    Vok_ServiceBarrier barrier;error=vok_world_services_barrier(world,&barrier);if(error)return error;
    if(barrier.blockers)return VOK_SERVICES_BUSY;
    vok_services_run_destroy_hook(world);
    vok_heap_set_arenas(world->heap,NULL,NULL);
    vok_world_arenas_destroy(world);
    error=vok_heap_destroy(world->heap);if(error)return error;
    Vok_Services *services=world->services;
    if(world->previous)world->previous->next=world->next;else services->worlds=world->next;
    if(world->next)world->next->previous=world->previous;
    services->world_count--;free(world);*pointer=NULL;return 0;
}
Vok_Heap *vok_world_services_heap(Vok_WorldServices *world){
    return world_owner(world)?NULL:world->heap;
}
Vok_WorldServices *vok_services_context(Vok_Context *context){
    if(!context||!context->world_services)return NULL;
    Vok_WorldServices *world=context->world_services;
    if(world_owner(world)||!world->active_calls)return NULL;
    /* Exact active activation, not merely another call in the same World.
     * Generated functions reuse this context; native host reentrancy may have
     * an older active context below the current top service call. */
    for(Vok_ServiceCall *call=world->services->calls;call;call=call->previous)
        if(&call->context==context&&call->world==world)return world;
    return NULL;
}
/* The innermost service call this thread entered: set by enter, taken back by leave. A call of this thread passed
 * the owner check when it entered, and its World cannot close while it is active. */
static VOK_TLS Vok_ServiceCall *innermost;
Vok_Heap *vok_services_heap(Vok_Context *context){
    /* Each generated call asks this, for its root push and pop: the innermost call first, one thread-local read,
     * and no owner check or walk of the calls (JS call cost, 2026-10-15). A miss (native reentrancy) walks. */
    Vok_ServiceCall *call=innermost;
    if(call&&context==&call->context)return call->world->heap;
    Vok_WorldServices *world=vok_services_context(context);return world?world->heap:NULL;
}
static int32_t arena_gc_begin(void *raw_world){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world)return 0;
    uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);
        mask&=mask-1ULL;
        struct Vok_TypedArena *a=&world->arenas[i];
        if(a->bit_words>0&&a->mark_bits)memset(a->mark_bits,0,(size_t)a->bit_words*sizeof(uint64_t));
    }
    world->arena_mark_count=0;
    world->arena_mark_error=0;
    world->arena_marking=1;
    return 0;
}
static int32_t arena_validate_edge(void *raw_world,int64_t arena_id,int64_t handle){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||arena_id<0||arena_id>=VOK_ABI_WORLD_ARENA_CAP||handle<=0||handle>(int64_t)UINT32_MAX)return VOK_HEAP_STALE;
    struct Vok_TypedArena *a=&world->arenas[arena_id];
    uint32_t off=(uint32_t)handle;
    if(!a->base||!a->stride||off<a->stride||off>=a->used||(off%a->stride)!=0)return VOK_HEAP_STALE;
    uint32_t slot=off/a->stride;
    if((slot>>6)>=a->bit_words||!a->occupied_bits||((a->occupied_bits[slot>>6]>>(slot&63u))&1ULL)==0ULL)return VOK_HEAP_STALE;
    return 0;
}
static int32_t arena_gc_edge(void *raw_world,Vok_Heap *heap,int64_t arena_id,int64_t handle){
    (void)heap;
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||!world->arena_marking)return 0;
    if(arena_id<0||arena_id>=VOK_ABI_WORLD_ARENA_CAP||handle<=0||handle>(int64_t)UINT32_MAX){
        world->arena_mark_error=VOK_HEAP_ROOT;return VOK_HEAP_ROOT;
    }
    struct Vok_TypedArena *a=&world->arenas[arena_id];
    uint32_t off=(uint32_t)handle;
    if(!a->base||!a->stride||off<a->stride||off>=a->used||(off%a->stride)!=0){
        world->arena_mark_error=VOK_HEAP_ROOT;return VOK_HEAP_ROOT;
    }
    uint32_t slot=off/a->stride;
    uint32_t word_idx=slot>>6;
    uint64_t bit=1ULL<<(slot&63u);
    if(word_idx>=a->bit_words||!a->occupied_bits||(a->occupied_bits[word_idx]&bit)==0ULL){
        world->arena_mark_error=VOK_HEAP_ROOT;return VOK_HEAP_ROOT;
    }
    if(a->mark_bits[word_idx]&bit)return 0;
    a->mark_bits[word_idx]|=bit;
    if(a->trace){
        if(world->arena_mark_count>=world->arena_mark_cap){
            uint64_t next_cap=world->arena_mark_cap?world->arena_mark_cap*2ULL:256ULL;
            int64_t delta=(int64_t)((next_cap-world->arena_mark_cap)*sizeof(uint64_t));
            if(!vok_memory_charge(delta)){world->arena_mark_error=VOK_HEAP_MEMORY;return VOK_HEAP_MEMORY;}
            uint64_t *fresh=realloc(world->arena_mark_stack,(size_t)(next_cap*sizeof(uint64_t)));
            if(!fresh){world->arena_mark_error=VOK_HEAP_MEMORY;return VOK_HEAP_MEMORY;}
            world->arena_mark_stack=fresh;world->arena_mark_cap=next_cap;
        }
        world->arena_mark_stack[world->arena_mark_count++]=((uint64_t)(uint32_t)arena_id<<32)|(uint64_t)off;
    }
    return 0;
}
static int32_t arena_gc_drain(void *raw_world,Vok_Heap *heap){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||!world->arena_marking)return 0;
    if(world->arena_mark_error)return world->arena_mark_error;
    if(world->arena_pending_initial&&world->arena_pending_trace){
        int32_t err=world->arena_pending_trace(world->arena_pending_initial,heap);
        if(err){world->arena_mark_error=err;return err;}
    }
    while(world->arena_mark_count>0){
        uint64_t packed=world->arena_mark_stack[--world->arena_mark_count];
        uint32_t id=(uint32_t)(packed>>32);
        uint32_t off=(uint32_t)(packed&0xffffffffu);
        struct Vok_TypedArena *a=&world->arenas[id];
        int32_t err=a->trace(a->base+off,heap);
        if(err){world->arena_mark_error=err;return err;}
    }
    return world->arena_mark_error;
}
static void arena_gc_end_mark(void *raw_world){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(world)world->arena_marking=0;
}
static int64_t arena_gc_sweep(void *raw_world,Vok_Context *context){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world)return 0;
    Vok_Context fallback_ctx;
    memset(&fallback_ctx,0,sizeof(fallback_ctx));
    Vok_Context *drop_ctx=context?context:&fallback_ctx;
    int64_t before_sweep=context?(int64_t)context->memory_remaining:0;
    int64_t total_freed=0;
    uint64_t total_live=0;
    uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);
        mask&=mask-1ULL;
        struct Vok_TypedArena *a=&world->arenas[i];
        if(!a->base||!a->stride||a->used<=a->stride||!a->occupied_bits||!a->mark_bits){
            total_live+=a->live_count;continue;
        }
        uint32_t stride=a->stride;
        uint32_t max_slot=(a->used/stride)-1u;
        uint64_t freed_slots=0;
        /* 1. Trim trailing dead slots downward, dropping owned buffers before clearing occupancy. */
        uint32_t high_slot=max_slot;
        while(high_slot>=1u){
            uint32_t w=high_slot>>6;uint64_t b=1ULL<<(high_slot&63u);
            if(a->mark_bits[w]&b)break;
            if(a->occupied_bits[w]&b){
                if(a->drop)a->drop(drop_ctx,a->base+(uint64_t)high_slot*(uint64_t)stride);
                a->occupied_bits[w]&=~b;
                if(a->live_count>0)a->live_count--;
                freed_slots++;
            }
            high_slot--;
        }
        a->used=(high_slot+1u)*stride;
        /* 2. Rebuild free_head cleanly over [1..high_slot] so trimmed slots never remain on free list. */
        uint32_t free_head=0;
        for(uint32_t slot=high_slot;slot>=1u;slot--){
            uint32_t w=slot>>6;uint64_t b=1ULL<<(slot&63u);
            if(a->mark_bits[w]&b)continue;
            if(a->occupied_bits[w]&b){
                if(a->drop)a->drop(drop_ctx,a->base+(uint64_t)slot*(uint64_t)stride);
                a->occupied_bits[w]&=~b;
                if(a->live_count>0)a->live_count--;
                freed_slots++;
            }
            uint32_t off=slot*stride;
            *(uint32_t *)(a->base+off)=free_head;
            free_head=off;
        }
        a->free_head=free_head;
        if(freed_slots>0){
            total_freed+=(int64_t)freed_slots;
            if(context){
                int64_t credit=(int64_t)(freed_slots*(uint64_t)stride);
                context->memory_remaining=(uint64_t)((int64_t)context->memory_remaining+credit);
            }
        }
        /* 3. Physically release trailing unused 2 MiB slabs once >= 4 MiB sit empty (guarded against underflow). */
        uint64_t slab_2m=2ULL<<20;
        uint64_t keep=(((uint64_t)a->used+slab_2m-1ULL)/slab_2m)*slab_2m;
        if(a->committed>keep&&a->committed-keep>=(4ULL<<20)){
            uint64_t release_len=a->committed-keep;
#ifdef _WIN32
            VirtualFree(a->base+keep,(SIZE_T)release_len,MEM_DECOMMIT);
#elif defined(__APPLE__)
            madvise(a->base+keep,(size_t)release_len,MADV_FREE);
            mprotect(a->base+keep,(size_t)release_len,PROT_NONE);
#else
            madvise(a->base+keep,(size_t)release_len,MADV_DONTNEED);
            mprotect(a->base+keep,(size_t)release_len,PROT_NONE);
#endif
            a->committed=keep;
        }
        total_live+=a->live_count;
    }
    world->arena_allocs_since_gc=0;
    world->arena_next_collect=total_live>4096ULL?total_live:4096ULL;
    if(context){
        int64_t after=(int64_t)context->memory_remaining;
        if(world->arena_has_drop&&world->arena_budget_set){
            uint64_t consumed=world->arena_budget_at_gc>before_sweep
                ?((uint64_t)world->arena_budget_at_gc-(uint64_t)before_sweep):0ULL;
            uint64_t reclaimed=after>before_sweep
                ?((uint64_t)after-(uint64_t)before_sweep):0ULL;
            if(consumed>0ULL&&reclaimed<(consumed/4ULL)){
                int64_t doubled=world->arena_budget_step*2;
                if(doubled<(4LL<<20))doubled=(4LL<<20);
                if(doubled>(64LL<<20))doubled=(64LL<<20);
                world->arena_budget_step=doubled;
            }else{
                world->arena_budget_step=(4LL<<20);
            }
        }
        world->arena_budget_at_gc=after;
        world->arena_budget_set=1;
    }else{
        world->arena_budget_set=0;
    }
    return total_freed;
}
static int64_t arena_live_objects(void *raw_world){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||!world->arena_active_mask)return 0;
    int64_t total=0;uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);mask&=mask-1ULL;
        total+=(int64_t)world->arenas[i].live_count;
    }
    return total;
}
static int64_t arena_live_bytes(void *raw_world){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||!world->arena_active_mask)return 0;
    int64_t total=0;uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);mask&=mask-1ULL;
        total+=(int64_t)((uint64_t)world->arenas[i].live_count*(uint64_t)world->arenas[i].stride);
    }
    return total;
}
static int32_t arena_has_live_or_pending(void *raw_world){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world)return 0;
    if(world->arena_pending_initial)return 1;
    uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);mask&=mask-1ULL;
        if(world->arenas[i].live_count>0||world->arenas[i].used>world->arenas[i].stride)return 1;
    }
    return 0;
}
#define VOK_ARENA_KEY_ROW(hi,lo) \
    {'t','y','p','e','d','_','a','r','e','n','a','_',hi,lo}
#define VOK_ARENA_KEY_8(base,h0,l0,h1,l1,h2,l2,h3,l3,h4,l4,h5,l5,h6,l6,h7,l7) \
    VOK_ARENA_KEY_ROW(h0,l0), VOK_ARENA_KEY_ROW(h1,l1), VOK_ARENA_KEY_ROW(h2,l2), VOK_ARENA_KEY_ROW(h3,l3), \
    VOK_ARENA_KEY_ROW(h4,l4), VOK_ARENA_KEY_ROW(h5,l5), VOK_ARENA_KEY_ROW(h6,l6), VOK_ARENA_KEY_ROW(h7,l7)
static const uint64_t vok_arena_census_keys[VOK_ABI_WORLD_ARENA_CAP][14] = {
    VOK_ARENA_KEY_8(0,  '0','0','0','1','0','2','0','3','0','4','0','5','0','6','0','7'),
    VOK_ARENA_KEY_8(8,  '0','8','0','9','1','0','1','1','1','2','1','3','1','4','1','5'),
    VOK_ARENA_KEY_8(16, '1','6','1','7','1','8','1','9','2','0','2','1','2','2','2','3'),
    VOK_ARENA_KEY_8(24, '2','4','2','5','2','6','2','7','2','8','2','9','3','0','3','1'),
    VOK_ARENA_KEY_8(32, '3','2','3','3','3','4','3','5','3','6','3','7','3','8','3','9'),
    VOK_ARENA_KEY_8(40, '4','0','4','1','4','2','4','3','4','4','4','5','4','6','4','7'),
    VOK_ARENA_KEY_8(48, '4','8','4','9','5','0','5','1','5','2','5','3','5','4','5','5'),
    VOK_ARENA_KEY_8(56, '5','6','5','7','5','8','5','9','6','0','6','1','6','2','6','3')
};
#define VOK_ARENA_TYPE_1(i) {NULL,(const unsigned char *)vok_arena_census_keys[i],sizeof(vok_arena_census_keys[i]),NULL,0,NULL,NULL,NULL}
#define VOK_ARENA_TYPE_8(b) \
    VOK_ARENA_TYPE_1((b)+0),VOK_ARENA_TYPE_1((b)+1),VOK_ARENA_TYPE_1((b)+2),VOK_ARENA_TYPE_1((b)+3), \
    VOK_ARENA_TYPE_1((b)+4),VOK_ARENA_TYPE_1((b)+5),VOK_ARENA_TYPE_1((b)+6),VOK_ARENA_TYPE_1((b)+7)
static const Vok_HeapType vok_arena_census_types[VOK_ABI_WORLD_ARENA_CAP] = {
    VOK_ARENA_TYPE_8(0),VOK_ARENA_TYPE_8(8),VOK_ARENA_TYPE_8(16),VOK_ARENA_TYPE_8(24),
    VOK_ARENA_TYPE_8(32),VOK_ARENA_TYPE_8(40),VOK_ARENA_TYPE_8(48),VOK_ARENA_TYPE_8(56)
};
static void arena_visit(void *raw_world, void (*each)(void *user, const Vok_HeapType *type, uint64_t bytes), void *user){
    Vok_WorldServices *world=(Vok_WorldServices *)raw_world;
    if(!world||!each||!world->arena_active_mask)return;
    uint64_t mask=world->arena_active_mask;
    while(mask){
        uint32_t i=(uint32_t)__builtin_ctzll(mask);mask&=mask-1ULL;
        struct Vok_TypedArena *a=&world->arenas[i];
        if(!a->live_count||!a->stride)continue;
        for(uint64_t k=0;k<a->live_count;k++)each(user,&vok_arena_census_types[i],(uint64_t)a->stride);
    }
}
int32_t vok_services_arena_alloc(Vok_Context *context,uint32_t arena_id,uint32_t elem_size,uint32_t elem_align,
                                 Vok_ArenaTraceFn trace_fn,Vok_ArenaDropFn drop_fn,const void *initial,uint32_t *out_handle){
    if(!out_handle)return VOK_SERVICES_ARGUMENT;
    *out_handle=0;
    if(!context||!initial||!elem_size||!elem_align||(elem_align&(elem_align-1u))!=0||elem_align>64u
       ||arena_id>=VOK_ABI_WORLD_ARENA_CAP)return VOK_SERVICES_ARGUMENT;
    Vok_ServiceCall *call=innermost;
    Vok_WorldServices *world=(call&&context==&call->context)?call->world:vok_services_context(context);
    if(!world)return VOK_SERVICES_WORLD;
    int32_t owner_err=world_owner(world);
    if(owner_err)return owner_err;
    if(world->arena_marking)return VOK_SERVICES_BUSY;
    /* Check NO_ALLOC before any GC, hook registration, or allocation side effect. */
    if(context->grants&VOK_GRANT_NO_ALLOC)return VOK_FAULT_MEMORY;
    uint32_t align=elem_align<4u?4u:elem_align;
    uint32_t min_sz=elem_size<4u?4u:elem_size;
    if(min_sz>(1u<<28))return VOK_SERVICES_ARGUMENT;
    uint32_t stride=(min_sz+align-1u)&~(align-1u);
    struct Vok_TypedArena *arena=&world->arenas[arena_id];
    if(arena->base&&(arena->stride!=stride||arena->elem_size!=elem_size||arena->elem_align!=elem_align
                     ||arena->trace!=trace_fn||arena->drop!=drop_fn))
        return VOK_SERVICES_ARGUMENT;
    if(!world->arena_hook_installed){vok_heap_ensure_used(world->heap);world->arena_hook_installed=1;}
    if(trace_fn&&vok_heap_is_stress(world->heap)){
        int32_t verr=vok_heap_validate_arena_initial(world->heap,trace_fn,initial);
        if(verr)return verr;
    }
    int32_t error=0;
    int64_t need=(int64_t)stride;
    int budget_charged=0;
    int collected_this_call=0;
    world->arena_pending_initial=initial;
    world->arena_pending_trace=trace_fn;
    if(world->arena_next_collect==0)world->arena_next_collect=4096ULL;
    if(drop_fn)world->arena_has_drop=1;
    int budget_drop_due=0;
    if(world->arena_has_drop){
        int64_t cur=(int64_t)context->memory_remaining;
        if(world->arena_budget_step==0)world->arena_budget_step=(4LL<<20);
        if(!world->arena_budget_set||cur>world->arena_budget_at_gc){
            world->arena_budget_at_gc=cur;
            world->arena_budget_set=1;
        }
        int64_t cap_step=world->arena_budget_at_gc>0?(world->arena_budget_at_gc/4):(4LL<<20);
        if(cap_step<(256LL<<10))cap_step=(256LL<<10);
        int64_t step=world->arena_budget_step<cap_step?world->arena_budget_step:cap_step;
        if(((uint64_t)world->arena_budget_at_gc-(uint64_t)cur)>=(uint64_t)step)budget_drop_due=1;
    }
    /* Threshold / budget-drop / stress GC before reserving a new slot. */
    int stress_due=vok_heap_arena_stress_due(world->heap);
    if(stress_due||budget_drop_due||(arena->free_head==0&&world->arena_allocs_since_gc>=world->arena_next_collect)){
        if(vok_heap_defer_depth(world->heap)>0){
            vok_heap_mark_deferred(world->heap);
        }else{
            uint64_t reclaimed=0;
            int32_t cerr=vok_heap_collect(world->heap,context,&reclaimed);
            if(cerr&&cerr!=VOK_HEAP_BUSY){error=cerr;goto out;}
            if(cerr==0)collected_this_call=1;
        }
    }
    /* Budget charge: try refill, then GC once, then recheck budget before refill again. */
    if((int64_t)context->memory_remaining<need&&!vok_memory_more((int64_t *)context,need)){
        if(!collected_this_call){
            uint64_t reclaimed=0;
            int32_t cerr=vok_heap_collect(world->heap,context,&reclaimed);
            if(cerr&&cerr!=VOK_HEAP_BUSY){error=cerr;goto out;}
            if(cerr==0)collected_this_call=1;
        }
        if((int64_t)context->memory_remaining<need&&!vok_memory_more((int64_t *)context,need)){
            error=VOK_FAULT_MEMORY;goto out;
        }
    }
    context->memory_remaining=(uint64_t)((int64_t)context->memory_remaining-need);
    budget_charged=1;
    uint32_t off=0;
    if(arena->free_head!=0){
        off=arena->free_head;
        arena->free_head=*(uint32_t *)(arena->base+off);
    }else{
        if(!arena->base){
            static const uint64_t reserves[4]={1ULL<<31,256ULL<<20,64ULL<<20,16ULL<<20};
#ifdef _WIN32
            uint64_t page=4096ULL;
#else
            long ps=sysconf(_SC_PAGESIZE);
            uint64_t page=(ps>4096L)?(uint64_t)ps:4096ULL;
#endif
            /* Stagger per-arena virtual bases by distinct pages so consecutive power-of-two
             * reservations do not share identical lower virtual address bits (L1D uTAG aliasing). */
            uint64_t bias_slots=(page>16384ULL)?16ULL:64ULL;
            uint64_t bias=((uint64_t)arena_id%bias_slots)*page;
            uint8_t *base=NULL;uint64_t reserve=0;
            for(int r=0;r<4;r++){
                if(reserves[r]<=bias||reserves[r]-bias<(uint64_t)stride*2ULL)continue;
#ifdef _WIN32
                base=(uint8_t *)VirtualAlloc(NULL,(SIZE_T)reserves[r],MEM_RESERVE,PAGE_NOACCESS);
                if(base){reserve=reserves[r];break;}
#else
                void *mapped=mmap(NULL,(size_t)reserves[r],PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);
                if(mapped!=MAP_FAILED){base=(uint8_t *)mapped;reserve=reserves[r];break;}
#endif
            }
            if(!base){error=VOK_FAULT_MEMORY;goto out;}
            arena->base=base+bias;arena->reserved=reserve-bias;arena->committed=0;arena->base_bias=(uint32_t)bias;
            arena->stride=stride;arena->elem_size=elem_size;arena->elem_align=elem_align;
            arena->trace=trace_fn;arena->drop=drop_fn;arena->used=stride;
            world->arena_bases[arena_id]=arena->base;
            world->arena_active_mask|=(1ULL<<arena_id);
        }
        for(int attempt=0;attempt<2;attempt++){
            if(arena->free_head!=0){
                off=arena->free_head;arena->free_head=*(uint32_t *)(arena->base+off);break;
            }
            uint64_t off64=(uint64_t)arena->used;
            uint64_t end64=off64+(uint64_t)stride;
            if(end64>arena->reserved||end64>(uint64_t)UINT32_MAX){
                if(!collected_this_call){
                    uint64_t reclaimed=0;
                    int32_t cerr=vok_heap_collect(world->heap,context,&reclaimed);
                    if(cerr&&cerr!=VOK_HEAP_BUSY){error=cerr;goto out;}
                    if(cerr==0){collected_this_call=1;continue;}
                }
                error=VOK_FAULT_MEMORY;goto out;
            }
            uint32_t slot=(uint32_t)(off64/(uint64_t)stride);
            uint32_t need_words=(slot>>6)+1u;
            if(need_words>arena->bit_words){
                uint32_t next_words=arena->bit_words?arena->bit_words*2u:64u;
                while(next_words<need_words)next_words*=2u;
                int64_t delta=(int64_t)((uint64_t)(next_words-arena->bit_words)*16ULL);
                if(!vok_memory_charge(delta)){
                    if(!collected_this_call){
                        uint64_t reclaimed=0;
                        int32_t cerr=vok_heap_collect(world->heap,context,&reclaimed);
                        if(cerr&&cerr!=VOK_HEAP_BUSY){error=cerr;goto out;}
                        if(cerr==0){collected_this_call=1;continue;}
                    }
                    error=VOK_FAULT_MEMORY;goto out;
                }
                uint64_t *new_occ=calloc((size_t)next_words,sizeof(uint64_t));
                uint64_t *new_mrk=new_occ?calloc((size_t)next_words,sizeof(uint64_t)):NULL;
                if(!new_occ||!new_mrk){free(new_occ);free(new_mrk);error=VOK_FAULT_MEMORY;goto out;}
                if(arena->bit_words){
                    memcpy(new_occ,arena->occupied_bits,(size_t)arena->bit_words*sizeof(uint64_t));
                    memcpy(new_mrk,arena->mark_bits,(size_t)arena->bit_words*sizeof(uint64_t));
                }
                free(arena->occupied_bits);
                free(arena->mark_bits);
                arena->occupied_bits=new_occ;
                arena->mark_bits=new_mrk;
                arena->bit_words=next_words;
            }
            if(end64>arena->committed){
                uint64_t slab=arena->committed?(2ULL<<20):(64ULL<<10);
                uint64_t need_commit=end64-arena->committed;
                uint64_t grow=((need_commit+slab-1ULL)/slab)*slab;
                if(arena->committed+grow>arena->reserved)grow=arena->reserved-arena->committed;
                if(!vok_memory_charge((int64_t)grow)){
                    if(!collected_this_call){
                        uint64_t reclaimed=0;
                        int32_t cerr=vok_heap_collect(world->heap,context,&reclaimed);
                        if(cerr&&cerr!=VOK_HEAP_BUSY){error=cerr;goto out;}
                        if(cerr==0){collected_this_call=1;continue;}
                    }
                    error=VOK_FAULT_MEMORY;goto out;
                }
#ifdef _WIN32
                if(!VirtualAlloc(arena->base+arena->committed,(SIZE_T)grow,MEM_COMMIT,PAGE_READWRITE)){
                    error=VOK_FAULT_MEMORY;goto out;
                }
#else
                if(mprotect(arena->base+arena->committed,(size_t)grow,PROT_READ|PROT_WRITE)!=0){
                    error=VOK_FAULT_MEMORY;goto out;
                }
#endif
                arena->committed+=grow;
            }
            off=(uint32_t)off64;
            arena->used=(uint32_t)end64;
            break;
        }
        if(off==0){error=VOK_FAULT_MEMORY;goto out;}
    }
    memcpy(arena->base+off,initial,(size_t)elem_size);
    uint32_t slot=off/stride;
    arena->occupied_bits[slot>>6]|=(1ULL<<(slot&63u));
    arena->live_count+=1u;
    world->arena_allocs_since_gc+=1u;
    budget_charged=0;
    *out_handle=off;
out:
    world->arena_pending_initial=NULL;
    world->arena_pending_trace=NULL;
    if(budget_charged)context->memory_remaining=(uint64_t)((int64_t)context->memory_remaining+need);
    return error;
}
/* Fast-path helpers exported by runtime/heap.vok; offsets below are checked by heap.vok generatedOffsets(). */
int32_t vok_services_ref_lend_slow(Vok_Context *,Vok_Ref,const Vok_HeapType *,void **payload);
int32_t vok_services_ref_return_slow(Vok_Context *,Vok_Ref);
int32_t vok_services_ref_return_mark(Vok_Heap *,void *object);
#define HEAP_REMEMBERED VOK_ABI_HEAP_REMEMBERED
#define HEAP_REMEMBERED_COUNT VOK_ABI_HEAP_REMEMBERED_COUNT
#define OBJ_HOLDS VOK_ABI_HEAP_OBJECT_HOLDS
#define OBJ_FLAGS VOK_ABI_HEAP_OBJECT_FLAGS
VOK_ABI_ASSERT(VOK_ABI_HEAP_OBJECT_FLAGS == VOK_ABI_HEAP_OBJECT_PAYLOAD - 1, "generated barrier: HeapObject flags must sit at payload - 1");
#define OBJ_OLD_MASK 7
#define OBJ_OLD_BIT 2
#define OBJ_REMEMBERED_BIT 4
#define OBJ_GIVEN_BIT 8
#define HOLDS_BUFFERS_BIT 2
#define GUARD_LENT_BIT 1ULL
static inline int heap_addr_probe(char *heap,uint64_t reference){
    uint64_t *table=*(uint64_t **)(heap+VOK_ABI_HEAP_ADDR_TABLE);
    if(__builtin_expect(!table,0))return 0;
    uint64_t mask=*(uint64_t *)(heap+VOK_ABI_HEAP_ADDR_MASK);
    uint64_t bucket=(((reference>>4)*0x9E3779B97F4A7C15ULL)>>32)&mask;
    for(;;){
        uint64_t entry=table[bucket];
        if(entry==reference)return 1;
        if(entry==0)return 0;
        bucket=(bucket+1)&mask;
    }
}
int32_t vok_services_ref_lend(Vok_Context *context,Vok_Ref reference,const Vok_HeapType *type,void **payload){
    Vok_ServiceCall *call=innermost;
    if(__builtin_expect(!payload||!call||&call->context!=context||reference==0||(reference&7ULL)!=0||!type||(((uintptr_t)type)&7ULL)!=0,0))
        return vok_services_ref_lend_slow(context,reference,type,payload);
    char *heap=(char *)call->world->heap;
    if(__builtin_expect(*(int64_t *)(heap+VOK_ABI_HEAP_TRACING)!=0,0))
        return vok_services_ref_lend_slow(context,reference,type,payload);
    if(__builtin_expect(!heap_addr_probe(heap,reference),0))
        return vok_services_ref_lend_slow(context,reference,type,payload);
    char *obj=(char *)(uintptr_t)reference;
    uint64_t want=(uint64_t)(uintptr_t)heap^(uint64_t)(uintptr_t)type;
    if(__builtin_expect(*(uint64_t *)obj!=want,0))
        return vok_services_ref_lend_slow(context,reference,type,payload);
    uint8_t flags=*(uint8_t *)(obj+OBJ_FLAGS);
    if(__builtin_expect((flags&OBJ_OLD_MASK)==OBJ_OLD_BIT,0)){
        *(uint8_t *)(obj+OBJ_FLAGS)=(uint8_t)(flags|OBJ_REMEMBERED_BIT);
        int64_t count=*(int64_t *)(heap+HEAP_REMEMBERED_COUNT);
        uint32_t idx=(*(uint32_t *)(obj+VOK_ABI_HEAP_OBJECT_HANDLE))-1u;
        (*(uint32_t **)(heap+HEAP_REMEMBERED))[count]=idx;
        *(int64_t *)(heap+HEAP_REMEMBERED_COUNT)=count+1;
    }
    *(uint64_t *)obj=want|GUARD_LENT_BIT;
    *payload=obj+VOK_ABI_HEAP_OBJECT_PAYLOAD;
    return 0;
}
int32_t vok_services_ref_return(Vok_Context *context,Vok_Ref reference){
    Vok_ServiceCall *call=innermost;
    if(__builtin_expect(!call||&call->context!=context||reference==0||(reference&7ULL)!=0,0))
        return vok_services_ref_return_slow(context,reference);
    char *heap=(char *)call->world->heap;
    if(__builtin_expect(*(int64_t *)(heap+VOK_ABI_HEAP_TRACING)!=0,0))
        return vok_services_ref_return_slow(context,reference);
    if(__builtin_expect(!heap_addr_probe(heap,reference),0))
        return vok_services_ref_return_slow(context,reference);
    char *obj=(char *)(uintptr_t)reference;
    uint64_t guard=*(uint64_t *)obj;
    if(__builtin_expect((guard&GUARD_LENT_BIT)==0,0))
        return vok_services_ref_return_slow(context,reference);
    *(uint64_t *)obj=guard&~GUARD_LENT_BIT;
    if(__builtin_expect((*(uint8_t *)(obj+OBJ_FLAGS)&OBJ_GIVEN_BIT)==0&&(*(uint8_t *)(obj+OBJ_HOLDS)&HOLDS_BUFFERS_BIT)!=0,0))
        return vok_services_ref_return_mark((Vok_Heap *)heap,obj);
    return 0;
}
int32_t vok_services_enter(Vok_WorldServices *world,Vok_ServiceCall *call,
                             const Vok_HeapValueRoot *values,uint32_t count){
    int32_t error=world_owner(world);if(error)return error;
    if(!call||call->world)return VOK_SERVICES_ARGUMENT;
    error=vok_heap_push_value_roots(world->heap,&call->roots,values,count);if(error)return error;
    call->context=vok_context();call->context.world_services=world;
    call->world=world;call->previous=world->services->calls;
    world->services->calls=call;world->active_calls++;innermost=call;return 0;
}
int32_t vok_services_leave(Vok_ServiceCall *call){
    if(!call)return VOK_SERVICES_ARGUMENT;Vok_WorldServices *world=call->world;
    int32_t error=world_owner(world);if(error)return error;
    if(world->services->calls!=call)return VOK_SERVICES_BUSY;
    error=vok_heap_pop_roots(&call->roots);if(error)return error;
    world->services->calls=call->previous;world->active_calls--;
    if(innermost==call)innermost=call->previous;
    memset(call,0,sizeof(*call));return 0;
}
typedef struct {Vok_WorldServices *world;Vok_IOCallback callback;void *user;} Completion;
static Completion *completion(Vok_WorldServices *world,Vok_IOCallback callback,void *user){
    Completion *state=vok_block_alloc(sizeof(*state));if(state)*state=(Completion){world,callback,user};return state;
}
static void completed(void *user,Vok_IOResult result){
    Completion *state=user;Vok_WorldServices *world=state->world;
    /* Pin code/storage through the user callback, including inline reentrancy
     * of cancellation and new submissions. Cancel request is not completion. */
    state->callback(state->user,result);world->pending--;vok_block_free(state,sizeof(*state));
}
int32_t vok_services_signal_open(Vok_WorldServices *world,int standing,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;
    error=vok_io_signal_open(io,world->epoch,standing,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}return error;
}
int32_t vok_services_timer(Vok_WorldServices *world,uint64_t delay,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;
    error=vok_io_timer(io,delay,world->epoch,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}return error;
}
int32_t vok_services_fs_grant(Vok_WorldServices *world,int32_t fd,uint32_t permissions,Vok_FSCap *output){
    if(output)*output=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_grant(world->services->resources,fd,permissions,world->epoch,output);
}
int32_t vok_services_fs_attenuate(Vok_WorldServices *world,Vok_FSCap cap,uint32_t permissions,Vok_FSCap *output){
    if(output)*output=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_attenuate(world->services->resources,cap,world->epoch,permissions,output);
}
int32_t vok_services_fs_open(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,uint32_t permissions,Vok_File *output){
    if(output)*output=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_open(world->services->resources,cap,world->epoch,path,length,permissions,output);
}
int32_t vok_services_fs_open_path(Vok_WorldServices *world,const char *path,uint32_t length,uint32_t permissions,Vok_File *output){
    if(output)*output=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_open_path(world->services->resources,world->epoch,path,length,permissions,output);
}
int32_t vok_services_fs_remove(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_remove(world->services->resources,cap,world->epoch,path,length);
}
int32_t vok_services_fs_touch(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_touch(world->services->resources,cap,world->epoch,path,length);
}
int32_t vok_services_fs_make(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_make(world->services->resources,cap,world->epoch,path,length);
}
int32_t vok_services_fs_read_link(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,char target[VOK_FS_PATH_CAPACITY],uint32_t *size){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_read_link(world->services->resources,cap,world->epoch,path,length,target,size);
}
int32_t vok_services_fs_make_link(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,const char *target,uint32_t size){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_make_link(world->services->resources,cap,world->epoch,path,length,target,size);
}
int32_t vok_services_fs_attribute(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,const char *name,uint32_t size,
                                      char value[VOK_FS_ATTRIBUTE_CAPACITY],uint32_t *read){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_attribute(world->services->resources,cap,world->epoch,path,length,name,size,value,read);
}
int32_t vok_services_fs_set_attribute(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,const char *name,uint32_t size,
                                          const char *value,uint32_t bytes){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_set_attribute(world->services->resources,cap,world->epoch,path,length,name,size,value,bytes);
}
int32_t vok_services_fs_watch(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,int *fd){
    *fd=-1;int32_t error=world_owner(world);if(error)return error;return vok_fs_watch(world->services->resources,cap,world->epoch,path,length,fd);
}
int32_t vok_services_fs_watch_add(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,int into,int *wd){
    *wd=-1;int32_t error=world_owner(world);if(error)return error;return vok_fs_watch_add(world->services->resources,cap,world->epoch,path,length,into,wd);
}
int32_t vok_services_fs_clone_file(Vok_WorldServices *world,Vok_FSCap cap,Vok_FSCap target,const char *from,uint32_t length,const char *to,uint32_t size,uint32_t immutable,uint32_t durable,Vok_FSOffload offload,void *offload_state){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_clone_file(world->services->resources,cap,target,world->epoch,from,length,to,size,immutable,durable,offload,offload_state);
}
int32_t vok_services_fs_info(Vok_WorldServices *world,Vok_File file,uint64_t *size,int64_t *modified){
    *size=0;*modified=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_info(world->services->resources,file,world->epoch,size,modified);
}
int32_t vok_services_fs_lock(Vok_WorldServices *world,Vok_File file,int32_t *taken){
    *taken=0;int32_t error=world_owner(world);if(error)return error;
    return vok_fs_file_lock(world->services->resources,file,world->epoch,taken);
}
int32_t vok_services_fs_entries(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,Vok_Resource *out){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_entries(world->services->resources,cap,world->epoch,path,length,out);
}
int32_t vok_services_fs_entries_read(Vok_WorldServices *world,Vok_Resource entries,uint32_t limit,char **names,size_t *size){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_entries_read(world->services->resources,entries,world->epoch,limit,names,size);
}
int32_t vok_services_fs_path_info(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,int64_t out[4]){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_path_info(world->services->resources,cap,world->epoch,path,length,out);
}
int32_t vok_services_fs_file_info(Vok_WorldServices *world,Vok_File file,int64_t out[4]){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_file_info(world->services->resources,file,world->epoch,out);
}
int32_t vok_services_fs_set_mode(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,uint32_t mode){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_set_mode(world->services->resources,cap,world->epoch,path,length,mode);
}
int32_t vok_services_fs_rename(Vok_WorldServices *world,Vok_FSCap cap,const char *from,uint32_t from_length,const char *to,uint32_t to_length){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_rename(world->services->resources,cap,world->epoch,from,from_length,to,to_length);
}
int32_t vok_services_fs_rename_to(Vok_WorldServices *world,Vok_FSCap cap,Vok_FSCap destination,const char *from,uint32_t from_length,const char *to,uint32_t to_length,uint32_t no_replace){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_rename_to(world->services->resources,cap,destination,world->epoch,from,from_length,to,to_length,no_replace);
}
int32_t vok_services_fs_file_mode(Vok_WorldServices *world,Vok_File file,uint32_t mode){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_file_mode(world->services->resources,file,world->epoch,mode);
}
int32_t vok_services_fs_file_touch(Vok_WorldServices *world,Vok_File file){
    int32_t error=world_owner(world);if(error)return error;return vok_fs_file_touch(world->services->resources,file,world->epoch);
}
int32_t vok_services_fs_sub(Vok_WorldServices *world,Vok_FSCap cap,const char *path,uint32_t length,Vok_FSCap *output){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_sub(world->services->resources,cap,world->epoch,path,length,output);
}
int32_t vok_services_fs_control(Vok_WorldServices *world,Vok_Resource resource,uint32_t directory,uint32_t kind,int64_t length,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;
    error=vok_fs_control(world->services->resources,io,resource,world->epoch,directory,kind,length,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}return error;
}
static int32_t file_submit(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,
                          uint64_t start,uint64_t size,int64_t offset,Vok_IOCallback callback,void *user,Vok_IOOp **output,uint32_t write){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;
    if(write)error=vok_fs_write(world->services->resources,io,file,world->epoch,buffer,start,size,offset,completed,state,output);
    else error=vok_fs_read(world->services->resources,io,file,world->epoch,buffer,start,size,offset,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}return error;
}
int32_t vok_services_fs_read(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,uint64_t start,uint64_t size,int64_t offset,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    return file_submit(world,file,buffer,start,size,offset,callback,user,output,0);
}
int32_t vok_services_fs_read_now(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,uint64_t start,uint64_t size,int64_t offset,uint64_t *transferred){
    if(world_owner(world))return VOK_FS_LATER;
    return vok_fs_read_now(world->services->resources,file,world->epoch,buffer,start,size,offset,transferred);
}
int32_t vok_services_fs_read_many_now(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,const int64_t *parts,int64_t count,uint64_t total){
    if(world_owner(world))return VOK_FS_LATER;
    return vok_fs_read_many_now(world->services->resources,file,world->epoch,buffer,parts,count,total);
}
int32_t vok_services_fs_write(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,uint64_t start,uint64_t size,int64_t offset,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    return file_submit(world,file,buffer,start,size,offset,callback,user,output,1);
}
int32_t vok_services_fs_write_now(Vok_WorldServices *world,Vok_File file,Vok_Buffer *buffer,uint64_t start,uint64_t size,int64_t offset,uint64_t *transferred){
    if(world_owner(world))return VOK_FS_LATER;
    return vok_fs_write_now(world->services->resources,file,world->epoch,buffer,start,size,offset,transferred);
}
int32_t vok_services_close(Vok_WorldServices *world,Vok_Resource resource){
    int32_t error=world_owner(world);if(error)return error;
    /* Validate World without borrowing or knowing the concrete resource kind.
     * The table owner performs this close atomically; no forgeable kind adapter. */
    return vok_resource_close_world(world->services->resources,resource,world->epoch);
}

/* Every TCP/UDP/DNS completion goes through `completed`, so the World counts it. */
#define WORLD_SUBMIT(call) \
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error; \
    if(!callback||!output)return VOK_SERVICES_ARGUMENT; \
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY; \
    world->pending++;error=(call); \
    if(error){world->pending--;vok_block_free(state,sizeof(*state));} \
    return error;
Vok_TCP *vok_services_tcp_create(Vok_WorldServices *world){
    if(world_owner(world))return NULL;
    Vok_IO *io=ensure_io(world->services);
    return io?vok_tcp_create(io,world->epoch):NULL;
}
int32_t vok_services_tcp_connect(Vok_WorldServices *world,Vok_TCP *tcp,const char *address,uint16_t port,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_tcp_connect(tcp,address,port,world->epoch,completed,state,output))
}
int32_t vok_services_tcp_listen(Vok_WorldServices *world,Vok_TCP *tcp,const char *address,uint16_t port,int32_t shared,int32_t *bound){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_listen(tcp,address,port,SOMAXCONN,shared,world->epoch,bound);
}
int32_t vok_services_tcp_peer(Vok_WorldServices *world,Vok_TCP *tcp,char *text,int32_t length){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_peer(tcp,world->epoch,text,length);
}
int32_t vok_services_tcp_backlog(Vok_WorldServices *world,Vok_TCP *tcp,int32_t backlog){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_backlog(tcp,backlog,world->epoch);
}
Vok_TCP *vok_services_unix_create(Vok_WorldServices *world){
    if(world_owner(world))return NULL;
    Vok_IO *io=ensure_io(world->services);
    return io?vok_unix_create(io,world->epoch):NULL;
}
int32_t vok_services_unix_listen(Vok_WorldServices *world,Vok_TCP *tcp,const char *path){
    int32_t error=world_owner(world);if(error)return error;
    return vok_unix_listen(tcp,path,world->epoch);
}
int32_t vok_services_unix_connect(Vok_WorldServices *world,Vok_TCP *tcp,const char *path,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_unix_connect(tcp,path,world->epoch,completed,state,output))
}
int32_t vok_services_unix_open(Vok_WorldServices *world,Vok_TCP *tcp,int fd){
    int32_t error=world_owner(world);if(error)return error;
    return vok_unix_open(tcp,fd,world->epoch);
}
int32_t vok_services_unix_descriptor(Vok_WorldServices *world,Vok_TCP *tcp,int *fd){
    int32_t error=world_owner(world);if(error)return error;
    return vok_unix_descriptor(tcp,world->epoch,fd);
}
int32_t vok_services_tcp_open(Vok_WorldServices *world,Vok_TCP *tcp,int fd){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_open(tcp,fd,world->epoch);
}
int32_t vok_services_tcp_descriptor(Vok_WorldServices *world,Vok_TCP *tcp,int *fd){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_descriptor(tcp,world->epoch,fd);
}
int32_t vok_services_tcp_adopt(Vok_WorldServices *world,Vok_TCP *tcp,int fd,int32_t *bound){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_adopt(tcp,fd,world->epoch,bound);
}
int32_t vok_services_tcp_accept(Vok_WorldServices *world,Vok_TCP *tcp,Vok_TCP **accepted,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_tcp_accept(tcp,world->epoch,accepted,completed,state,output))
}
int32_t vok_services_tcp_read(Vok_WorldServices *world,Vok_TCP *tcp,Vok_Buffer *buffer,uint64_t start,uint64_t size,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_tcp_read(tcp,buffer,start,size,world->epoch,completed,state,output))
}
int32_t vok_services_tcp_write(Vok_WorldServices *world,Vok_TCP *tcp,Vok_Buffer *buffer,uint64_t start,uint64_t size,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_tcp_write(tcp,buffer,start,size,world->epoch,completed,state,output))
}
int32_t vok_services_tcp_stream(Vok_WorldServices *world,Vok_TCP *tcp,Vok_TCPAllocate allocate,Vok_TCPDeliver deliver,void *user){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_stream(tcp,world->epoch,allocate,deliver,user);
}
int64_t vok_services_tcp_try_write(Vok_WorldServices *world,Vok_TCP *tcp,const void *data,uint64_t size){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_try_write(tcp,data,size,world->epoch);
}
int64_t vok_services_tcp_send_soon(Vok_WorldServices *world,Vok_TCP *tcp,const void *data,uint64_t size,int32_t last,Vok_TCPRest rest,void *user){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_send_soon(tcp,data,size,world->epoch,last,rest,user);
}
void vok_services_sends_flush(Vok_WorldServices *world){if(!world_owner(world))vok_io_sends_flush(world->services->io);}
/* One turn of the loop with no wait, from a task that has more to do. */
void vok_services_look(Vok_WorldServices *world){if(!world_owner(world))vok_services_run(world->services,0);}
int32_t vok_services_tcp_shutdown(Vok_WorldServices *world,Vok_TCP *tcp){
    int32_t error=world_owner(world);if(error)return error;
    return vok_tcp_shutdown(tcp,world->epoch);
}
int32_t vok_services_tcp_close(Vok_WorldServices *world,Vok_TCP *tcp,Vok_IOCallback callback,void *user){
    Vok_IOOp *unused=NULL;Vok_IOOp **output=&unused;
    WORLD_SUBMIT(vok_tcp_close(tcp,world->epoch,completed,state))
}
/* Close TCP with nothing waiting for it: its descriptor closes in the call, its handle at the loop's next turn. */
static void left(void *user,Vok_IOResult result){(void)result;Vok_WorldServices *world=user;world->pending--;world->leaving--;}
int32_t vok_services_tcp_leave(Vok_WorldServices *world,Vok_TCP *tcp){
    int32_t error=world_owner(world);if(error)return error;
    error=vok_tcp_close(tcp,world->epoch,left,world);if(!error){world->pending++;world->leaving++;}
    return error;
}
/* Before the World is released: when only such closes are left, one turn of the loop ends them. Anything else still
 * pending may point at a task that is gone, so the loop does not run and the release refuses. */
void vok_world_services_settle(Vok_WorldServices *world){
    if(!world_owner(world)&&world->leaving&&world->pending==world->leaving)vok_services_run(world->services,0);
}
Vok_UDP *vok_services_udp_create(Vok_WorldServices *world){
    if(world_owner(world))return NULL;
    Vok_IO *io=ensure_io(world->services);
    return io?vok_udp_create(io,world->epoch):NULL;
}
int32_t vok_services_udp_bind(Vok_WorldServices *world,Vok_UDP *udp,const char *address,uint16_t port,bool shared,int32_t *bound){
    int32_t error=world_owner(world);if(error)return error;
    return vok_udp_bind(udp,address,port,shared,world->epoch,bound);
}
int64_t vok_services_udp_try_send(Vok_WorldServices *world,Vok_UDP *udp,const char *address,uint16_t port,const void *data,uint64_t size){
    int32_t error=world_owner(world);if(error)return error;
    return vok_udp_try_send(udp,address,port,data,size,world->epoch);
}
int64_t vok_services_udp_try_receive(Vok_WorldServices *world,Vok_UDP *udp,void *data,uint64_t size,char *sender,int32_t *sender_port){
    int32_t error=world_owner(world);if(error)return error;
    return vok_udp_try_receive(udp,data,size,sender,sender_port,world->epoch);
}
int64_t vok_services_udp_option(Vok_WorldServices *world,Vok_UDP *udp,int32_t which,int64_t value){
    int32_t error=world_owner(world);if(error)return error;
    return vok_udp_option(udp,which,value,world->epoch);
}
int32_t vok_services_udp_send(Vok_WorldServices *world,Vok_UDP *udp,const char *address,uint16_t port,Vok_Buffer *buffer,uint64_t start,uint64_t size,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_udp_send(udp,address,port,buffer,start,size,world->epoch,completed,state,output))
}
int32_t vok_services_udp_receive(Vok_WorldServices *world,Vok_UDP *udp,Vok_Buffer *buffer,uint64_t start,uint64_t size,char *sender,int32_t *sender_port,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    WORLD_SUBMIT(vok_udp_receive(udp,buffer,start,size,sender,sender_port,world->epoch,completed,state,output))
}
int32_t vok_services_udp_close(Vok_WorldServices *world,Vok_UDP *udp,Vok_IOCallback callback,void *user){
    Vok_IOOp *unused=NULL;Vok_IOOp **output=&unused;
    WORLD_SUBMIT(vok_udp_close(udp,world->epoch,completed,state))
}
int32_t vok_services_resolve(Vok_WorldServices *world,const char *host,char *address,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;error=vok_io_resolve(io,host,world->epoch,address,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}
    return error;
}
int32_t vok_services_work(Vok_WorldServices *world,Vok_NativeWork work,void *work_state,Vok_IOCallback callback,void *user,Vok_IOOp **output){
    if(output)*output=NULL;int32_t error=world_owner(world);if(error)return error;
    if(!callback||!output)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;error=vok_io_work(io,work,work_state,world->epoch,completed,state,output);
    if(error){world->pending--;vok_block_free(state,sizeof(*state));}
    return error;
}

int32_t vok_services_standard(Vok_WorldServices *world,int fd,Vok_TCP **out){
    int error=world_owner(world);if(error)return error;
    Vok_IO *io=ensure_io(world->services);if(!io){if(out)*out=NULL;return VOK_SERVICES_MEMORY;}
    return vok_io_standard(io,world->epoch,fd,out);
}
int32_t vok_services_spawn(Vok_WorldServices *world,const char *program,char **args,
                              const char *cwd,char **env,const int modes[3],Vok_TCP *pipes[3],
                              const Vok_ProcessGrant *handed,int handed_count,int detached,
                              Vok_IOCallback callback,void *user,Vok_ChildProcess **out,int64_t *pid){
    if(out)*out=NULL;
    int error=world_owner(world);if(error)return error;
    if(!callback||!out)return VOK_SERVICES_ARGUMENT;
    Vok_IO *io=ensure_io(world->services);if(!io)return VOK_SERVICES_MEMORY;
    Completion *state=completion(world,callback,user);if(!state)return VOK_SERVICES_MEMORY;
    world->pending++;
    error=vok_io_spawn(io,world->epoch,program,args,cwd,env,modes,pipes,handed,handed_count,detached,completed,state,out,pid);
    if(error&&!*out){world->pending--;vok_block_free(state,sizeof(*state));}
    return error;
}
int32_t vok_services_file_grant(Vok_WorldServices *world,int fd,uint32_t permissions,Vok_File *out){
    int error=world_owner(world);if(error)return error;
    return vok_fs_file_grant(world->services->resources,fd,permissions,world->epoch,out);
}
int32_t vok_services_file_descriptor(Vok_WorldServices *world,Vok_File file,uint32_t permission,int *out){
    int error=world_owner(world);if(error)return error;
    return vok_fs_file_descriptor(world->services->resources,file,world->epoch,permission,out);
}

int32_t vok_services_fs_temporary(Vok_WorldServices *world,Vok_FSCap *out,char path[VOK_TEMPORARY_PATH]){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_temporary(world->services->resources,world->epoch,out,path);
}
int32_t vok_services_fs_stage(Vok_WorldServices *world,Vok_FSCap cap,const char *name,uint32_t length,Vok_File *out){
    int32_t error=world_owner(world);if(error)return error;
    return vok_fs_stage(world->services->resources,cap,world->epoch,name,length,out);
}
