#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_usb.h>
#include <furi_hal_usb_hid.h>
#include <extra_profiles/hid_profile.h>
#include <bt/bt_service/bt.h>
#include <gui/gui.h>
#include <gui/view_port.h>
#include <input/input.h>
#include <stdio.h>
#include <string.h>

typedef enum { TransportNone, TransportUsb, TransportBle } Transport;
typedef enum { PageMenu, PageShortcuts, PageArrows, PageMouse } Page;

typedef struct {
    const char* name;
    uint16_t key;
} Shortcut;

static const Shortcut shortcuts[] = {
    {"Alt + Tab", KEY_MOD_LEFT_ALT | HID_KEYBOARD_TAB},
    {"Ctrl + C", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_C},
    {"Ctrl + V", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_V},
    {"Ctrl + X", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_X},
    {"Ctrl + Z", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_Z},
    {"Ctrl + A", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_A},
    {"Ctrl + S", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_S},
    {"Ctrl + F", KEY_MOD_LEFT_CTRL | HID_KEYBOARD_F},
    {"Win + R", KEY_MOD_LEFT_GUI | HID_KEYBOARD_R},
    {"Enter", HID_KEYBOARD_RETURN},
    {"Escape", HID_KEYBOARD_ESCAPE},
    {"Space", HID_KEYBOARD_SPACE},
};
#define SHORTCUT_COUNT (sizeof(shortcuts) / sizeof(shortcuts[0]))
#define MENU_COUNT 6
static const char* const menu_items[MENU_COUNT] = {
    "Connect USB HID", "Connect Bluetooth", "Shortcuts", "Arrow-key mode", "Mouse mode", "Disconnect / Exit"
};

typedef struct {
    Gui* gui;
    ViewPort* viewport;
    FuriMessageQueue* queue;
    Transport transport;
    Page page;
    uint8_t selected;
    uint8_t mouse_speed;
    bool running;
    volatile bool ble_connected;
    Bt* bt;
    FuriHalBleProfileBase* ble_profile;
    FuriHalUsbInterface* previous_usb;
} SmartHid;

static bool hid_connected(SmartHid* app) {
    if(app->transport == TransportUsb) return furi_hal_hid_is_connected();
    if(app->transport == TransportBle) return app->ble_connected;
    return false;
}

static void key_press(SmartHid* app, uint16_t key) {
    if(app->transport == TransportUsb) {
        furi_hal_hid_kb_press(key);
    } else if(app->transport == TransportBle && app->ble_profile) {
        ble_profile_hid_kb_press(app->ble_profile, key);
    }
}

static void key_release(SmartHid* app, uint16_t key) {
    if(app->transport == TransportUsb) {
        furi_hal_hid_kb_release(key);
    } else if(app->transport == TransportBle && app->ble_profile) {
        ble_profile_hid_kb_release(app->ble_profile, key);
    }
}

static void key_tap(SmartHid* app, uint16_t key) {
    if(!hid_connected(app)) return;
    key_press(app, key);
    furi_delay_ms(35);
    key_release(app, key);
}

static void mouse_move(SmartHid* app, int8_t dx, int8_t dy) {
    if(!hid_connected(app)) return;
    dx = (int8_t)(dx * app->mouse_speed);
    dy = (int8_t)(dy * app->mouse_speed);
    if(app->transport == TransportUsb) {
        furi_hal_hid_mouse_move(dx, dy);
    } else if(app->ble_profile) {
        ble_profile_hid_mouse_move(app->ble_profile, dx, dy);
    }
}

static void mouse_click(SmartHid* app, uint8_t button) {
    if(!hid_connected(app)) return;
    if(app->transport == TransportUsb) {
        furi_hal_hid_mouse_press(button);
        furi_delay_ms(30);
        furi_hal_hid_mouse_release(button);
    } else if(app->ble_profile) {
        ble_profile_hid_mouse_press(app->ble_profile, button);
        furi_delay_ms(30);
        ble_profile_hid_mouse_release(app->ble_profile, button);
    }
}

static void ble_status_changed(BtStatus status, void* context) {
    SmartHid* app = context;
    app->ble_connected = (status == BtStatusConnected);
    if(app->viewport) view_port_update(app->viewport);
}

