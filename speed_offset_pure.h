#pragma once

#include <stdint.h>

// 0x3FD UI_autopilotControl MUX 2 speed-limit offset and driving profile.
// - Byte 1 bits 0..5 (mask 0x3F): UI_fsdMaxSpeedOffsetPercentage (0..63%)
// - Byte 7 bits 4..6 (mask 0x70): UI_autopilotDrivingProfile
//   (0=Chill, 1=Normal, 2=Assertive/Hurry, 3=Mad Max, 4=Conservative/Sloth)
//   Bit 63 (0x80) is the mux-valid flag and is always preserved.
static constexpr uint8_t SPEED_OFFSET_MAX_PERCENT_PURE = 63u;
static constexpr uint8_t SPEED_OFFSET_DEFAULT_PERCENT_PURE = 20u;
static constexpr uint8_t SPEED_OFFSET_PROFILE_STOCK_PURE = 255u;
static constexpr uint32_t SPEED_OFFSET_NVS_MAGIC_PURE = 0xA5000000u;
static constexpr uint32_t SPEED_OFFSET_NVS_MASK_PURE = 0xFF000000u;

struct SpeedOffsetConfigPure {
  bool enabled;
  uint8_t percent;
  uint8_t profile;
  bool clearDcas;
};

static inline bool speedOffsetPercentValidPure(uint8_t percent) {
  return percent <= SPEED_OFFSET_MAX_PERCENT_PURE;
}

static inline bool speedOffsetProfileValidPure(uint8_t profile) {
  return profile == SPEED_OFFSET_PROFILE_STOCK_PURE || profile <= 4u;
}

static inline bool speedOffsetFramePure(uint32_t id, uint8_t dlc, bool extended,
                                        bool remote, const uint8_t *data) {
  return id == 0x3FDu && dlc == 8u && !extended && !remote && data &&
         (data[0] & 0x07u) == 2u;
}

static inline bool speedOffsetMux0FramePure(uint32_t id, uint8_t dlc,
                                            bool extended, bool remote,
                                            const uint8_t *data) {
  return id == 0x3FDu && dlc == 8u && !extended && !remote && data &&
         (data[0] & 0x07u) == 0u;
}

static inline uint8_t speedOffsetReadPercentPure(const uint8_t *data) {
  return data ? (uint8_t)(data[1] & 0x3Fu) : 0u;
}

static inline uint8_t speedOffsetReadProfilePure(const uint8_t *data) {
  return data ? (uint8_t)((data[7] >> 4) & 0x07u) : 0u;
}

// UI_applyDCASBehavior on 0x3FD MUX 0 bit 60 (byte 7 bit 4, mask 0x10).
static inline int8_t speedOffsetReadDcasBitPure(const uint8_t *data) {
  if (!data || (data[0] & 0x07u) != 0u) return -1;
  return (int8_t)((data[7] >> 4) & 0x01u);
}

static inline bool speedOffsetApplyMux0DcasPure(
    uint8_t data[8], uint8_t dlc, bool active, bool clearDcas) {
  if (!active || !clearDcas || !data || dlc != 8u || (data[0] & 0x07u) != 0u)
    return false;
  if ((data[7] & 0x10u) == 0u) return false;
  data[7] = (uint8_t)(data[7] & (uint8_t)~0x10u);
  return true;
}

static inline uint32_t speedOffsetPackNvsPure(const SpeedOffsetConfigPure &cfg) {
  const uint8_t pct = speedOffsetPercentValidPure(cfg.percent)
                          ? cfg.percent
                          : SPEED_OFFSET_DEFAULT_PERCENT_PURE;
  const uint8_t prof = speedOffsetProfileValidPure(cfg.profile)
                           ? cfg.profile
                           : SPEED_OFFSET_PROFILE_STOCK_PURE;
  return SPEED_OFFSET_NVS_MAGIC_PURE | (cfg.enabled ? 1u : 0u) |
         (cfg.clearDcas ? 2u : 0u) | ((uint32_t)pct << 8) |
         ((uint32_t)prof << 16);
}

static inline bool speedOffsetUnpackNvsPure(uint32_t packed,
                                            SpeedOffsetConfigPure &out) {
  if ((packed & SPEED_OFFSET_NVS_MASK_PURE) != SPEED_OFFSET_NVS_MAGIC_PURE)
    return false;
  if ((packed & 0x000000FCu) != 0u) return false;
  const uint8_t pct = (uint8_t)((packed >> 8) & 0xFFu);
  const uint8_t prof = (uint8_t)((packed >> 16) & 0xFFu);
  if (!speedOffsetPercentValidPure(pct) || !speedOffsetProfileValidPure(prof))
    return false;
  out.enabled = (packed & 1u) != 0u;
  out.clearDcas = (packed & 2u) != 0u;
  out.percent = pct;
  out.profile = prof;
  return true;
}

static inline bool speedOffsetAnyOverrideSelectedPure(
    const SpeedOffsetConfigPure &cfg) {
  return cfg.enabled || cfg.clearDcas ||
         cfg.profile != SPEED_OFFSET_PROFILE_STOCK_PURE;
}

static inline bool speedOffsetAnyMux2SelectedPure(
    const SpeedOffsetConfigPure &cfg) {
  return cfg.enabled || cfg.profile != SPEED_OFFSET_PROFILE_STOCK_PURE;
}

static inline bool speedOffsetApplyMux2Pure(
    uint8_t data[8], uint8_t dlc, bool active,
    const SpeedOffsetConfigPure &cfg) {
  if (!active || !data || dlc != 8u || (data[0] & 0x07u) != 2u) return false;
  bool changed = false;
  if (cfg.enabled && speedOffsetPercentValidPure(cfg.percent)) {
    const uint8_t nextB1 = (uint8_t)((data[1] & 0xC0u) | (cfg.percent & 0x3Fu));
    if (nextB1 != data[1]) {
      data[1] = nextB1;
      changed = true;
    }
  }
  if (cfg.profile != SPEED_OFFSET_PROFILE_STOCK_PURE && cfg.profile <= 4u) {
    const uint8_t nextB7 =
        (uint8_t)((data[7] & 0x8Fu) | (uint8_t)((cfg.profile & 0x07u) << 4));
    if (nextB7 != data[7]) {
      data[7] = nextB7;
      changed = true;
    }
  }
  return changed;
}
