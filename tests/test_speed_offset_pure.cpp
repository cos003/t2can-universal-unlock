#include <cassert>
#include <cstdint>
#include "../speed_offset_pure.h"

int main() {
  // Range validation.
  assert(speedOffsetPercentValidPure(0u));
  assert(speedOffsetPercentValidPure(20u));
  assert(speedOffsetPercentValidPure(63u));
  assert(!speedOffsetPercentValidPure(64u));
  assert(speedOffsetProfileValidPure(0u));
  assert(speedOffsetProfileValidPure(3u));
  assert(speedOffsetProfileValidPure(4u));
  assert(!speedOffsetProfileValidPure(5u));
  assert(speedOffsetProfileValidPure(255u));

  // NVS pack/unpack round-trip and corruption rejection.
  const SpeedOffsetConfigPure cfg1 = {true, 50u, 3u, true};
  const uint32_t packed1 = speedOffsetPackNvsPure(cfg1);
  SpeedOffsetConfigPure out1 = {};
  assert(speedOffsetUnpackNvsPure(packed1, out1));
  assert(out1.enabled == true && out1.percent == 50u && out1.profile == 3u && out1.clearDcas == true);
  assert(!speedOffsetUnpackNvsPure(0u, out1));
  assert(!speedOffsetUnpackNvsPure(0xFFFFFFFFu, out1));
  assert(!speedOffsetUnpackNvsPure(SPEED_OFFSET_NVS_MAGIC_PURE | (64u << 8) | (255u << 16), out1));
  assert(!speedOffsetUnpackNvsPure(SPEED_OFFSET_NVS_MAGIC_PURE | (10u << 8) | (5u << 16), out1));

  // Frame filter: only 0x3FD DLC 8 standard data MUX 2.
  uint8_t stock[8] = {0x82u, 0xCAu, 0x1Eu, 0x38u, 0x10u, 0x00u, 0x00u, 0x90u};
  // byte1 = 0xCA -> top two bits 0xC0 preserved, lower 6 bits = 0x0A (10%)
  // byte7 = 0x90 -> bit63=1 (0x80) preserved, bits60..62 = 1 (Normal)
  assert(speedOffsetFramePure(0x3FDu, 8u, false, false, stock));
  assert(!speedOffsetFramePure(0x3FDu, 7u, false, false, stock));
  assert(!speedOffsetFramePure(0x3FDu, 8u, true, false, stock));
  assert(speedOffsetReadPercentPure(stock) == 10u);
  assert(speedOffsetReadProfilePure(stock) == 1u);

  // Inactive gate must not mutate frame.
  uint8_t f[8];
  for (int i = 0; i < 8; ++i) f[i] = stock[i];
  assert(!speedOffsetApplyMux2Pure(f, 8u, false, {true, 50u, 3u, false}));
  assert(f[1] == 0xCAu && f[7] == 0x90u);

  // Offset only: changes byte1 bits 0..5 while preserving bits 6..7 and byte7.
  assert(speedOffsetApplyMux2Pure(f, 8u, true, {true, 50u, 255u, false}));
  assert(f[1] == (0xC0u | 50u));
  assert(f[7] == 0x90u);
  // Same target again -> no-op (returns false).
  assert(!speedOffsetApplyMux2Pure(f, 8u, true, {true, 50u, 255u, false}));

  // Profile only (Mad Max = 3): preserves bit63 (0x80) -> 0xB0, leaves byte1 intact.
  for (int i = 0; i < 8; ++i) f[i] = stock[i];
  assert(speedOffsetApplyMux2Pure(f, 8u, true, {false, 50u, 3u, false}));
  assert(f[1] == 0xCAu);
  assert(f[7] == 0xB0u);

  // Both offset (63%) and profile (Mad Max = 3) in one frame.
  for (int i = 0; i < 8; ++i) f[i] = stock[i];
  assert(speedOffsetApplyMux2Pure(f, 8u, true, {true, 63u, 3u, true}));
  assert(f[1] == (0xC0u | 63u));
  assert(f[7] == 0xB0u);
  assert(f[2] == 0x1Eu && f[3] == 0x38u && f[4] == 0x10u);

  // Wrong mux (mux 1) is never touched.
  uint8_t mux1[8] = {0x81u, 0x0Au, 0, 0, 0, 0, 0, 0x90u};
  assert(!speedOffsetApplyMux2Pure(mux1, 8u, true, {true, 50u, 3u, true}));

  // MUX 0 DCAS bit60 (byte 7 bit 4 = 0x10) read and clear, preserving other bits.
  uint8_t mux0[8] = {0x80u, 0, 0, 0, 0, 0, 0, 0xD5u}; // bit60=1, bit63=1, bit62=1, low nibble=5
  assert(speedOffsetMux0FramePure(0x3FDu, 8u, false, false, mux0));
  assert(!speedOffsetMux0FramePure(0x3FDu, 8u, false, false, stock));
  assert(speedOffsetReadDcasBitPure(mux0) == 1);
  assert(!speedOffsetApplyMux0DcasPure(mux0, 8u, false, true)); // inactive gate
  assert(!speedOffsetApplyMux0DcasPure(mux0, 8u, true, false)); // toggle off
  assert(speedOffsetApplyMux0DcasPure(mux0, 8u, true, true));
  assert(mux0[7] == 0xC5u); // only bit60 cleared
  assert(speedOffsetReadDcasBitPure(mux0) == 0);
  assert(!speedOffsetApplyMux0DcasPure(mux0, 8u, true, true)); // already 0 -> no-op
  return 0;
}
