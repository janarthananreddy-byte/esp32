#include "NotificationToast.h"

#include <cstdio>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"

namespace rd::ui::screens::notificationtoast {

namespace {
const char* typeLabel(rd::ble::codec::NotificationType t) {
    using rd::ble::codec::NotificationType;
    switch (t) {
        case NotificationType::Call: return "CALL";
        case NotificationType::Sms: return "SMS";
        case NotificationType::WhatsApp: return "WHATSAPP";
        case NotificationType::Telegram: return "TELEGRAM";
        case NotificationType::Signal: return "SIGNAL";
        case NotificationType::Messenger: return "MESSENGER";
        case NotificationType::Email: return "EMAIL";
        default: return "NOTIFICATION";
    }
}

void hideTimerCb(lv_timer_t* timer) {
    auto* toast = static_cast<lv_obj_t*>(lv_timer_get_user_data(timer));
    lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);
    lv_timer_delete(timer);
}
}  // namespace

Handles create() {
    Handles h;
    h.toast = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(h.toast);
    lv_obj_add_style(h.toast, &rd::ui::theme::styles().card, LV_STATE_DEFAULT);
    lv_obj_set_size(h.toast, 320, LV_SIZE_CONTENT);
    lv_obj_align(h.toast, LV_ALIGN_BOTTOM_MID, 0, -90);
    lv_obj_clear_flag(h.toast, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.toast, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(h.toast, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(h.toast, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(h.toast, LV_OBJ_FLAG_HIDDEN);

    h.titleLabel = lv_label_create(h.toast);
    lv_obj_set_style_text_font(h.titleLabel, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.titleLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY), LV_STATE_DEFAULT);

    h.bodyLabel = lv_label_create(h.toast);
    lv_label_set_long_mode(h.bodyLabel, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_width(h.bodyLabel, 280);
    lv_obj_set_style_text_font(h.bodyLabel, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.bodyLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);

    return h;
}

void show(const Handles& h, const rd::ble::codec::NotificationPayload& payload, uint32_t durationMs) {
    char titleBuf[80];
    std::snprintf(titleBuf, sizeof(titleBuf), "%s · %s", typeLabel(payload.type), payload.title.c_str());
    lv_label_set_text(h.titleLabel, titleBuf);
    lv_label_set_text(h.bodyLabel, payload.body.c_str());

    lv_obj_clear_flag(h.toast, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(h.toast);

    lv_timer_t* timer = lv_timer_create(hideTimerCb, durationMs, h.toast);
    lv_timer_set_repeat_count(timer, 1);
}

}  // namespace rd::ui::screens::notificationtoast
