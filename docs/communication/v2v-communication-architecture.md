# V2V Communication Architecture

Project: Truck Platooning
Work package: DPS – Task 1
Parent Issue: #21 – Specify V2V Communication Protocol

## 1. Objective

Define the communication architecture between the lead truck and the follower trucks so that it supports the three use cases of the system:

| Use case | Communication needed | Requirements |
|---|---|---|
| UC-01 Joining a Platoon | Join request / response handshake between the joining truck and the lead truck | FR-01, FR-02, FR-03 |
| UC-02 Leaving a Platoon | Leave request / response handshake, separation supervision, membership update of affected trucks | FR-04, FR-05, FR-06 |
| UC-03 Maintaining a Safe Distance | Periodic vehicle status from the predecessor, periodic distance report to the lead truck, communication failure handling | FR-07 – FR-10, NFR-04, NFR-05 |

Communication failure is not a use case of its own. It is an exceptional behaviour of UC-03: when V2V messages stop, the follower keeps the safe distance with local sensors and brakes if there is a collision risk (control reaction specified in DPS Task 2).

## 2. Scope and system assumptions

The platoon already exists when the system starts. Platoon creation, leader departure and leader election are out of scope.

| # | Assumption | Status |
|---|---|---|
| A1 | Exactly one lead truck T0, driven manually by a human driver | Agreed |
| A2 | N autonomous follower trucks T1 … TN, N ≥ 1; total trucks = 1 + N | Agreed |
| A3 | The lead truck is permanent | Agreed |
| A4 | A new follower always joins at the rear; joining in the middle is not supported | Agreed |
| A5 | Any follower can request to leave; the lead accepts or rejects the request | Agreed |
| A6 | The lead coordinates all membership changes | Agreed |
| A7 | Each truck sends its own driving status to its immediate follower | Agreed |
| A8 | Each follower measures the distance to the vehicle ahead with its own sensors | Agreed |
| A9 | Local safety monitoring does not depend entirely on V2V communication | Agreed |
| A10 | The lead may refuse a join while n ≥ n_max | Agreed (activity diagram Joining a Platoon) |

Example, T4 joins at the rear:

Before: T0 (Lead) -> T1 -> T2 -> T3  
After:  T0 (Lead) -> T1 -> T2 -> T3 -> T4  

## 3. Communication architecture

The architecture separates two logical communication responsibilities and keeps local sensing apart from communication.

### 3.1 Membership communication (event-driven, lead-coordinated)

Used for:

- join requests and decisions,
- leave requests and decisions,
- physical join / leave completion notifications,
- membership topology updates (predecessor / successor),
- membership acknowledgements.

| Message | Sender → receiver |
|---|---|
| JOIN_REQUEST | joining truck → lead |
| JOIN_ACCEPT, JOIN_REJECT | lead → joining truck |
| JOIN_COMPLETE | joining truck → lead |
| LEAVE_REQUEST | follower → lead |
| LEAVE_ACCEPT, LEAVE_REJECT | lead → leaving truck |
| LEAVE_COMPLETE | leaving truck → lead |
| MEMBERSHIP_UPDATE | lead → each affected follower |
| MEMBERSHIP_ACK | affected follower → lead |
| MESSAGE_ACK | receiver → sender of an event-driven message |

MESSAGE_ACK confirms that a message was received. MEMBERSHIP_ACK confirms that a new membership configuration was applied (or rejected). Details: v2v-message-structure.md.

### 3.2 Driving-status communication (periodic, chain-based)

T0 -> T1 -> T2 -> T3 -> ... -> TN  

- Each truck sends its own VEHICLE_STATUS (speed, acceleration, brake status) to its immediate follower.
- The last follower TN sends no VEHICLE_STATUS, because it has no follower.
- VEHICLE_STATUS is not acknowledged individually. A lost message is replaced by the next one; longer gaps are handled by the timeout (communication-timeout-and-failure-detection.md).

### 3.3 Distance reporting to the lead (periodic, follower → lead)

Each follower sends a DISTANCE report (current distance, required safe distance) to the lead truck.

This message is kept because it is required:

- FR-07 – "… report the measured distance and the required safe distance to the lead truck."
- NFR-05 – "The lead truck shall detect the absence of valid distance reports from a follower within Ttimeout ms of the last valid message."
- Activity Maintaining a Safe Distance – action "Send DISTANCE to lead truck".
- Activity Leaving a Platoon – guard "DISTANCE received AND messageAge ≤ T_timeout" before a separation step.

