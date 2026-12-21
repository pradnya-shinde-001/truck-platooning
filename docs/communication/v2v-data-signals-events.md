# Data, Signals and Events for Truck Interaction

Work package: DPS – Task 1, part 1: Identify which data / signals / events are required for the interaction and communication between the trucks.

This document lists what each truck senses locally, which events drive its communication behaviour, which data is exchanged and which information each truck keeps. Use cases: UC-01 Joining a Platoon, UC-02 Leaving a Platoon, UC-03 Maintaining a Safe Distance.

## 1. Signals (local sensors and actuators – not communication)

| Signal | Source | Unit | Used by | Use case |
|---|---|---|---|---|
| currentDistance | Radar / LiDAR | m | Follower safe-distance control and local safety; copied into DISTANCE | UC-03, UC-01 |
| distanceRate | Radar, where available | m/s | Damping of the distance control (FR-09) | UC-03 |
| currentSpeed | Wheel speed sensor | m/s | Safe distance; own VEHICLE_STATUS | UC-03 |
| currentAcceleration | Drivetrain / IMU | m/s² | Own VEHICLE_STATUS | UC-03 |
| brakeActive | Brake system | Boolean | Own VEHICLE_STATUS | UC-03 |
| obstacleDetected / cutInDetected | Radar / camera, where supported | Boolean | Local safety, abort join | UC-01, UC-03 |
| acceleration (command) | Controller → drivetrain | m/s² | setAcceleration() (DPS Task 2) | UC-03 |

## 2. Events

| Event | Kind | Raised by | State machine |
|---|---|---|---|
| joinCommand, leaveCommand | Mission / driver command | Follower | B |
| joinDecision, leaveDecision | Lead driver input | Lead | A |
| manoeuvreCompleted, manoeuvreAborted | Result of a physical manoeuvre | Control behaviour (Task 2) | B |
| Reception of each message type (receiveJoinRequest, receiveMembershipUpdate, receiveVehicleStatus, …) | Message event | Receiver | A, B, C |
| after(T_ack), after(T_join_manoeuvre), after(T_update_wait) | Time events | Sender / lead / joined truck | A, B |
| after(T_ack) [no ack and retries = MAX_RETRIES] | Retransmission limit reached | Sender | A, B |
| when (tSinceValid >= T_status_max / T_status_timeout) | Change events on the status watchdog | Follower | C |
| when (no valid report for T_distance_timeout) | Change event on the distance watchdog (single reports older than T_distance_max are discarded) | Lead | A |
| predecessorAssigned, predecessorChanged, predecessorRemoved | Internal events after a membership change | B → C | C |
| shutdown | Driver / system | Any truck | A, B, C |

## 3. Exchanged data (messages)

| Message | Data carried (payload) | Sender → receiver | Use case |
|---|---|---|---|
| JOIN_REQUEST | speed | joining truck → lead | UC-01 |
| JOIN_ACCEPT | assigned position, approach target, target gap, target speed | lead → joining truck | UC-01 |
| JOIN_REJECT | reason | lead → joining truck | UC-01 |
| JOIN_COMPLETE | assigned position | joining truck → lead | UC-01 |
| LEAVE_REQUEST | – | follower → lead | UC-02 |
| LEAVE_ACCEPT | – | lead → leaving truck | UC-02 |
| LEAVE_REJECT | reason | lead → leaving truck | UC-02 |
| LEAVE_COMPLETE | – | leaving truck → lead | UC-02 |
| MEMBERSHIP_UPDATE | truck, predecessor, successor, membership version | lead → each affected follower | UC-01, UC-02 |
| MEMBERSHIP_ACK | membership version, APPLIED / REJECTED, reason | affected follower → lead | UC-01, UC-02 |
| MESSAGE_ACK | acknowledged message ID and type | receiver → sender of JOIN_* / LEAVE_* | UC-01, UC-02 |
| VEHICLE_STATUS | speed, acceleration, brake status | each truck → its immediate follower | UC-03 |
| DISTANCE | current distance, safe distance | each follower → lead | UC-03 (FR-07, NFR-05), UC-02 |

Every message carries the common envelope: message_id, message_type, platoon_id, sender_id, receiver_id, sequence_number, timestamp_ms, correlation_id, membership_version, payload (v2v-message-structure.md).

## 4. Information kept locally

### 4.1 Lead truck

| Data | Content | Updated by |
|---|---|---|
| platoonId | Platoon identifier | – (platoon exists at start) |
| Authoritative topology | Ordered list T1 … TN with predecessor / successor | addMember() on JOIN_COMPLETE, removeMember() on LEAVE_COMPLETE |
| n, n_max | Number of followers, capacity | join / leave |
| membershipVersion | Monotonically increasing version | each membership change |
| Open operation | correlation_id, state, last response sent | requests, decisions, completions |
| Update acknowledgement status | Per affected follower: pending / APPLIED / REJECTED; result CONFIRMED / REJECTED / NOT_CONFIRMED | MEMBERSHIP_ACK, retries |
| followerDistance[Ti], tSinceValid(Ti), flags | Last valid DISTANCE per follower and its watchdog | DISTANCE |
| Pending messages | Unacknowledged messages and retry counters | MESSAGE_ACK, after(T_ack) |
| Sequence counters, last accepted sequence numbers | Per channel and sender | every send / accepted message |

### 4.2 Follower truck

| Data | Content | Updated by |
|---|---|---|
| Membership configuration | platoon_id, predecessor_id, successor_id, membership_version | MEMBERSHIP_UPDATE applied |
| Membership status | Outside / joining / member / leaving | state machine B |
| Open operation | correlation_id, pending messages, retry counters | requests, MESSAGE_ACK |
| Join parameters | Approach target, target gap, target speed | JOIN_ACCEPT |
| predecessorStatus | Last valid speed, acceleration, brake status | valid VEHICLE_STATUS |
| Status watchdog | tSinceValid, validCount, last accepted sequence number | state machine C |
| Local measurements | currentDistance, distanceRate, currentSpeed, safeDistance | every control cycle |

## 5. Dependency on other trucks

| Function | Needs information from other trucks? | Without it |
|---|---|---|
| Keeping the safe distance | No: currentDistance, distanceRate, currentSpeed are local | Works with local sensors; control behaviour becomes conservative (Task 2) |
| Reacting early to predecessor braking | Yes: VEHICLE_STATUS | Reaction only when the radar sees the gap shrinking |
| Joining and leaving | Yes: lead's decision and membership update | Operation not possible or not confirmed; the truck keeps its current state |
| Lead's view of the platoon | Yes: DISTANCE from every follower | Follower flagged; membership changes blocked |
| Emergency braking | No: decided locally | Always available |

Design rule: safety never depends on communication; efficiency and membership do.
