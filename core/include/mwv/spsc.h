#ifndef MWV_SPSC_H
#define MWV_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MWV_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mwv_atomic_u32_t;
#define MWV_ATOM_INIT(v)     (v)
#define MWV_ATOM_LOAD(a)     (*(a))
#define MWV_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mwv_atomic_u32_t;
#define MWV_ATOM_INIT(v)     (v)
#define MWV_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MWV_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MWV_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mwv_msg_t;

typedef struct {
    mwv_msg_t        buf[MWV_SPSC_CAP];
    mwv_atomic_u32_t head;
    mwv_atomic_u32_t tail;
} mwv_spsc_t;

static inline void mwv_spsc_init(mwv_spsc_t *q)
{
    MWV_ATOM_STORE(&q->head, 0u);
    MWV_ATOM_STORE(&q->tail, 0u);
}

static inline bool mwv_spsc_push(mwv_spsc_t *q, const mwv_msg_t *msg)
{
    uint32_t h = MWV_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MWV_SPSC_CAP - 1u);
    if (next == MWV_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MWV_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mwv_spsc_pop(mwv_spsc_t *q, mwv_msg_t *out)
{
    uint32_t t = MWV_ATOM_LOAD(&q->tail);
    if (t == MWV_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MWV_ATOM_STORE(&q->tail, (t + 1u) & (MWV_SPSC_CAP - 1u));
    return true;
}

#endif /* MWV_SPSC_H */