DISTANCE is used only for monitoring by the lead and for supervising separation during a leave. It is never used for a follower's own distance control. No further monitoring messages are defined, because no requirement asks for them.

### 3.4 Local sensing (no communication)

Each follower measures with its own sensors:

| Measurement | Sensor | Used for |
|---|---|---|
| Distance to the preceding vehicle | Radar / LiDAR | Safe-distance control, local safety monitoring |
| Distance rate (relative speed) | Radar, where available | Damping of the distance control (FR-09) |
| Own speed | Wheel speed sensor | Safe distance minDistance + timeGap × currentSpeed |
| Obstacles / cut-in | Radar / camera, where supported | Local safety monitoring, abort join |

Local measurement vs exchanged data:

| | Local measurement | Exchanged data |
|---|---|---|
| Distance to vehicle ahead | Measured by the follower, used directly for control | Copied into DISTANCE only to inform the lead |
| Predecessor speed, acceleration, brake status | Not measurable locally (speed only indirectly via distance rate) | Received in VEHICLE_STATUS |

## 4. Timing parameters

All timing values are configurable simulation parameters. None of them is a validated safety limit. The full parameter list with the meaning of each one is in communication-timeout-and-failure-detection.md, section 2.

| Parameter | Meaning | Value | Origin |
|---|---|---:|---|
| T_status_period | VEHICLE_STATUS send period | 10 ms | Starting value |
| T_status_max | Maximum accepted age of a VEHICLE_STATUS | 30 ms | Starting value |
| T_status_timeout | No valid VEHICLE_STATUS → communication lost | 50 ms | Starting value |
| N_recovery | Consecutive valid messages for recovery | 3 | Starting value |
| T_distance_period | DISTANCE report period | one control cycle (100 ms) | Activity Maintaining a Safe Distance |
| T_distance_max | Maximum accepted age of a single DISTANCE report | open, must be < T_distance_timeout | To be set |
| T_distance_timeout | Ttimeout of NFR-05: no valid report for this time → report stream missing | open, must be > T_distance_period | Requirement NFR-05 (value not set) |
| T_membership_msg_max | Maximum accepted age of a membership message | open | To be set |
| T_ack | Wait for MESSAGE_ACK / MEMBERSHIP_ACK before a retransmission | 100 ms (starting value) | To be validated |
| MAX_RETRIES | Retransmissions before giving up | 3 (starting value) | To be validated |
| T_join_manoeuvre | Time allowed for the physical joining manoeuvre | open | Activity Joining a Platoon ([Timeout / Cut-in]) |
| T_update_wait | Time a joined truck waits for its first MEMBERSHIP_UPDATE | open | To be set |

## 5. Protocol per use case

### 5.1 UC-01 Joining a Platoon

Example: T4 joins after T3. Before: T0 -> T1 -> T2 -> T3, membership version 1.

| Step | Sender → receiver | Message / action |
|---:|---|---|
| 1 | T4 → T0 | JOIN_REQUEST |
| 2 | T0 → T4 | MESSAGE_ACK (for JOIN_REQUEST) |
| 3 | T0 | Validates the request and checks the capacity condition n < n_max |
| 4 | T0 | Lead driver approval is obtained |
| 5 | T0 → T4 | JOIN_ACCEPT or JOIN_REJECT |
| 6 | T4 → T0 | MESSAGE_ACK (for the decision) |
| 7 | – | If rejected: T4 stays outside the platoon. End |
| 8 | T4 | If accepted: T4 performs the physical joining manoeuvre behind T3 (local sensors only; no VEHICLE_STATUS link yet) |
| 9 | T4 → T0 | JOIN_COMPLETE after successful physical joining |
| 10 | T0 → T4 | MESSAGE_ACK (for JOIN_COMPLETE) |
| 11 | T0 | Adds T4 to the authoritative membership list, n := n + 1, membership_version := 2 |
| 12 | T0 → T3, T4 | MEMBERSHIP_UPDATE to both affected followers |
| 13 | T3, T4 | Apply their configuration |
| 14 | T3, T4 → T0 | MEMBERSHIP_ACK with APPLIED or REJECTED |
| 15 | T0 | Marks version 2 as fully confirmed only after both acknowledgements |

Configuration sent in step 12 (both with membership_version = 2):

| Receiver | predecessor_id | successor_id |
|---|---|---|
| T3 | T2 | T4 |
| T4 | T3 | null |

