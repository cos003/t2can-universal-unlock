#pragma once

#include <stdint.h>

static constexpr uint8_t R79_DMS_ENABLE_CABIN_CAMERA_BIT_PURE = 43u;
static constexpr uint32_t R79_DMS_AP_ENGAGE_DELAY_DEFAULT_MS_PURE = 3000u;

struct R79DmsApDelaySessionPure {
  bool active;
  uint32_t startedMs;
  bool released;
};

static inline uint32_t r79DmsEffectiveDelayMsPure(
    bool r79ApGateEnabled, uint8_t r79ApGateMode, uint8_t r79ApGateDelaySeconds) {
  uint32_t delayMs = R79_DMS_AP_ENGAGE_DELAY_DEFAULT_MS_PURE;
  // R79_AP_GATE_DELAY_PURE == 1, valid range 2..10s.
  if (r79ApGateEnabled && r79ApGateMode == 1u &&
      r79ApGateDelaySeconds >= 2u && r79ApGateDelaySeconds <= 10u) {
    const uint32_t configuredMs = (uint32_t)r79ApGateDelaySeconds * 1000u;
    if (configuredMs > delayMs) delayMs = configuredMs;
  }
  return delayMs;
}

static inline void r79DmsApDelayObservePure(
    R79DmsApDelaySessionPure &session, uint32_t nowMs,
    bool dasFreshValid, bool apActive, uint32_t delayMs) {
  if (!dasFreshValid || !apActive) {
    session = {};
    return;
  }
  if (!session.active) {
    session.active = true;
    session.startedMs = nowMs;
    session.released = (delayMs == 0u);
    return;
  }
  if (!session.released && (uint32_t)(nowMs - session.startedMs) >= delayMs) {
    session.released = true;
  }
}

static inline bool r79DmsApDelayReadyPure(
    const R79DmsApDelaySessionPure &session, uint32_t nowMs,
    bool dasFreshValid, bool apActive, uint32_t delayMs) {
  if (!dasFreshValid || !apActive || !session.active) return false;
  if (delayMs == 0u || session.released) return true;
  return (uint32_t)(nowMs - session.startedMs) >= delayMs;
}

enum R79DmsStockDispositionPure : uint8_t {
  R79_DMS_STOCK_NONE_PURE = 0,
  R79_DMS_STOCK_R79_OWNED_PURE = 1,
  R79_DMS_STOCK_DMS_ONLY_PURE = 2,
};

static inline bool driverMonitoringDisablePolicyActivePure(
    bool dmsEnabled, bool profileSupported, bool apStateValid, bool apActive) {
  return dmsEnabled && profileSupported && apStateValid && apActive;
}

static inline bool r79DmsApplyFinalOverlayPure(uint8_t data[8], bool active) {
  if (!data || !active || (data[0] & 0x07u) != 1u) return false;
  const bool changed = (data[5] & 0x08u) != 0u;  // bit43
  data[5] &= (uint8_t)~0x08u;
  return changed;
}

static inline R79DmsStockDispositionPure r79DmsStockDispositionPure(
    bool mux1, bool dmsActive, bool r79Claimed, bool r79WorkPending) {
  if (!mux1) return R79_DMS_STOCK_NONE_PURE;
  if (r79Claimed) return R79_DMS_STOCK_R79_OWNED_PURE;
  if (dmsActive && !r79WorkPending) return R79_DMS_STOCK_DMS_ONLY_PURE;
  return R79_DMS_STOCK_NONE_PURE;
}
