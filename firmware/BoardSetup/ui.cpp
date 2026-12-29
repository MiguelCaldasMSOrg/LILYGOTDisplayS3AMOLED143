#include "ui.h"

#include <lvgl.h>

#include <algorithm>

namespace ui {
  static constexpr uint32_t colorCard = 0x1c2230;
  static constexpr uint32_t colorKey = 0x2a3244;
  static constexpr uint32_t colorAccent = 0x2563eb;
  static constexpr uint32_t colorText = 0xffffff;
  static constexpr uint32_t colorMuted = 0x9aa4b2;
  static constexpr uint32_t colorSuccess = 0x22c55e;
  static constexpr uint32_t colorError = 0xf87171;
  static constexpr uint32_t colorWarning = 0xfbbf24;
  static constexpr size_t passwordLimit = 63;
  static constexpr size_t visibleCharacters = 17;
  static constexpr int modeCount = 3;
  static constexpr int pageButtonCount = 4;

  static const char *const bullet = "\xE2\x80\xA2";
  static const char *const keyGroups[modeCount][9] = {
    {"abc", "def", "ghi", "jkl", "mno", "pqr", "stu", "vwx", "yz"},
    {"1", "2", "3", "4", "5", "6", "7", "8", "9"},
    {".,?!", "@#$%", "&*-_", "+=/\\", ":;'\"", "()<>", "[]{}", "^~`|", ""},
  };
  static const char *const modeNames[modeCount] = {"abc", "123", "#+="};

  static Handler *handler = nullptr;
  static std::string entry;
  static bool revealed = false;
  static std::string joiningSsid;
  static lv_obj_t *passwordLabel = nullptr;
  static lv_obj_t *passwordStatus = nullptr;
  static lv_obj_t *eyeLabel = nullptr;
  static lv_obj_t *modePanels[modeCount] = {};
  static lv_obj_t *picker = nullptr;
  static lv_obj_t *stepLabel = nullptr;
  static lv_obj_t *addressLabel = nullptr;
  static lv_obj_t *signalLabel = nullptr;
  static lv_obj_t *pageTitle = nullptr;
  static lv_obj_t *pageBody = nullptr;
  static lv_obj_t *touchMarker = nullptr;
  static lv_obj_t *pageButtons[pageButtonCount] = {};