static void disconnect_hid(SmartHid* app) {
    if(app->transport == TransportUsb) {
        furi_hal_hid_kb_release_all();
        furi_hal_hid_mouse_release(HID_MOUSE_BTN_LEFT);
        furi_hal_hid_mouse_release(HID_MOUSE_BTN_RIGHT);
        if(app->previous_usb) furi_hal_usb_set_config(app->previous_usb, NULL);
        app->previous_usb = NULL;
    } else if(app->transport == TransportBle && app->bt) {
        bt_set_status_changed_callback(app->bt, NULL, NULL);
        if(app->ble_profile) {
            ble_profile_hid_kb_release_all(app->ble_profile);
            ble_profile_hid_mouse_release_all(app->ble_profile);
        }
        bt_disconnect(app->bt);
        furi_delay_ms(200);
        bt_keys_storage_set_default_path(app->bt);
        bt_profile_restore_default(app->bt);
        furi_record_close(RECORD_BT);
        app->bt = NULL;
        app->ble_profile = NULL;
    }
    app->transport = TransportNone;
    app->ble_connected = false;
}

static bool connect_usb(SmartHid* app) {
    disconnect_hid(app);
    app->previous_usb = furi_hal_usb_get_config();
    furi_hal_usb_unlock();
    if(!furi_hal_usb_set_config(&usb_hid, NULL)) {
        app->previous_usb = NULL;
        return false;
    }
    app->transport = TransportUsb;
    return true;
}

static bool connect_ble(SmartHid* app) {
    disconnect_hid(app);
    app->bt = furi_record_open(RECORD_BT);
    bt_disconnect(app->bt);
    furi_delay_ms(200);
    bt_keys_storage_set_storage_path(app->bt, APP_DATA_PATH("smart_hid.keys"));
    app->ble_profile = bt_profile_start(app->bt, ble_profile_hid, NULL);
    if(!app->ble_profile) {
        bt_keys_storage_set_default_path(app->bt);
        furi_record_close(RECORD_BT);
        app->bt = NULL;
        return false;
    }
    app->transport = TransportBle;
    app->ble_connected = false;
    bt_set_status_changed_callback(app->bt, ble_status_changed, app);
    furi_hal_bt_start_advertising();
    return true;
}

static void draw_callback(Canvas* canvas, void* context) {
    SmartHid* app = context;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "SMART HID");
    canvas_set_font(canvas, FontSecondary);
    const char* link = app->transport == TransportUsb ? "USB" :
                       app->transport == TransportBle ? "Bluetooth" : "Not connected";
    const char* state = app->transport == TransportNone ? "" : (hid_connected(app) ? "Connected" : "Waiting...");
    char line[32];
    snprintf(line, sizeof(line), "%s %s", link, state);
    canvas_draw_str(canvas, 2, 21, line);

    if(app->page == PageMenu) {
        for(uint8_t i = 0; i < MENU_COUNT; i++) {
            uint8_t y = (uint8_t)(35 + i * 14);
            if(i == app->selected) canvas_draw_box(canvas, 1, y - 10, 126, 12);
            canvas_set_color(canvas, i == app->selected ? ColorWhite : ColorBlack);
            canvas_draw_str(canvas, 4, y, menu_items[i]);
            canvas_set_color(canvas, ColorBlack);
        }
    } else if(app->page == PageShortcuts) {
        uint8_t first = app->selected > 4 ? app->selected - 4 : 0;
        for(uint8_t row = 0; row < 5 && first + row < SHORTCUT_COUNT; row++) {
            uint8_t i = first + row;
            uint8_t y = (uint8_t)(37 + row * 15);
            if(i == app->selected) canvas_draw_box(canvas, 1, y - 10, 126, 12);
            canvas_set_color(canvas, i == app->selected ? ColorWhite : ColorBlack);
            canvas_draw_str(canvas, 5, y, shortcuts[i].name);
            canvas_set_color(canvas, ColorBlack);
        }
        canvas_draw_str(canvas, 2, 125, "OK: send  BACK: menu");
    } else if(app->page == PageArrows) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 16, 55, "ARROW KEYS");
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 5, 78, "D-pad sends arrows");
        canvas_draw_str(canvas, 5, 91, "OK sends Enter");
        canvas_draw_str(canvas, 5, 125, "BACK: Esc / hold: menu");
    } else if(app->page == PageMouse) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str(canvas, 30, 55, "MOUSE");
        canvas_set_font(canvas, FontSecondary);
        snprintf(line, sizeof(line), "Speed: %u", app->mouse_speed);
        canvas_draw_str(canvas, 5, 76, line);
        canvas_draw_str(canvas, 5, 90, "D-pad move / OK click");
        canvas_draw_str(canvas, 5, 125, "BACK: right / hold: menu");
    }
    if(app->transport == TransportNone) canvas_draw_str(canvas, 2, 125, "Connect USB or Bluetooth");
}

