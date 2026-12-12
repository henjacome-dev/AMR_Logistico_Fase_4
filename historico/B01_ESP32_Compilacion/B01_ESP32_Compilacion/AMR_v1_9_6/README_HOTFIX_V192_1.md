# V1.9.2 Hotfix 1 — ESP32 EXTERNAL macro

Arduino ESP32 3.3.11 defines `EXTERNAL` as `0`. This conflicts with the STOP diagnostic enum. Rename only the enumerator to `ORIGIN_EXTERNAL_STOP`, retaining numeric value 8 and JSON label `external_stop`. No motor, navigation, protection, watchdog, network or web asset changes. Sketch and runtime version remain 1.9.2 to minimize the patch.

Installation: replace StopDiagnostics.h in the original sketch directory or extract this entire package into a clean directory and open AMR_v1_9_2.ino. Do not modify Arduino.h or undefine EXTERNAL.

Tests: the host Arduino stub now defines EXTERNAL=0; V192 adds assertions for macro preservation, enum value and unknown-origin decoding. See tests/RESULTS_V192_HOTFIX1.txt. Original V192 regression results are historical, not a new execution of all 32 suites. Full ESP32 SDK build and physical validation are pending.
