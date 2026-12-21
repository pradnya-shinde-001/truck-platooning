# Communication Timeout and Failure Detection

## 1. Objective

This document specifies the timing parameters, how missing and delayed messages are detected, and how communication recovers. Communication failure is a supporting exceptional behaviour of UC-03 Maintaining a Safe Distance, not a separate use case. The control reaction to it (local-sensor-only control, emergency braking, safe stop) belongs to DPS Task 2.

## 2. Timing parameters

Every value is a configurable simulation parameter. None is a validated safety limit. Values marked "starting value" are the initial settings for the simulation.

| Parameter | Meaning | Value | Status |
|---|---|---:|---|
| T_status_period | Send period of VEHICLE_STATUS | 10 ms | Starting value; 100 ms to be compared in tests |
| T_status_max | Maximum accepted age of a VEHICLE_STATUS; also the "delayed" threshold | 30 ms | Starting value |
| T_status_timeout | No valid VEHICLE_STATUS for this time → communication lost | 50 ms | Starting value |
| N_recovery | Consecutive valid VEHICLE_STATUS needed for recovery | 3 | Starting value |
| T_distance_period | Send period of DISTANCE | one control cycle (100 ms) | From activity Maintaining a Safe Distance |
| T_distance_max | Maximum accepted age of a single DISTANCE report | open; must be < T_distance_timeout | To be set |
| T_distance_timeout | Ttimeout of NFR-05: no valid DISTANCE from a follower for this time → report stream missing, follower flagged | open; must be > T_distance_period | Requirement NFR-05, value not set |
| T_membership_msg_max | Maximum accepted age of membership messages and acknowledgements | open; must be > MAX_RETRIES × T_ack | To be set |
| T_ack | Wait for MESSAGE_ACK / MEMBERSHIP_ACK before retransmitting | 100 ms (starting value) | To be validated |
| MAX_RETRIES | Retransmissions before giving up | 3 (starting value) | To be validated |
| T_join_manoeuvre | Time the lead waits for JOIN_COMPLETE after JOIN_ACCEPT | open | Activity Joining a Platoon ([Timeout / Cut-in]) |
| T_update_wait | Time a physically joined truck waits for its first MEMBERSHIP_UPDATE after sending JOIN_COMPLETE | open; must be > (MAX_RETRIES + 1) × T_ack so the lead's retries can still arrive | To be set |

T_distance_max and T_distance_timeout answer two different questions. T_distance_max decides whether one report is still fresh enough to be used (check C8). T_distance_timeout decides when the stream of reports from a follower counts as missing. A report older than T_distance_max is discarded and does not reset the watchdog.

VEHICLE_STATUS, DISTANCE and membership messages deliberately have separate freshness limits: the status link needs very fresh data, while a membership message may legitimately be retransmitted several times.

## 3. Status watchdog (follower, VEHICLE_STATUS)

Each follower monitors the link from its immediate predecessor.

- tSinceValid = now − local reception time of the last valid VEHICLE_STATUS.
- Reset only by a message that passes all checks (message-validation-and-ordering.md).
- Started when a MEMBERSHIP_UPDATE with a new predecessor_id has been applied.

| Condition | State (stm FollowerDrivingCommunication) | Reaction |
|---|---|---|
| Valid status within T_status_max | NormalCommunication | Predecessor status is available to the controller |
| tSinceValid ≥ T_status_max | StatusDelayed | Controller is told the status is delayed (last valid status may still be used) |
| tSinceValid ≥ T_status_timeout | CommunicationLost | Controller is told communication is lost; it uses local sensors only (Task 2) |
| First valid status after loss | Recovering, validCount := 1 | – |
| validCount ≥ N_recovery | NormalCommunication | Controller is told communication is restored |
| Invalid status or new timeout during recovery | CommunicationLost, validCount := 0 | – |

The follower never keeps using the predecessor's last speed after T_status_timeout, because it is outdated.

## 4. Distance-report watchdog (lead, DISTANCE, NFR-05)

