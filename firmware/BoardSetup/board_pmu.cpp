#include "board_pmu.h"

#include "board_config.h"
#include "board_i2c.h"

namespace pmu {
  static constexpr uint8_t regAdcControl = 0x02;
  static constexpr uint8_t regPowerControl = 0x03;
  static constexpr uint8_t regChargeCurrent = 0x04;
  static constexpr uint8_t regTimerControl = 0x07;
  static constexpr uint8_t regMiscControl = 0x09;
  static constexpr uint8_t regBoostControl = 0x0a;
  static constexpr uint8_t regStatus = 0x0b;
  static constexpr uint8_t regFault = 0x0c;
  static constexpr uint8_t regBatteryAdc = 0x0e;
  static constexpr uint8_t regSystemAdc = 0x0f;
  static constexpr uint8_t regBusAdc = 0x11;
  static constexpr uint8_t regChargeAdc = 0x12;
  static constexpr uint8_t regDeviceInfo = 0x14;

  static constexpr uint8_t bitOtg = 0x20;
  static constexpr uint8_t bitCharge = 0x10;
  static constexpr uint8_t bitBatteryOff = 0x20;
  static constexpr uint8_t bitPowerGood = 0x04;
  static constexpr uint8_t bitBusGood = 0x80;

  static bool available = false;
  static bool fitted = true;
  static bool allowCharging = true;

  static bool externalPower() {
    uint8_t value = 0;
    return boardI2c::readByte(addresses::pmu, regBusAdc, value) && (value & bitBusGood) != 0;
  }

  static void applyBatteryPolicy() {
    if (!available) {
      return;
    }
    if (fitted) {
      boardI2c::updateByte(addresses::pmu, regMiscControl, bitBatteryOff, 0);
      boardI2c::updateByte(addresses::pmu, regPowerControl, bitCharge, allowCharging ? bitCharge : 0);
    } else if (externalPower()) {
      boardI2c::updateByte(addresses::pmu, regPowerControl, bitCharge, 0);
      boardI2c::updateByte(addresses::pmu, regMiscControl, bitBatteryOff, bitBatteryOff);
    }
  }

  bool begin(bool batteryFitted) {
    uint8_t info = 0;
    available = boardI2c::readByte(addresses::pmu, regDeviceInfo, info) && (info & 0x38) == 0x08;
    if (!available) {
      return false;
    }
    fitted = batteryFitted;
    // Without the watchdog the settings are not reset to their defaults.
    boardI2c::updateByte(addresses::pmu, regTimerControl, 0x30, 0x00);
    boardI2c::updateByte(addresses::pmu, regAdcControl, 0x40, 0x40);
    // 512mA charge current, which suits small cells, and the lowest boost current limit.
    boardI2c::updateByte(addresses::pmu, regChargeCurrent, 0x7f, 8);
    boardI2c::updateByte(addresses::pmu, regBoostControl, 0x07, 0x00);
    boardI2c::updateByte(addresses::pmu, regPowerControl, bitOtg, 0);
    applyBatteryPolicy();
    return true;
  }

  bool present() {
    return available;
  }

  bool read(Status &status) {
    uint8_t power = 0;
    uint8_t misc = 0;
    uint8_t state = 0;
    uint8_t battery = 0;
    uint8_t system = 0;
    uint8_t bus = 0;
    uint8_t current = 0;
    uint8_t faults = 0;
    if (!available || !boardI2c::readByte(addresses::pmu, regPowerControl, power) || !boardI2c::readByte(addresses::pmu, regMiscControl, misc) || !boardI2c::readByte(addresses::pmu, regStatus, state)) {
      return false;
    }
    if (!boardI2c::readByte(addresses::pmu, regBatteryAdc, battery) || !boardI2c::readByte(addresses::pmu, regSystemAdc, system) || !boardI2c::readByte(addresses::pmu, regBusAdc, bus) || !boardI2c::readByte(addresses::pmu, regChargeAdc, current)) {
      return false;
    }
    // Faults are latched: the first read returns the history, the second the present state.
    boardI2c::readByte(addresses::pmu, regFault, faults);
    boardI2c::readByte(addresses::pmu, regFault, faults);
    status.otgEnabled = (power & bitOtg) != 0;
    status.chargingEnabled = (power & bitCharge) != 0;
    status.batterySwitchOff = (misc & bitBatteryOff) != 0;
    status.powerGood = (state & bitPowerGood) != 0;
    status.usbPresent = (bus & bitBusGood) != 0;
    status.charge = static_cast<Charge>((state >> 3) & 0x03);
    status.usbMillivolts = status.usbPresent ? 2600 + (bus & 0x7f) * 100 : 0;
    status.systemMillivolts = 2304 + (system & 0x7f) * 20;
    status.batteryMillivolts = (battery & 0x7f) == 0 ? 0 : 2304 + (battery & 0x7f) * 20;
    status.chargeMilliamps = (current & 0x7f) * 50;
    status.faults = faults;
    return true;
  }

  void setBatteryFitted(bool value) {
    fitted = value;
    applyBatteryPolicy();
  }

  void setChargingAllowed(bool allowed) {
    allowCharging = allowed;
    applyBatteryPolicy();
  }

  bool chargingAllowed() {
    return allowCharging;
  }

  bool setOtg(bool enabled) {
    if (!available || (enabled && externalPower())) {
      return false;
    }
    return boardI2c::updateByte(addresses::pmu, regPowerControl, bitOtg, enabled ? bitOtg : 0);
  }

  bool powerOff() {
    if (!available || externalPower()) {
      return false;
    }
    return boardI2c::updateByte(addresses::pmu, regMiscControl, bitBatteryOff, bitBatteryOff);
  }

  void update() {
    if (!available) {
      return;
    }
    uint8_t power = 0;
    // External power and the boost output share VBUS, so the boost must stop when power arrives.
    if (boardI2c::readByte(addresses::pmu, regPowerControl, power) && (power & bitOtg) != 0) {
      uint8_t state = 0;
      if (boardI2c::readByte(addresses::pmu, regStatus, state) && (state >> 5) != 0x07 && (state & bitPowerGood) != 0) {
        setOtg(false);
      }
    }
    if (!fitted) {
      applyBatteryPolicy();
    }
  }

  const char *chargeName(Charge charge) {
    switch (charge) {
      case Charge::preCharge:
        return "pre-charge";
      case Charge::fastCharge:
        return "fast charge";
      case Charge::done:
        return "charged";
      default:
        return "not charging";
    }
  }
}
