# Open questions

## Drop the link version check (F-REQ-009)?
- Asked by: organigram
- Blocks: the `link version` part of the autopilot driver in the organigram, and the "link version" flows in the context diagram
- The developer proposes to drop it: the bridge link is not a separate library, so a version number does not prove that both sides run matching code, and it adds complexity. Removing it changes F-REQ-009, SC-01 step 2, the `world.yaml` flows, the context diagram and the software block diagram.

## Drop the counters and the log channel for now?
- Asked by: organigram
- Blocks: the `counters`, `log`, `log channel` and `console driver` boxes in the organigram
- The developer proposes to drop both to keep the first version simple, and to add them later if needed. Removing them changes F-REQ-006 (counters), F-REQ-008 (count bad frames), F-REQ-012 (log channel), F-REQ-007 (three channels become two), NF-REQ-001 (log the restart reason), SC-05 steps 2 to 4, the glossary (log channel), the `world.yaml` flows ("counters, logs"), the context diagram and the software block diagram.
