# UC-02 Leaving a Platoon

## 1. Purpose

A follower asks to leave an existing platoon. The lead truck supervises the manoeuvre and updates the order of the remaining trucks. The follower controls its own movement and can stop a separation step whenever its local safety checks fail.

In the example, the trucks travel in the order **T0 → T1 → T2 → T3**, with T0 in front. T2 asks to leave. The final order is **T0 → T1 → T3**.

| Truck | What changes |
|---|---|
| T0, lead truck | Removes T2 from the membership list and confirms the new configuration. |
| T1, truck ahead of T2 | Changes its successor from T2 to T3. |
| T2, departing follower | Leaves the formation and switches to independent driving. |
| T3, truck behind T2 | Changes its predecessor from T2 to T1. |

UC-02 starts when T2 sends `LEAVE_REQUEST`. T2 switches to independent driving when it sends `LEAVE_COMPLETE`. T0 closes a successful departure only after all affected followers confirm their new configuration. These two events can occur at different times.

[UC-03 Maintain Safe Distance](../diagrams/analysis/sequence/MaintainSafeDistance_Sequence.png) runs throughout the manoeuvre. UC-04 Local Emergency Braking remains available to each follower while it belongs to the platoon. Neither local safety function waits for permission from T0. Leader departure and election are outside UC-02.

The main [functional requirements](../requirements/Truck_Platooning_Requirements-01%20Functional%20requirements.png) are FR-04 (leave request), FR-05 (safe separation) and FR-06 (reconfiguration). UC-02 also uses FR-07 (distance measurement), FR-10 (deactivation), [NFR-01 and NFR-05](../requirements/Truck_Platooning_Requirements-02%20Non-functional%20requirements.png) (minimum distance and communication timeout).

**Diagrams** · [Activity](../diagrams/analysis/activity/UC02_Leaving_a_Platoon.png) · Sequence (`UC02_LeavingAPlatoon.drawio`) · State machines (`UC02_StateMachines_v3.drawio`) · Constraints and allocation (`UC02_Analysis.drawio`)

## 2. Departure behaviour

### Request and decision

T0 acknowledges `LEAVE_REQUEST` with `MESSAGE_ACK`. This tells T2 that the request arrived. T0 then checks membership, whether another join or leave is open, the lead driver's decision and the latest distance reports.

| Before approval and each movement | What T0 needs to know |
|---|---|
| T2 reports its distance to T1 | Can T2 maintain its required gap to the truck ahead? |
| T3 reports its distance to T2 | Can T3 maintain its required gap while T2 leaves? |

Both reports must be current and each gap must meet its own safe distance. If any check fails, T0 sends `LEAVE_REJECT(reason)`. Otherwise it sends `LEAVE_ACCEPT(T2)`. T2 acknowledges either decision.

### Preparation and movement

After T2 acknowledges acceptance, T0 sends `SEPARATION_PREPARE(T2)` separately to T1 and T3. Both acknowledge receipt and continue local following control. Their configured neighbours stay unchanged during preparation.

T2 holds formation until T0 authorises one movement. The [communication protocol](../communication/communication-protocol.md) defines three commands within `SEPARATION_CONTROL`.

| Command | Meaning for T2 |
|---|---|
| `PROCEED` | Perform one step if its ID is new, the permission is still valid, the step has not been cancelled and local conditions are safe. |
| `HOLD` | Stop further movement for that step. Remember the cancellation even if the corresponding permission arrives later. |
| `FINISH` | Confirm departure for the cleared step after T0 has verified the remaining gap. |

When a step ends, its permission expires or movement stops, T2 checks its physical position.

- **Still in formation.** T2 sends `SEPARATION_STATUS(IN_PROGRESS)` and holds formation. T0 acknowledges the status and waits for **new measurements of both gaps** taken after this result. This is why the leader's state machine returns to Monitoring distances.
- **Physically clear.** T2 sends `SEPARATION_STATUS(CLEAR)`. T0 acknowledges it and issues no further movement permissions. T2 maintains independent safety protection while waiting for `FINISH`.
- **Position uncertain.** T2 suspends the departure and keeps local safety control active.

### Clearance and completion

Once T2 is clear, T3 follows T1. Even a recent report about T2 measures the wrong gap. T0 needs a report from T3 identifying T1 as the measured predecessor, sampled after T0 recorded `CLEAR`. T0 waits if the gap is too small and suspends the operation if the deadline expires.

When the new gap is safe, T0 sends `FINISH`. T2 checks the step ID, acknowledges the command, sends `LEAVE_COMPLETE` and switches to independent driving without waiting for a receipt.

### Reconfiguration

T0 acknowledges a valid `LEAVE_COMPLETE`, removes T2 once and increments `platoon_version` once. It sends a separate `PLATOON_UPDATE` to each affected follower.

| Recipient | New predecessor | New successor |
|---|---|---|
| T1 | T0 | T3 |
| T3 | T1 | None |

Each recipient applies its links and informs local control before returning `PLATOON_ACK(APPLIED)`. T3 restarts communication with its new predecessor. T0 counts each recipient once for the current operation and version. T2 receives no configuration update.

If the last follower leaves, there is no truck behind it and no new following gap to verify. Physical clearance is still required. If the first follower leaves, T0 updates its own successor locally. Only remaining followers whose links change must reply.

## 3. Failure cases

