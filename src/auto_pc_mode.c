/*
 * After CONFIG_ZMK_AUTO_PC_MODE_TIMEOUT_MIN minutes with no key presses, do what
 * the pc_mode macro does: BT profile 0, output USB, base PC layer.
 * Does nothing if the keyboard is already in PC mode (so toggled gaming layers survive).
 *
 * The left half never deep-sleeps while it has USB power, so the timer keeps running.
 */
#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>

#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define IDLE_TIMEOUT K_MINUTES(CONFIG_ZMK_AUTO_PC_MODE_TIMEOUT_MIN)

static void auto_pc_mode_cb(struct k_work *work) {
    zmk_keymap_layer_id_t mac_layer = zmk_keymap_layer_index_to_id(CONFIG_ZMK_AUTO_PC_MODE_MAC_LAYER);
    bool in_mac_mode = zmk_keymap_layer_active(mac_layer) ||
                       zmk_ble_active_profile_index() != CONFIG_ZMK_AUTO_PC_MODE_PROFILE;

    if (!in_mac_mode) {
        return;
    }

    LOG_INF("Idle for %d min, switching to PC mode", CONFIG_ZMK_AUTO_PC_MODE_TIMEOUT_MIN);
    zmk_ble_prof_select(CONFIG_ZMK_AUTO_PC_MODE_PROFILE);
    zmk_endpoints_select_transport(ZMK_TRANSPORT_USB);
    zmk_keymap_layer_to(zmk_keymap_layer_index_to_id(CONFIG_ZMK_AUTO_PC_MODE_LAYER));
}

static K_WORK_DELAYABLE_DEFINE(auto_pc_mode_work, auto_pc_mode_cb);

static int auto_pc_mode_listener(const zmk_event_t *eh) {
    k_work_reschedule(&auto_pc_mode_work, IDLE_TIMEOUT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(auto_pc_mode, auto_pc_mode_listener);
ZMK_SUBSCRIPTION(auto_pc_mode, zmk_position_state_changed);
ZMK_SUBSCRIPTION(auto_pc_mode, zmk_sensor_event);

static int auto_pc_mode_init(void) {
    k_work_schedule(&auto_pc_mode_work, IDLE_TIMEOUT);
    return 0;
}

SYS_INIT(auto_pc_mode_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