static void input_callback(InputEvent* event, void* context) {
    SmartHid* app = context;
    furi_message_queue_put(app->queue, event, 0);
}

static void handle_input(SmartHid* app, InputEvent* event) {
    if(event->type == InputTypePress || event->type == InputTypeRepeat) {
        if(app->page == PageArrows && hid_connected(app)) {
            if(event->key == InputKeyUp) key_tap(app, HID_KEYBOARD_UP);
            else if(event->key == InputKeyDown) key_tap(app, HID_KEYBOARD_DOWN);
            else if(event->key == InputKeyLeft) key_tap(app, HID_KEYBOARD_LEFT);
            else if(event->key == InputKeyRight) key_tap(app, HID_KEYBOARD_RIGHT);
        } else if(app->page == PageMouse && hid_connected(app)) {
            if(event->key == InputKeyUp) mouse_move(app, 0, -2);
            else if(event->key == InputKeyDown) mouse_move(app, 0, 2);
            else if(event->key == InputKeyLeft) mouse_move(app, -2, 0);
            else if(event->key == InputKeyRight) mouse_move(app, 2, 0);
        }
        return;
    }
    if(event->type != InputTypeShort && event->type != InputTypeLong) return;

    if(event->key == InputKeyBack) {
        if(event->type == InputTypeLong) {
            app->page = PageMenu;
            app->selected = 0;
        } else if(app->page == PageArrows) {
            key_tap(app, HID_KEYBOARD_ESCAPE);
        } else if(app->page == PageMouse) {
            mouse_click(app, HID_MOUSE_BTN_RIGHT);
        } else {
            app->page = PageMenu;
            app->selected = 0;
        }
    } else if(app->page == PageMenu) {
        if(event->key == InputKeyUp && app->selected > 0) app->selected--;
        else if(event->key == InputKeyDown && app->selected + 1 < MENU_COUNT) app->selected++;
        else if(event->key == InputKeyOk) {
            switch(app->selected) {
            case 0: connect_usb(app); break;
            case 1: connect_ble(app); break;
            case 2: app->page = PageShortcuts; app->selected = 0; break;
            case 3: app->page = PageArrows; break;
            case 4: app->page = PageMouse; break;
            case 5:
                disconnect_hid(app);
                app->running = false;
                break;
            }
        }
    } else if(app->page == PageShortcuts) {
        if(event->key == InputKeyUp && app->selected > 0) app->selected--;
        else if(event->key == InputKeyDown && app->selected + 1 < SHORTCUT_COUNT) app->selected++;
        else if(event->key == InputKeyOk) key_tap(app, shortcuts[app->selected].key);
    } else if(app->page == PageArrows && event->key == InputKeyOk) {
        key_tap(app, HID_KEYBOARD_RETURN);
    } else if(app->page == PageMouse && event->key == InputKeyOk) {
        mouse_click(app, HID_MOUSE_BTN_LEFT);
    }
    view_port_update(app->viewport);
}

int32_t smart_hid_app(void* p) {
    UNUSED(p);
    SmartHid* app = malloc(sizeof(SmartHid));
    memset(app, 0, sizeof(SmartHid));
    app->page = PageMenu;
    app->mouse_speed = 4;
    app->running = true;
    app->queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    app->gui = furi_record_open(RECORD_GUI);
    app->viewport = view_port_alloc();
    view_port_draw_callback_set(app->viewport, draw_callback, app);
    view_port_input_callback_set(app->viewport, input_callback, app);
    gui_add_view_port(app->gui, app->viewport, GuiLayerFullscreen);

    InputEvent event;
    while(app->running) {
        if(furi_message_queue_get(app->queue, &event, FuriWaitForever) == FuriStatusOk) {
            handle_input(app, &event);
            view_port_update(app->viewport);
        }
    }

    disconnect_hid(app);
    gui_remove_view_port(app->gui, app->viewport);
    view_port_free(app->viewport);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(app->queue);
    free(app);
    return 0;
}
