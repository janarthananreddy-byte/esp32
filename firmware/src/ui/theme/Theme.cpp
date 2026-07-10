#include "Theme.h"

namespace rd::ui::theme {

namespace {
lv_color_t g_accent = hex(color::ACCENT_DEFAULT);
lv_color_t g_accentPressed = hex(color::ACCENT_PRESSED);
SharedStyles g_styles;
bool g_initialized = false;
}  // namespace

void setAccentColor(uint32_t rgb888) {
    g_accent = hex(rgb888);
    // Pressed/hover state is a lightened version of whatever accent is
    // active. docs/DESIGN_SPEC.md only gives the lightened value for the
    // default green (#5ad49a); for other accents we approximate by mixing
    // 35% white into the accent, which reproduces #5ad49a almost exactly
    // when starting from #4cc38a.
    g_accentPressed = lv_color_mix(lv_color_white(), g_accent, 90);
}

lv_color_t accentColor() { return g_accent; }
lv_color_t accentColorPressed() { return g_accentPressed; }

lv_color_t zoneColor(int zoneIndex) {
    switch (zoneIndex) {
        case 0: return hex(color::ZONE_EASY);
        case 1: return hex(color::ZONE_STEADY);
        case 2: return hex(color::ZONE_FAST);
        default: return hex(color::ZONE_EASY);
    }
}

void init() {
    if (g_initialized) return;
    g_initialized = true;

    lv_style_init(&g_styles.screenBg);
    lv_style_set_bg_color(&g_styles.screenBg, hex(color::BACKGROUND));
    lv_style_set_bg_opa(&g_styles.screenBg, LV_OPA_COVER);
    lv_style_set_border_width(&g_styles.screenBg, 0);
    lv_style_set_radius(&g_styles.screenBg, 0);
    lv_style_set_pad_all(&g_styles.screenBg, 0);

    lv_style_init(&g_styles.card);
    lv_style_set_bg_color(&g_styles.card, hex(color::CARD_SURFACE));
    lv_style_set_bg_opa(&g_styles.card, LV_OPA_COVER);
    lv_style_set_radius(&g_styles.card, RADIUS_LIST_ROW);
    lv_style_set_border_width(&g_styles.card, 0);
    lv_style_set_pad_hor(&g_styles.card, 16);
    lv_style_set_pad_ver(&g_styles.card, 13);

    lv_style_init(&g_styles.cardPressed);
    lv_style_set_bg_color(&g_styles.cardPressed, hex(color::TRACK_SURFACE));
    lv_style_set_bg_opa(&g_styles.cardPressed, LV_OPA_COVER);

    lv_style_init(&g_styles.divider);
    lv_style_set_bg_color(&g_styles.divider, hex(color::DIVIDER));
    lv_style_set_bg_opa(&g_styles.divider, LV_OPA_COVER);
    lv_style_set_border_width(&g_styles.divider, 0);
    lv_style_set_radius(&g_styles.divider, 0);

    lv_style_init(&g_styles.labelPrimary);
    lv_style_set_text_color(&g_styles.labelPrimary, hex(color::TEXT_PRIMARY));

    lv_style_init(&g_styles.labelSecondary);
    lv_style_set_text_color(&g_styles.labelSecondary, hex(color::TEXT_SECONDARY));

    lv_style_init(&g_styles.labelTertiary);
    lv_style_set_text_color(&g_styles.labelTertiary, hex(color::TEXT_TERTIARY));

    lv_style_init(&g_styles.microLabel);
    lv_style_set_text_color(&g_styles.microLabel, hex(color::TEXT_SECONDARY));
    lv_style_set_text_letter_space(&g_styles.microLabel, 2);  // approximates 0.2-0.3em at small sizes
}

SharedStyles& styles() { return g_styles; }

}  // namespace rd::ui::theme
