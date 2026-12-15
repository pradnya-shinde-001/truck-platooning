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
| `SearchingPlatoon` | Searching for an available platoon; retries while retries remain, back to `Standalone` on `after(joinTimeout)` or `cancelJoining` |
| `Joining` | Join request sent, waiting for the lead's response; back to `Standalone` on `joinRejected` or `after(joinResponseTimeout)` |
| `Synchronizing` | Join accepted; synchronising with the platoon (`[sync ok]` → `Platooning`, `[sync failed]` → `Standalone`) |
| `Platooning` (composite) | Member of a platoon; sends own `VEHICLE_STATUS` to its immediate follower every 10 ms, if a follower exists. On `membershipUpdate` it reassigns its predecessor and restarts sequence tracking and the timer |
| `NormalFollowing` | Valid predecessor status received within 30 ms |
| `CommunicationDelayed` | No valid message for ≥ 30 ms |
| `CommunicationFailure` | No valid message for ≥ 50 ms; failure declared |
| `LocalFallback` | Only local sensors used; emergency braking on collision risk |
| `RecoveryCheck` | Messages resumed; counting consecutive valid messages |
| `SafeStopping` | Controlled stop in progress, started by `when (movementUnsafe)/initiateSafeStop()` |
| `SafeStop` | Truck has stopped (`safeStopReached`). Leaves to `Standalone` on `driverTakeover[v == 0]/resetCommState()` |

`tDelay = now - tLastValid`, where `tLastValid` is updated on every valid `VEHICLE_STATUS` in every state (`resetCommTimer()`). The lead sends `VEHICLE_STATUS` every 10 ms as a do-activity of the whole `Leading` state, so it keeps sending while it handles join and leave requests.

Recovery to `NormalFollowing` requires three consecutive valid messages **and** `localSafetyOK`. An invalid message during recovery, or 50 ms without a valid message (`tDelay >= 50 ms`), returns to `LocalFallback` and resets the counter.

If a follower becomes the new leader (`updateLeadership[I am new leader]`), it continues in `stm LeadTruckCommunication` (state `Leading`). After accepting a join or approving a leave, the lead notifies the affected members (`notifyAffectedMembers(membershipUpdate)`).

## 5. Traceability to the sequence diagrams

| Sequence diagram | Message / event | State machine transition |
|---|---|---|
| ManagePlatoonMembership | `sendJoinRequest`, `joinAccepted`, `joinRejected` | Follower `Standalone → Joining → Platooning` / `Joining → Standalone`; Lead `AwaitingRequests ⇄ EvaluatingJoin` |
| ManagePlatoonMembership | `requestLeavePlatoon`, `approveSeparation`, `rejectLeaveRequest`, `dissolvePlatoon`, `transferLeadership` | Lead `AwaitingRequests ⇄ ProcessingLeave`, `Leading → Standalone`; Follower `Platooning → Standalone` |
| CommFailureAndSafeFallback | `detectCommunicationTimeout`, `flagCommunicationFailure` | `CommunicationDelayed → CommunicationFailure` |
| CommFailureAndSafeFallback | `alertDriver`, `alertPlatoon(commFailure)` | `CommunicationFailure → LocalFallback` |
| CommFailureAndSafeFallback | `applyEmergencyBraking` | `LocalFallback` self-transition on `collisionRisk` |
| CommFailureAndSafeFallback | `commRestored` | `LocalFallback → RecoveryCheck → NormalFollowing` |
| CommFailureAndSafeFallback | `safeStopReached`, `notifySafeStopState` | `LocalFallback → SafeStopping → SafeStop` |

## 6. Assumptions

All timing values (10 ms transmission, 30 ms delay / max message age, 50 ms timeout, 3 messages for recovery) are simulation assumptions, not real-world safety standards.
