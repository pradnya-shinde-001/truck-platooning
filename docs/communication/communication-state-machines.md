# Communication State Machines (DPS Task 1)

**Work package:** DPS – Task 1 (communication behaviour)
**Diagrams:** `docs/diagrams/design/state-machines/`

## 1. Purpose

These state machines give the model-based specification of the V2V communication behaviour defined in:

- `v2v-communication-architecture.md`
- `v2v-message-structure.md`
- `message-validation-and-ordering.md`
- `communication-timeout-and-failure-detection.md`

## 2. Notation

The notation follows the lecture *ESE 4 Analysis & Design 02*, slide 26 "Operational States (Drive)":

- `stm <Name>` diagram frame
- filled circle = initial pseudostate, bullseye = final state
- rounded rectangles = states, composite state with nested states
- open-arrow transitions labelled `trigger[guard]/action`
- `when (condition)` = change event, `after(t)` = time event
- notes with a folded corner

## 3. Diagrams

| Diagram | File | Scope |
|---|---|---|
| `stm FollowerTruckCommunication` | `stm_FollowerTruckCommunication.drawio` / `.png` | Joining, status reception, delay, timeout, local fallback, recovery, safe stop |
| `stm LeadTruckCommunication` | `stm_LeadTruckCommunication.drawio` / `.png` | Platoon creation, periodic status broadcast, join and leave handling, dissolve / leadership transfer |

## 4. Follower truck states

| State | Meaning |
|---|---|
| `Standalone` | Truck drives independently, not in a platoon |
| `Joining` | Join request sent, waiting for the lead's response |
| `Platooning` (composite) | Member of a platoon; sends own `VEHICLE_STATUS` to its follower every 10 ms |
| `NormalFollowing` | Valid predecessor status received within 30 ms |
| `CommunicationDelayed` | No valid message for ≥ 30 ms |
| `CommunicationFailure` | No valid message for ≥ 50 ms; failure declared |
| `LocalFallback` | Only local sensors used; emergency braking on collision risk |
| `RecoveryCheck` | Messages resumed; counting consecutive valid messages |
| `SafeStop` | Controlled stop because continued movement is unsafe |

Recovery to `NormalFollowing` requires three consecutive valid messages **and** `localSafetyOK`. An invalid message during recovery returns to `LocalFallback` and resets the counter.

## 5. Traceability to the sequence diagrams

| Sequence diagram | Message / event | State machine transition |
|---|---|---|
| ManagePlatoonMembership | `sendJoinRequest`, `joinAccepted`, `joinRejected` | Follower `Standalone → Joining → Platooning` / `Joining → Standalone`; Lead `BroadcastingStatus ⇄ EvaluatingJoin` |
| ManagePlatoonMembership | `requestLeavePlatoon`, `approveSeparation`, `rejectLeaveRequest`, `dissolvePlatoon`, `transferLeadership` | Lead `BroadcastingStatus ⇄ ProcessingLeave`, `Leading → Standalone`; Follower `Platooning → Standalone` |
| CommFailureAndSafeFallback | `detectCommunicationTimeout`, `flagCommunicationFailure` | `CommunicationDelayed → CommunicationFailure` |
| CommFailureAndSafeFallback | `alertDriver`, `alertPlatoon(commFailure)` | `CommunicationFailure → LocalFallback` |
| CommFailureAndSafeFallback | `applyEmergencyBraking` | `LocalFallback` self-transition on `collisionRisk` |
| CommFailureAndSafeFallback | `commRestored` | `LocalFallback → RecoveryCheck → NormalFollowing` |
| CommFailureAndSafeFallback | `safeStopReached`, `notifySafeStopState` | `LocalFallback → SafeStop` |

## 6. Assumptions

All timing values (10 ms transmission, 30 ms delay / max message age, 50 ms timeout, 3 messages for recovery) are simulation assumptions, not real-world safety standards.
