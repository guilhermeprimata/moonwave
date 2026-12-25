#ifndef MWV_STORAGE_H
#define MWV_STORAGE_H

#include "mwv/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mwv_storage_io_t;

typedef enum {
    MWV_STORE_OK = 0,
    MWV_STORE_ERR_IO,
    MWV_STORE_ERR_CRC,
    MWV_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MWV_STORE_ERR_SIZE
} mwv_storage_result_t;

uint32_t mwv_crc32(const void *data, size_t len);

bool                 mwv_storage_load(const mwv_storage_io_t *io, mwv_project_t *out_proj, uint32_t *out_seq_gen);
mwv_storage_result_t mwv_storage_save_ex(const mwv_storage_io_t *io, const mwv_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mwv_sysex_encode(const mwv_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mwv_sysex_decode(const uint8_t *src, size_t src_len, mwv_project_t *out_proj);

#endif /* MWV_STORAGE_H */