| Situation | Response |
|---|---|
| Before approval, a required report is missing, too old or unsafe | Reject the request and leave membership unchanged. |
| After approval, reports are current but a gap is too small | Withhold the next step. Send `HOLD` if a step is active. Continue measuring. |
| Required reports expire, the manoeuvre times out or retries run out before completion | Suspend departure, alert the driver and keep membership unchanged pending reconciliation. Restored reports alone do not restart movement. |
| A `HOLD` message is lost | The step still expires. Local safety checks can stop it earlier. |
| T2 receives no acknowledgement of `LEAVE_COMPLETE` | Retry the same message within the retry limit. If still unconfirmed, alert the driver and remain outside. A duplicate cannot cause a second removal. |
| T1 or T3 does not reply to an update | Retry only missing recipients. Keep the update unresolved after the retry limit and accept a matching late reply. |
| A follower rejects the configuration | Keep the departure in effect. Resolve the error, issue a corrected version and obtain fresh confirmations. |

## 4. Constraints and parameters

The two parametric diagrams in `UC02_Analysis.drawio` use the following seven checks. Time values use the same simulation clock in milliseconds. Distance is in metres, speed in metres per second and time gap in seconds.

| ID | Rule | Interpretation |
|---|---|---|
| C1 | `dSafe = d0 + tGap × v` | Each follower calculates its required gap from its standstill gap, time gap and own speed. |
| C2 | `current_distance_m ≥ safe_distance_m` | Compare the two values from the same pair and sample. Equality passes. |
| C3 | `0 ≤ now − timestamp_ms ≤ T_distance_max` | The measurement must be recent and cannot be future-dated. |
| C4 | `now − lastValidReceipt ≥ T_distance_timeout` | Flag a missing report per follower. Start the timer when monitoring begins. Invalid or duplicate messages do not reset the timer. |
| C5 | `valid_until_ms = min(grantTime + T_step, firstReportExpiry)` | Use the earliest expiry of the supporting samples. Skip a grant if no time remains. |
| C6 | `newPairValid AND gapSafe AND timestamp_ms > clearTime` | For this example, require a valid fresh T3 report about T1 after T0 records clearance. |
| C7 | `appliedCount = affectedCount` | Count only distinct expected followers reporting `APPLIED` for this operation and version. With no recipients, the local update is sufficient. |

The activity diagram's `T_timeout` for sample age corresponds to `T_distance_max`. The separate `T_distance_timeout` measures silence since the last valid receipt. A sample exactly at its age limit passes C3 but leaves no time for a new grant under C5.

| Simulation parameter | Meaning | Current setting |
|---|---|---|
| `T_distance_period` | Time between follower reports | To be agreed |
| `T_distance_max`, `T_distance_timeout` | Maximum sample age and maximum silence | To be agreed |
| `T_step`, `T_leave_manoeuvre` | Maximum duration of one grant and the accepted departure procedure | To be agreed |
| `T_ack` | Wait before retransmission | 500 ms |
| `MAX_RETRIES` | Retransmissions after the initial send | 3 |
| `N_recovery` | Consecutive valid reports needed to clear a loss alert | 3 |

The [shared timing document](../communication/communication-timeout-and-failure-detection.md) defines the simulation settings and retry rules. These values have not been validated for road use.

## 5. How the state machines implement the interaction

The activity diagram describes the decisions. The sequence diagram orders the messages. The two tabs in `UC02_StateMachines_v3.drawio` show which state each truck occupies when it sends or receives them.

| Stage | Lead truck T0 | Departing follower T2 | Checks |
|---|---|---|---|
| Request | Idle → Request under review | In platoon → Leave request pending | C1–C4 |
| Acceptance | Waits for T2, then for both neighbours | Enters Holding formation and acknowledges acceptance | Both preparation replies |
| Movement | Monitoring distances → Awaiting T2’s status | Holding formation → Leaving formation | C1–C5 |
| `IN_PROGRESS` | Returns to Monitoring distances | Returns to Holding formation | C1–C4 with new samples |
| `CLEAR` | Enters New gap unverified | Enters Clear of platoon | C6 |
| `FINISH` and `LEAVE_COMPLETE` | Completion pending → Update ACKs pending | Enters Independent driving | C6 before `FINISH` |
| Reconfiguration | Closes on all required confirmations or keeps the update unresolved | Remains outside | C7 |

Three ordering rules explain the refinement. Acceptance alone cannot move T2. Once T2 reports clearance, the leader cannot issue another movement grant for that attempt. Update retries return to collecting replies without repeating removal. A final symbol ends one departure transaction. Local driving continues.

### Allocation to shared components

| Component | Behaviour used by UC-02 |
|---|---|
| `MembershipManager` within `PlatoonController` | T0 and T2 are two roles of this component. The shared [follower membership machine](../diagrams/design/state-machines/stm_FollowerMembershipCommunication.png) handles updates while T1 and T3 remain in the platoon. |
| `WirelessCommModule` | The [driving communication machine](../diagrams/design/state-machines/stm_FollowerDrivingCommunication.png) sends periodic reports and enters `WaitingForStatus` after a predecessor change. |
| `LongitudinalController` | The [follower controller](../diagrams/design/state-machines/stm_FollowerLongitudinalController.png) maintains the gap and uses local sensors when predecessor communication fails. |

The allocation and traceability tabs in `UC02_Analysis.drawio` connect these responsibilities to the requirements and interactions. The argument describes the intended model behaviour. Simulation is still needed to verify the implementation.

## 6. Open points

- Confirm how the simulator identifies T1 as T3's physical predecessor before the configuration update. A distance reading alone cannot identify a truck. Without a verified identity, C6 must fail.
- Include `predecessor_id` in the shared UC-03 report and show continuous distance control during departure. Waiting for UC-03 to finish before proceeding would block UC-02.
- Extend the shared follower membership diagram to acknowledge `SEPARATION_PREPARE` and show how valid and rejected updates differ. Its current `InPlatoon` transition only summarises update handling.
- Agree the remaining timing values and test delayed grants, missing reports, uncertain position, duplicate completion and missing configuration replies. Define how the driver resolves a suspended departure before another membership change.
