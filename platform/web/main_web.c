/* MOONWAVE Emscripten WebAssembly Bridge for Browser Simulator */
#include "mwv/engine.h"
#include "mwv/ui.h"
#include <stdint.h>
#include <string.h>

static mwv_engine_t g_eng;
static mwv_ui_t     g_ui;
static uint16_t     g_fb565[MWV_UI_W * MWV_UI_H];
static uint8_t      g_fb_rgba[MWV_UI_W * MWV_UI_H * 4u];

void mwv_web_init(uint32_t sample_rate)
{
    mwv_engine_init(&g_eng, sample_rate ? sample_rate : 44100u);
    mwv_ui_init(&g_ui, g_fb565);
    mwv_ui_render(&g_ui, &g_eng);
}

void mwv_web_process(float *out_lr, uint32_t frames)
{
    mwv_engine_process(&g_eng, out_lr, frames);
}

void mwv_web_service(uint32_t dt_ms)
{
    mwv_ui_service(&g_ui, &g_eng, dt_ms);
}

void mwv_web_render(void)
{
    mwv_ui_render(&g_ui, &g_eng);
    if (g_ui.gfx.dirty) {
        for (uint32_t i = 0u; i < MWV_UI_W * MWV_UI_H; ++i) {
            uint16_t c = g_fb565[i];
            uint8_t r = (uint8_t)(((c >> 11) & 0x1Fu) * 255u / 31u);
            uint8_t g = (uint8_t)(((c >> 5)  & 0x3Fu) * 255u / 63u);
            uint8_t b = (uint8_t)(( c        & 0x1Fu) * 255u / 31u);
            g_fb_rgba[i * 4u + 0u] = r;
            g_fb_rgba[i * 4u + 1u] = g;
            g_fb_rgba[i * 4u + 2u] = b;
            g_fb_rgba[i * 4u + 3u] = 255u;
        }
        mwv_gfx_clear_dirty(&g_ui.gfx);
    }
}

uint8_t *mwv_web_fb_rgba(void) { return g_fb_rgba; }
void mwv_web_button(uint32_t btn, uint32_t pressed) { mwv_ui_on_button(&g_ui, &g_eng, (uint16_t)btn, pressed != 0u); }
void mwv_web_key(uint32_t key, uint32_t pressed) { mwv_ui_on_key(&g_ui, &g_eng, (uint16_t)key, pressed != 0u); }
void mwv_web_encoder(uint32_t enc, int32_t delta) { mwv_ui_on_encoder(&g_ui, &g_eng, (uint16_t)enc, (int16_t)delta); }
uint32_t mwv_web_btn_led(uint32_t btn) { return mwv_ui_btn_led(&g_ui, &g_eng, (uint16_t)btn); }
uint32_t mwv_web_key_led(uint32_t key) { return mwv_ui_key_led(&g_ui, &g_eng, (uint16_t)key); }

int main(void) { return 0; }