Physical joining (step 9) and logical membership confirmation (step 15) are separate events. T4 is not a confirmed member directly after JOIN_COMPLETE. T3 starts sending VEHICLE_STATUS to T4 once it has applied successor_id = T4.

If the manoeuvre fails (timeout or cut-in, activity Joining a Platoon), T4 aborts, restores a safe gap and stays outside. The lead cancels the pending join after T_join_manoeuvre.

### 5.2 UC-02 Leaving a Platoon

Example: T2 leaves. Before: T0 -> T1 -> T2 -> T3, version 2. After: T0 -> T1 -> T3, version 3.

| Step | Sender → receiver | Message / action |
|---:|---|---|
| 1 | T2 → T0 | LEAVE_REQUEST |
| 2 | T0 → T2 | MESSAGE_ACK |
| 3 | T0 | Checks the departure conditions (T2 is a member, valid DISTANCE reports, no communication error) and obtains the lead driver's approval |
| 4 | T0 → T2 | LEAVE_ACCEPT or LEAVE_REJECT |
| 5 | T2 → T0 | MESSAGE_ACK (for the decision) |
| 6 | – | If rejected: T2 stays in the platoon. End |
| 7 | T2 | If accepted: T2 performs the safe departure manoeuvre. T0 supervises the separation with the DISTANCE reports (activity Leaving a Platoon) |
| 8 | T2 → T0 | LEAVE_COMPLETE after successful physical departure |
| 9 | T0 → T2 | MESSAGE_ACK (for LEAVE_COMPLETE) |
| 10 | T0 | Removes T2 from the authoritative membership list, n := n − 1, membership_version := 3 |
| 11 | T0 → T1, T3 | MEMBERSHIP_UPDATE to every remaining follower whose predecessor or successor changed |
| 12 | T1, T3 | Apply the update |
| 13 | T1, T3 → T0 | MEMBERSHIP_ACK |
| 14 | T0 | Marks version 3 as confirmed only after all required acknowledgements |

Recipients of MEMBERSHIP_UPDATE after a leave:

| Who leaves | Recipients | New configuration |
|---|---|---|
| A middle follower (T2 of T1–T2–T3) | predecessor T1, successor T3 | T1: successor_id = T3; T3: predecessor_id = T1 |
| The first follower T1 | its successor, if it exists | successor: predecessor_id = T0 |
| The last follower TN | its predecessor, if it exists and is a follower | predecessor: successor_id = null |
| The only follower | none | – (the lead updates its own topology only) |

The lead truck T0 is never a recipient. It keeps the authoritative topology itself. If T1 leaves, T0 starts sending VEHICLE_STATUS to the new first follower from its own topology.

### 5.3 UC-03 Maintaining a Safe Distance

Normal flow (activity Maintaining a Safe Distance): each follower reads radar distance, distance rate and own speed, computes safeDistance = minDistance + timeGap × currentSpeed, computes and limits the acceleration and sends it to the truck. Once per control cycle it sends DISTANCE to the lead (FR-07). It receives VEHICLE_STATUS from its predecessor and sends its own VEHICLE_STATUS to its successor, if one exists. Distance control starts when the truck is accepted into the platoon and stops when it leaves (FR-10).

Exception flow, communication failure (not a separate use case):

1. No valid VEHICLE_STATUS for T_status_max → status delayed.
2. No valid VEHICLE_STATUS for T_status_timeout → communication lost; the control behaviour is notified.
3. The control behaviour switches to local-sensor-only operation and brakes on collision risk (DPS Task 2).
4. N_recovery consecutive valid messages → normal communication again.

On the lead side, a follower whose DISTANCE reports are missing for T_distance_timeout is flagged (NFR-05). While a follower is flagged, the lead rejects new join and leave requests and suspends a running departure supervision.

## 6. Further design assumptions

In addition to section 2:

| # | Assumption | Status |
|---|---|---|
| D1 | Every follower has exactly one immediate predecessor | Agreed |
| D2 | All trucks share a common simulation time reference | Agreed |
| D3 | Local safety decisions are always possible without V2V communication | Agreed |
| D4 | The lead holds the authoritative membership list and membership_version | Agreed |
| D5 | During the joining manoeuvre the joining truck uses only local sensors; its VEHICLE_STATUS link starts after MEMBERSHIP_UPDATE | Follows from the join order |

## 7. Open points

See communication-state-machines.md, section 8, for the full list of open points and conflicts with other artifacts.
