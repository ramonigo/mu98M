# Equipment speed synchronization / Sincronizacao de velocidade

A real report on2026-12-29 showed server9/client56 immediately after equipment changes, causing a clean server-requested shutdown instead of a Windows crash. Heartbeats can already be in flight when the server recalculates equipment and sends new attributes.

The server retains at most16 distinct previously issued physical/magic speed pairs for2000ms after replacement. Only an exact complete pair is accepted during that interval; unknown values, mixed pairs, expired values and unchanged speed limits retain the existing checks. Player initialization clears history. No packet layout/version change, no client update and no disabling of anticheat. Regression tests cover9/56 mismatch, rapid swaps, unknown/mixed pairs, expiry, reset and clock wrap.

Skill rejection records now include opcode/reason/equipped items; sequence rejection also logs requested skill and prior multi-skill state. This adds evidence for intermittent messages; it does not claim their cause was reproduced or fixed.