  static lv_obj_t *label(lv_obj_t *parent, const std::string &text, const lv_font_t *font, uint32_t color, int x, int y, int width) {
    lv_obj_t *object = lv_label_create(parent);
    lv_obj_set_style_text_font(object, font, 0);
    lv_obj_set_style_text_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(object, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_width(object, width);
    lv_label_set_text(object, text.c_str());
    return object;
  }

  // A label kept to one line, ending in dots when the text does not fit.
  static lv_obj_t *singleLine(lv_obj_t *parent, const std::string &text, const lv_font_t *font, uint32_t color, int x, int y, int width) {
    lv_obj_t *object = label(parent, text, font, color, x, y, width);
    lv_obj_set_height(object, lv_font_get_line_height(font));
    lv_label_set_long_mode(object, LV_LABEL_LONG_MODE_DOTS);
    return object;
  }

  static lv_obj_t *box(lv_obj_t *parent, int x, int y, int width, int height, uint32_t color, int radius) {
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, width, height);
    lv_obj_set_style_radius(object, radius, 0);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_CLICKABLE);
    return object;
  }

  static lv_obj_t *button(lv_obj_t *parent, const std::string &text, int x, int y, int width, int height, uint32_t color, lv_event_cb_t callback, intptr_t data = 0, const lv_font_t *font = &lv_font_montserrat_20) {
    lv_obj_t *object = lv_button_create(parent);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, width, height);
    lv_obj_set_style_radius(object, 14, 0);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_shadow_width(object, 0, 0);
    lv_obj_set_style_pad_all(object, 0, 0);
    lv_obj_t *caption = lv_label_create(object);
    lv_obj_set_style_text_font(caption, font, 0);
    lv_obj_set_style_text_color(caption, lv_color_hex(colorText), 0);
    lv_label_set_text(caption, text.c_str());
    lv_obj_center(caption);
    if (callback != nullptr) {
      lv_obj_add_event_cb(object, callback, LV_EVENT_CLICKED, reinterpret_cast<void *>(data));
    }
    return object;
  }

  // Buttons near the rim also take taps just outside them.
  static void edgeButton(lv_obj_t *object, int margin) {
    lv_obj_set_ext_click_area(object, margin);
  }

  static void forgetWidgets() {
    passwordLabel = nullptr;
    passwordStatus = nullptr;
    eyeLabel = nullptr;
    picker = nullptr;
    stepLabel = nullptr;
    addressLabel = nullptr;
    signalLabel = nullptr;
    pageTitle = nullptr;
    pageBody = nullptr;
    touchMarker = nullptr;
    for (lv_obj_t *&panel: modePanels) {
      panel = nullptr;
    }
    for (lv_obj_t *&item: pageButtons) {
      item = nullptr;
    }
  }

  static lv_obj_t *newScreen() {
    forgetWidgets();
    lv_obj_t *screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    return screen;
  }

  // The previous screen is deleted later because this may run inside one of its event callbacks.
  static void load(lv_obj_t *screen) {
    lv_obj_t *previous = lv_screen_active();
    lv_screen_load(screen);
    if (previous != nullptr) {
      lv_obj_delete_async(previous);
    }
  }

  static void lockIcon(lv_obj_t *parent, int x, int y, uint32_t color) {
    lv_obj_t *shackle = box(parent, x + 3, y, 14, 18, colorCard, 7);
    lv_obj_set_style_bg_opa(shackle, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(shackle, 3, 0);
    lv_obj_set_style_border_color(shackle, lv_color_hex(color), 0);
    box(parent, x, y + 10, 20, 15, color, 3);
  }

  static void signalIcon(lv_obj_t *parent, int x, int y, int bars) {
    for (int index = 0; index < 4; index++) {
      int height = 8 + index * 6;
      box(parent, x + index * 9, y + 26 - height, 6, height, index < bars ? colorText : 0x475067, 2);
    }
  }

  static void onScanClicked(lv_event_t *event) {
    handler->onScan();
  }

  static void onDeviceClicked(lv_event_t *event) {
    handler->onDevice();
  }

  static void onNetworkClicked(lv_event_t *event) {
    handler->onSelectNetwork(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
  }

  static void onCancelClicked(lv_event_t *event) {
    handler->onCancel();
  }

  static void onRetryClicked(lv_event_t *event) {
    handler->onRetry();
  }

  static void onForgetClicked(lv_event_t *event) {
    handler->onForget();
  }

  static void onNetworksClicked(lv_event_t *event) {
    handler->onNetworks();
  }

  static void onMenuClicked(lv_event_t *event) {
    handler->onMenu(static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
  }

  static void onPageButtonClicked(lv_event_t *event) {
    handler->onPageButton(static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
  }

  static void onBackClicked(lv_event_t *event) {
    handler->onBack();
  }

  void begin(Handler &target) {
    handler = &target;
  }

  void showScanning() {
    lv_obj_t *screen = newScreen();
    lv_obj_t *spinner = lv_spinner_create(screen);
    lv_obj_set_size(spinner, 456, 456);
    lv_obj_center(spinner);
    lv_spinner_set_anim_params(spinner, 1200, 90);
    lv_obj_remove_flag(spinner, LV_OBJ_FLAG_CLICKABLE);
    label(screen, LV_SYMBOL_WIFI, &lv_font_montserrat_48, colorText, 133, 130, 200);
    label(screen, "Looking for networks", &lv_font_montserrat_24, colorText, 63, 210, 340);
    button(screen, LV_SYMBOL_SETTINGS " Device", 163, 330, 140, 56, colorKey, onDeviceClicked);
    load(screen);
  }

  void showNetworks(const std::vector<wifiLogic::Network> &networks, const std::string &connectedSsid, const std::string &savedSsid, const std::string &message) {
    lv_obj_t *screen = newScreen();
    label(screen, "Wi-Fi", &lv_font_montserrat_32, colorText, 133, 28, 200);
    std::string summary = !message.empty() ? message : networks.empty() ? "No networks found" : std::to_string(networks.size()) + (networks.size() == 1 ? " network" : " networks");
    singleLine(screen, summary, &lv_font_montserrat_16, message.empty() ? colorMuted : colorWarning, 83, 70, 300);

    // Exactly four rows, snapping while scrolling, so that no row is left half shown.
    lv_obj_t *list = lv_obj_create(screen);
    lv_obj_remove_style_all(list);
    lv_obj_set_pos(list, 53, 98);
    lv_obj_set_size(list, 360, 266);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 6, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scroll_snap_y(list, LV_SCROLL_SNAP_START);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_width(list, 4, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(list, 2, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(list, lv_color_hex(colorMuted), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_right(list, 8, 0);

    for (size_t index = 0; index < networks.size(); index++) {
      const wifiLogic::Network &network = networks[index];
      bool isConnected = network.ssid == connectedSsid;
      bool isSaved = network.ssid == savedSsid;
      lv_obj_t *row = button(list, "", 0, 0, 352, 62, colorCard, onNetworkClicked, static_cast<intptr_t>(index));
      if (network.security != wifiLogic::Security::open) {
        lockIcon(row, 18, 18, network.security == wifiLogic::Security::unsupported ? colorMuted : colorText);
      }
      bool annotated = isConnected || isSaved || network.security == wifiLogic::Security::unsupported;
      lv_obj_t *name = singleLine(row, network.ssid, &lv_font_montserrat_24, network.security == wifiLogic::Security::unsupported ? colorMuted : colorText, 52, annotated ? 6 : 17, 238);
      lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_LEFT, 0);
      if (annotated) {
        const char *note = isConnected ? "Connected" : network.security == wifiLogic::Security::unsupported ? "Not supported" : "Saved";
        lv_obj_t *detail = singleLine(row, note, &lv_font_montserrat_16, isConnected ? colorSuccess : colorMuted, 52, 37, 238);
        lv_obj_set_style_text_align(detail, LV_TEXT_ALIGN_LEFT, 0);
      }
      signalIcon(row, 302, 18, wifiLogic::signalBars(network.rssi));
    }

    edgeButton(button(screen, LV_SYMBOL_REFRESH " Scan", 109, 378, 112, 52, colorAccent, onScanClicked), 12);
    edgeButton(button(screen, LV_SYMBOL_SETTINGS " Device", 245, 378, 112, 52, colorKey, onDeviceClicked), 12);
    load(screen);
  }

  static void refreshPassword(const std::string &message = "") {
    if (passwordLabel == nullptr) {
      return;
    }
    std::string shown;
    if (entry.empty()) {
      shown = "Password";
    } else {
      size_t skipped = entry.size() > visibleCharacters ? entry.size() - visibleCharacters : 0;
      if (skipped > 0) {
        shown = "..";
      }
      for (size_t index = skipped; index < entry.size(); index++) {
        shown += revealed ? std::string(1, entry[index]) : std::string(bullet);
      }
    }
    lv_label_set_text(passwordLabel, shown.c_str());
    lv_obj_set_style_text_color(passwordLabel, lv_color_hex(entry.empty() ? colorMuted : colorText), 0);
    lv_label_set_text(eyeLabel, revealed ? LV_SYMBOL_EYE_OPEN : LV_SYMBOL_EYE_CLOSE);
    if (message.empty()) {
      std::string progress = entry.size() < 8 ? std::to_string(entry.size()) + " of at least 8" : std::to_string(entry.size()) + " characters";
      lv_label_set_text(passwordStatus, progress.c_str());
      lv_obj_set_style_text_color(passwordStatus, lv_color_hex(colorMuted), 0);
    } else {
      lv_label_set_text(passwordStatus, message.c_str());
      lv_obj_set_style_text_color(passwordStatus, lv_color_hex(colorWarning), 0);
    }
  }

  static void append(char character) {
    if (entry.size() < passwordLimit) {
      entry += character;
      refreshPassword();
    } else {
      refreshPassword("63 characters at most");
    }
  }

  static void closePicker() {
    if (picker != nullptr) {
      lv_obj_delete_async(picker);
      picker = nullptr;
    }
  }

  static void onPickerKey(lv_event_t *event) {
    append(static_cast<char>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
    closePicker();
  }

  static void onPickerClose(lv_event_t *event) {
    closePicker();
  }

  // Large keys for the characters of one group, so that each needs only a rough tap.
  static void openPicker(const std::string &group, bool letters) {
    closePicker();
    picker = box(lv_screen_active(), 0, 0, 466, 466, 0x000000, 0);
    lv_obj_add_flag(picker, LV_OBJ_FLAG_CLICKABLE);
    label(picker, "Choose a character", &lv_font_montserrat_20, colorMuted, 83, 80, 300);
    if (letters) {
      int count = static_cast<int>(group.size());
      int left = 233 - (count * 100 + (count - 1) * 12) / 2;
      for (int index = 0; index < count; index++) {
        char lower = group[index];
        char upper = static_cast<char>(lower - 'a' + 'A');
        button(picker, std::string(1, lower), left + index * 112, 130, 100, 90, colorKey, onPickerKey, lower, &lv_font_montserrat_32);
        button(picker, std::string(1, upper), left + index * 112, 232, 100, 90, colorKey, onPickerKey, upper, &lv_font_montserrat_32);
      }
    } else {
      for (size_t index = 0; index < group.size(); index++) {
        int x = 77 + static_cast<int>(index % 2) * 162;
        int y = 130 + static_cast<int>(index / 2) * 102;
        button(picker, std::string(1, group[index]), x, y, 150, 90, colorKey, onPickerKey, group[index], &lv_font_montserrat_32);
      }
    }
    edgeButton(button(picker, LV_SYMBOL_CLOSE, 173, 344, 120, 56, colorCard, onPickerClose), 12);
  }

  static void onGroupKey(lv_event_t *event) {
    int code = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
    int mode = code / 16;
    std::string group = keyGroups[mode][code % 16];
    if (group.size() == 1) {
      append(group[0]);
    } else {
      openPicker(group, mode == 0);
    }
  }

  static void showMode(int mode) {
    for (int index = 0; index < modeCount; index++) {
      if (index == mode) {
        lv_obj_remove_flag(modePanels[index], LV_OBJ_FLAG_HIDDEN);
      } else {
        lv_obj_add_flag(modePanels[index], LV_OBJ_FLAG_HIDDEN);
      }
    }
  }

  static void onModeClicked(lv_event_t *event) {
    showMode(static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
  }

  static void onSpaceClicked(lv_event_t *event) {
    append(static_cast<char>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
  }

  static void erase() {
    if (!entry.empty()) {
      entry.pop_back();
    }
    refreshPassword();
  }

  static void onErase(lv_event_t *event) {
    erase();
  }

  static void onEyeClicked(lv_event_t *event) {
    revealed = !revealed;
    refreshPassword();
  }

  static void onJoinClicked(lv_event_t *event) {
    if (!wifiLogic::isValidPassword(wifiLogic::Security::password, entry)) {
      refreshPassword("Enter at least 8 characters");
      return;
    }
    handler->onJoin(entry);
  }

  static void createKeys(lv_obj_t *screen) {
    for (int mode = 0; mode < modeCount; mode++) {
      lv_obj_t *panel = box(screen, 0, 130, 466, 250, 0x000000, 0);
      lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, 0);
      modePanels[mode] = panel;
      for (int index = 0; index < 9; index++) {
        std::string group = keyGroups[mode][index];
        if (group.empty()) {
          continue;
        }
        button(panel, group, 59 + (index % 3) * 118, (index / 3) * 64, 112, 58, colorKey, onGroupKey, mode * 16 + index, &lv_font_montserrat_24);
      }
      int next = (mode + 1) % modeCount;
      button(panel, modeNames[next], 59, 192, 112, 58, colorCard, onModeClicked, next);
      if (mode == 1) {
        button(panel, "0", 177, 192, 112, 58, colorKey, onSpaceClicked, '0', &lv_font_montserrat_24);
      } else {
        button(panel, "space", 177, 192, 112, 58, colorKey, onSpaceClicked, ' ');
      }
      lv_obj_t *backspace = button(panel, LV_SYMBOL_BACKSPACE, 295, 192, 112, 58, colorCard, nullptr);
      lv_obj_add_event_cb(backspace, onErase, LV_EVENT_SHORT_CLICKED, nullptr);
      lv_obj_add_event_cb(backspace, onErase, LV_EVENT_LONG_PRESSED, nullptr);
      lv_obj_add_event_cb(backspace, onErase, LV_EVENT_LONG_PRESSED_REPEAT, nullptr);
    }
    showMode(0);
  }

  void showPassword(const std::string &ssid, const std::string &password) {
    lv_obj_t *screen = newScreen();
    entry = password.substr(0, passwordLimit);
    revealed = false;
    singleLine(screen, ssid, &lv_font_montserrat_20, colorText, 123, 25, 220);
    lv_obj_t *field = box(screen, 86, 54, 294, 52, colorCard, 14);
    passwordLabel = singleLine(field, "", &lv_font_montserrat_24, colorText, 16, 12, 216);
    lv_obj_set_style_text_align(passwordLabel, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_t *eye = button(field, "", 234, 0, 60, 52, colorCard, onEyeClicked);
    eyeLabel = lv_obj_get_child(eye, 0);
    passwordStatus = singleLine(screen, "", &lv_font_montserrat_16, colorMuted, 83, 109, 300);
    createKeys(screen);
    edgeButton(button(screen, "Cancel", 118, 388, 105, 48, colorCard, onCancelClicked), 10);
    edgeButton(button(screen, "Join", 243, 388, 105, 48, colorAccent, onJoinClicked), 10);
    refreshPassword();
    load(screen);
  }

  void showJoining(const std::string &ssid, const std::string &step) {
    lv_obj_t *screen = newScreen();
    joiningSsid = ssid;
    lv_obj_t *spinner = lv_spinner_create(screen);
    lv_obj_set_size(spinner, 456, 456);
    lv_obj_center(spinner);
    lv_spinner_set_anim_params(spinner, 1200, 90);
    lv_obj_remove_flag(spinner, LV_OBJ_FLAG_CLICKABLE);
    label(screen, "Joining", &lv_font_montserrat_32, colorText, 133, 110, 200);
    singleLine(screen, ssid, &lv_font_montserrat_24, colorText, 63, 166, 340);
    stepLabel = singleLine(screen, step, &lv_font_montserrat_20, colorMuted, 63, 224, 340);
    button(screen, "Cancel", 163, 320, 140, 56, colorKey, onCancelClicked);
    load(screen);
  }

  void setJoiningStep(const std::string &step) {
    if (stepLabel != nullptr && step != lv_label_get_text(stepLabel)) {
      lv_label_set_text(stepLabel, step.c_str());
    }
  }

  void showConnected(const std::string &ssid, const std::string &address, int rssi) {
    lv_obj_t *screen = newScreen();
    label(screen, LV_SYMBOL_OK, &lv_font_montserrat_48, colorSuccess, 183, 44, 100);
    label(screen, "Connected", &lv_font_montserrat_32, colorText, 113, 110, 240);
    singleLine(screen, ssid, &lv_font_montserrat_24, colorText, 63, 162, 340);
    addressLabel = singleLine(screen, "", &lv_font_montserrat_20, colorMuted, 63, 204, 340);
    signalLabel = singleLine(screen, "", &lv_font_montserrat_20, colorMuted, 63, 238, 340);
    button(screen, "Networks", 103, 300, 126, 56, colorAccent, onNetworksClicked);
    button(screen, LV_SYMBOL_SETTINGS " Device", 237, 300, 126, 56, colorKey, onDeviceClicked);
    edgeButton(button(screen, "Forget", 163, 372, 140, 52, colorCard, onForgetClicked), 12);
    load(screen);
    setConnectionDetail(address, rssi);
  }

  void setConnectionDetail(const std::string &address, int rssi) {
    if (addressLabel == nullptr) {
      return;
    }
    std::string addressText = address.empty() ? "Reconnecting.." : address;
    std::string signalText = address.empty() ? "" : "Signal " + std::to_string(rssi) + "dBm";
    if (addressText != lv_label_get_text(addressLabel)) {
      lv_label_set_text(addressLabel, addressText.c_str());
    }
    if (signalText != lv_label_get_text(signalLabel)) {
      lv_label_set_text(signalLabel, signalText.c_str());
    }
  }

  void showFailure(const std::string &ssid, const std::string &reason, const std::string &hint) {
    lv_obj_t *screen = newScreen();
    label(screen, LV_SYMBOL_WARNING, &lv_font_montserrat_48, colorWarning, 183, 48, 100);
    label(screen, "Could not join", &lv_font_montserrat_32, colorText, 93, 112, 280);
    singleLine(screen, ssid, &lv_font_montserrat_20, colorMuted, 63, 160, 340);
    singleLine(screen, reason, &lv_font_montserrat_24, colorError, 63, 196, 340);
    label(screen, hint, &lv_font_montserrat_16, colorMuted, 83, 236, 300);
    button(screen, "Retry", 103, 320, 126, 56, colorAccent, onRetryClicked);
    button(screen, "Networks", 237, 320, 126, 56, colorKey, onNetworksClicked);
    load(screen);
  }

  void showMenu(const std::vector<std::string> &items) {
    lv_obj_t *screen = newScreen();
    label(screen, "Device", &lv_font_montserrat_32, colorText, 133, 40, 200);
    for (size_t index = 0; index < items.size() && index < 8; index++) {
      int x = 71 + static_cast<int>(index % 2) * 166;
      int y = 96 + static_cast<int>(index / 2) * 76;
      button(screen, items[index], x, y, 158, 68, colorKey, onMenuClicked, static_cast<intptr_t>(index));
    }
    edgeButton(button(screen, LV_SYMBOL_LEFT " Back", 163, 398, 140, 46, colorCard, onBackClicked), 10);
    load(screen);
  }

  static void layoutPageButtons(const Page &page) {
    for (int index = 0; index < pageButtonCount; index++) {
      std::string text = index < static_cast<int>(page.buttons.size()) ? page.buttons[index] : "";
      lv_obj_t *item = pageButtons[index];
      if (text.empty()) {
        lv_obj_add_flag(item, LV_OBJ_FLAG_HIDDEN);
        continue;
      }
      lv_obj_remove_flag(item, LV_OBJ_FLAG_HIDDEN);
      int partner = index ^ 1;
      bool alone = partner >= static_cast<int>(page.buttons.size()) || page.buttons[partner].empty();
      lv_obj_set_pos(item, alone ? 168 : 98 + (index % 2) * 140, 304 + (index / 2) * 60);
      lv_label_set_text(lv_obj_get_child(item, 0), text.c_str());
    }
  }

  void showPage(const Page &page) {
    lv_obj_t *screen = newScreen();
    edgeButton(button(screen, LV_SYMBOL_LEFT " Back", 163, 14, 140, 52, colorCard, onBackClicked), 24);
    pageTitle = singleLine(screen, page.title, &lv_font_montserrat_24, colorText, 83, 70, 300);
    lv_obj_t *container = lv_obj_create(screen);
    lv_obj_remove_style_all(container);
    lv_obj_set_pos(container, 70, 104);
    lv_obj_set_size(container, 326, 192);
    lv_obj_set_scroll_dir(container, LV_DIR_VER);
    pageBody = label(container, page.body, &lv_font_montserrat_20, colorText, 0, 0, 326);
    for (int index = 0; index < pageButtonCount; index++) {
      pageButtons[index] = button(screen, "", 0, 0, 130, 52, colorKey, onPageButtonClicked, index, &lv_font_montserrat_16);
    }
    layoutPageButtons(page);
    load(screen);
  }

  void updatePage(const Page &page) {
    if (pageBody == nullptr) {
      return;
    }
    if (page.body != lv_label_get_text(pageBody)) {
      lv_label_set_text(pageBody, page.body.c_str());
    }
    layoutPageButtons(page);
  }

  void markTouch(int x, int y) {
    if (pageBody == nullptr) {
      return;
    }
    if (touchMarker == nullptr) {
      touchMarker = box(lv_screen_active(), 0, 0, 24, 24, colorError, LV_RADIUS_CIRCLE);
    }
    lv_obj_set_pos(touchMarker, x - 12, y - 12);
  }

  void showNotice(const std::string &text) {
    lv_obj_t *layer = lv_layer_top();
    lv_obj_clean(layer);
    lv_obj_t *notice = label(layer, text, &lv_font_montserrat_20, colorText, 103, 44, 260);
    lv_obj_set_style_bg_color(notice, lv_color_hex(colorAccent), 0);
    lv_obj_set_style_bg_opa(notice, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(notice, 16, 0);
    lv_obj_set_style_pad_all(notice, 12, 0);
    lv_obj_delete_delayed(notice, 2500);
  }
}