- The lead keeps tSinceValid(Ti) for every follower Ti.
- Only a report that passes all checks, including age ≤ T_distance_max, resets tSinceValid(Ti).
- tSinceValid(Ti) ≥ T_distance_timeout → Ti is flagged, the lead driver is alerted and region DistanceSupervision of stm LeadTruckMembershipCommunication enters DistanceReportMissing.
- While a follower is flagged (guard reportMissing), new JOIN_REQUEST / LEAVE_REQUEST and requests still waiting for the driver's decision are answered with JOIN_REJECT / LEAVE_REJECT(COMMUNICATION_ERROR). A join that was already accepted continues. A running departure supervision is suspended (activity Leaving a Platoon: "Suspend departure; retain safety control") and resumed after recovery.
- A flagged follower counts as recovered after N_recovery consecutive valid reports. When all flagged followers have recovered, the lead returns to DistanceReportsValid.

The lead never brakes the followers. Each follower handles its own safety locally.

## 5. Acknowledgement timeouts (membership)

- No MESSAGE_ACK within T_ack → retransmit the same message, at most MAX_RETRIES times.
- No MEMBERSHIP_ACK from an affected follower within T_ack → retransmit the same MEMBERSHIP_UPDATE to that follower only; after MAX_RETRIES the update is recorded NOT_CONFIRMED.
- Details and duplicate handling: message-validation-and-ordering.md, sections 5 and 6.

## 6. Failure during a membership operation

| Situation | Behaviour |
|---|---|
| Join manoeuvre times out or a vehicle cuts in | Joining truck aborts, restores a safe gap and stays outside; the lead cancels the pending join after T_join_manoeuvre |
| No MESSAGE_ACK for JOIN_COMPLETE after MAX_RETRIES, or no MEMBERSHIP_UPDATE within T_update_wait | The truck is physically joined but not confirmed. It goes to MembershipUnresolved, never back to Outside on its own: the driver is notified and the control behaviour keeps the safe gap with local sensors only. A late valid MEMBERSHIP_UPDATE still makes it a member; otherwise the driver commands a separation and the truck becomes Outside once it has physically separated |
| DISTANCE missing before the lead's decision | Pending join or leave is rejected with reason COMMUNICATION_ERROR |
| DISTANCE missing after JOIN_ACCEPT | The join continues (the joining truck already drives on local sensors); only new requests are blocked |
| DISTANCE missing during a departure | Lead suspends the departure supervision and alerts the driver; supervision resumes when all flagged followers have recovered; the leaving truck keeps its local safety control |
| No MESSAGE_ACK for LEAVE_COMPLETE after MAX_RETRIES | The truck has physically left: it goes to Outside and the driver is notified that the lead did not confirm. It never becomes a member again |
| MEMBERSHIP_ACK missing | Update recorded NOT_CONFIRMED; the physical join or departure is not reversed |

## 7. Time and clocks

- Timeouts use the receiver's own clock. tSinceValid is measured from the local reception time with a monotonic clock, so clock offsets between trucks do not affect failure detection.
- Message age uses the sender's timestamp. The age check compares timestamp_ms with the receiver's clock and therefore needs a common time base. In the simulation all trucks share one simulation clock. A real system would need synchronised clocks (e.g. GNSS time, Cristian or Berkeley synchronisation), and the remaining skew would reduce the usable age budget.
- Ordering uses sequence numbers. Each link has one sender that numbers its own messages, so Lamport or vector clocks are not needed. Membership changes are ordered by the lead's membership_version.
- Global view. The lead's view of the platoon is at least one DISTANCE period old and never exactly consistent. Therefore every safety decision is taken locally by the follower.

## 8. Acceptance criteria

- Freshness limits are separate for status, distance and membership messages.
- Only valid messages reset a watchdog.
- Missing status leads to delayed and then lost communication; recovery needs N_recovery consecutive valid messages.
- Missing distance reports are detected by the lead (NFR-05).
- Missing acknowledgements lead to bounded retransmission and a recorded result.
- All timing values are labelled as simulation parameters.
