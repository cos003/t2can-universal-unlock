#include <assert.h>
#include <stdint.h>

#include "../r79_dms_composition_pure.h"

int main() {
  static_assert(R79_DMS_ENABLE_CABIN_CAMERA_BIT_PURE == 43u,
                "production DMS policy owns bit43");
  assert(driverMonitoringDisablePolicyActivePure(true, true, true, true));
  assert(!driverMonitoringDisablePolicyActivePure(false, true, true, true));
  assert(!driverMonitoringDisablePolicyActivePure(true, false, true, true));
  assert(!driverMonitoringDisablePolicyActivePure(true, true, false, false));
  assert(!driverMonitoringDisablePolicyActivePure(true, true, true, false));

  uint8_t mux1[8] = {1u, 0u, 0u, 0u, 0u, 0x08u, 0u, 0u};
  assert(r79DmsApplyFinalOverlayPure(mux1, true));
  assert((mux1[5] & 0x08u) == 0u);
  assert(!r79DmsApplyFinalOverlayPure(mux1, true));
  uint8_t mux2[8] = {2u, 0u, 0u, 0u, 0u, 0x08u, 0u, 0u};
  assert(!r79DmsApplyFinalOverlayPure(mux2, true));
  assert((mux2[5] & 0x08u) != 0u);

  assert(r79DmsStockDispositionPure(true, true, true, false) ==
         R79_DMS_STOCK_R79_OWNED_PURE);
  assert(r79DmsStockDispositionPure(true, true, false, false) ==
         R79_DMS_STOCK_DMS_ONLY_PURE);
  assert(r79DmsStockDispositionPure(true, true, false, true) ==
         R79_DMS_STOCK_NONE_PURE);
  assert(r79DmsStockDispositionPure(true, false, false, false) ==
         R79_DMS_STOCK_NONE_PURE);
  assert(r79DmsStockDispositionPure(false, true, false, false) ==
         R79_DMS_STOCK_NONE_PURE);

  // DMS AP engagement stabilization delay: default 3000 ms, or larger R79 AP delay.
  assert(r79DmsEffectiveDelayMsPure(false, 0u, 2u) == 3000u);
  assert(r79DmsEffectiveDelayMsPure(true, 0u, 8u) == 3000u);   // BLOCK mode keeps 3s DMS delay
  assert(r79DmsEffectiveDelayMsPure(true, 1u, 2u) == 3000u);   // 2s < 3s floor -> 3s
  assert(r79DmsEffectiveDelayMsPure(true, 1u, 5u) == 5000u);   // 5s > 3s -> 5s
  assert(r79DmsEffectiveDelayMsPure(true, 1u, 11u) == 3000u);  // out-of-range -> 3s

  R79DmsApDelaySessionPure sess = {};
  assert(!r79DmsApDelayReadyPure(sess, 1000u, true, true, 3000u));
  r79DmsApDelayObservePure(sess, 1000u, true, true, 3000u);
  assert(sess.active && !sess.released);
  assert(!r79DmsApDelayReadyPure(sess, 1000u, true, true, 3000u));
  assert(!r79DmsApDelayReadyPure(sess, 3999u, true, true, 3000u));
  assert(r79DmsApDelayReadyPure(sess, 4000u, true, true, 3000u));
  r79DmsApDelayObservePure(sess, 4000u, true, true, 3000u);
  assert(sess.released);
  // Stale DAS or AP disengage immediately resets the session.
  assert(!r79DmsApDelayReadyPure(sess, 4100u, false, true, 3000u));
  r79DmsApDelayObservePure(sess, 4100u, true, false, 3000u);
  assert(!sess.active && !sess.released);
  // 32-bit millis wraparound safety.
  r79DmsApDelayObservePure(sess, 0xFFFFF800u, true, true, 3000u);
  assert(!r79DmsApDelayReadyPure(sess, 0x000003B7u, true, true, 3000u)); // elapsed 2999 ms
  assert(r79DmsApDelayReadyPure(sess, 0x000003B8u, true, true, 3000u));  // elapsed 3000 ms
  return 0;
}
