# V2V Message Structure

## 1. Purpose

This document defines every message exchanged between the trucks for the use cases UC-01 Joining a Platoon, UC-02 Leaving a Platoon and UC-03 Maintaining a Safe Distance: the message catalogue, the common envelope, the payload of each message type and JSON examples. The order in which the messages are exchanged is specified in v2v-communication-architecture.md, section 5. Validation rules are in message-validation-and-ordering.md.

JSON is used as the message representation in the simulation.

## 2. Message catalogue

### 2.1 Membership messages (event-driven)

| Message | Sender | Receiver | Purpose | Acknowledged by |
|---|---|---|---|---|
| JOIN_REQUEST | Joining truck | Lead | Request to join | MESSAGE_ACK |
| JOIN_ACCEPT | Lead | Joining truck | Approve joining | MESSAGE_ACK |
| JOIN_REJECT | Lead | Joining truck | Reject joining | MESSAGE_ACK |
| JOIN_COMPLETE | Joining truck | Lead | Report physical joining completion | MESSAGE_ACK |
| LEAVE_REQUEST | Follower | Lead | Request to leave | MESSAGE_ACK |
| LEAVE_ACCEPT | Lead | Leaving truck | Approve departure | MESSAGE_ACK |
| LEAVE_REJECT | Lead | Leaving truck | Reject departure | MESSAGE_ACK |
| LEAVE_COMPLETE | Leaving truck | Lead | Report physical departure completion | MESSAGE_ACK |
| MEMBERSHIP_UPDATE | Lead | Each affected follower | Update predecessor / successor configuration | MEMBERSHIP_ACK |
| MEMBERSHIP_ACK | Affected follower | Lead | Confirm that the update was applied or rejected | – |

### 2.2 General acknowledgement

| Message | Sender | Receiver | Purpose |
|---|---|---|---|
| MESSAGE_ACK | Receiver of an event-driven message | Its sender | Confirm receipt of JOIN_* and LEAVE_* messages |

MESSAGE_ACK only says "the message arrived". MEMBERSHIP_ACK says "the new membership configuration was applied" (APPLIED) or "could not be applied" (REJECTED). MEMBERSHIP_UPDATE is confirmed by MEMBERSHIP_ACK only, not additionally by MESSAGE_ACK. Acknowledgements are never acknowledged themselves.

### 2.3 Driving messages (periodic)

| Message | Sender | Receiver | Purpose | Acknowledged |
|---|---|---|---|---|
| VEHICLE_STATUS | Each truck that has a successor | Its immediate follower | Own speed, acceleration and brake status | No |
| DISTANCE | Each follower | Lead | Measured and required safe distance for monitoring (FR-07, NFR-05) and departure supervision | No |

Periodic messages are not acknowledged: the next message replaces a lost one and longer gaps are detected by timeouts.

## 3. Common envelope

Every message uses the same envelope.

| Field | Type | Required | Description |
|---|---|---|---|
| message_id | String | always | Unique per message: <sender_id>-<channel>-<sequence_number>, channel M (membership and acknowledgements), S (VEHICLE_STATUS), D (DISTANCE). A retransmission keeps the original message_id |
| message_type | String | always | One of the types in section 2 |
| platoon_id | String | always | Platoon identifier, e.g. P01. A joining truck uses the platoon ID it wants to join |
| sender_id | String | always | Sending truck, e.g. T4 |
| receiver_id | String | always | Receiving truck, e.g. T0 |
| sequence_number | Integer ≥ 1 | always | Counter of the sender, separate per channel, +1 for every new message. A retransmission keeps the original number |
| timestamp_ms | Integer ≥ 0 | always | Simulation time when the message was first created, in ms |
| correlation_id | String or null | event-driven messages | Identifies one join or leave operation, e.g. OP-JOIN-T4-001. Created by the requesting truck in JOIN_REQUEST / LEAVE_REQUEST and copied into every later message of the same operation (decision, completion, acknowledgements, membership updates). null for VEHICLE_STATUS and DISTANCE |
| membership_version | Integer or null | where applicable | Membership version the sender currently holds. null for a truck that is not yet a member |
| payload | Object | always | Type-specific content (section 4). {} if empty |

## 4. Payloads

### 4.1 JOIN_REQUEST

| Field | Type | Unit | Description |
|---|---|---|---|
| speed_mps | Number ≥ 0 | m/s | Current speed of the joining truck |

### 4.2 JOIN_ACCEPT

From the activity Joining a Platoon ("Assign Rear Position, Target Gap & Speed").

| Field | Type | Unit | Description |
|---|---|---|---|
| assigned_position | Integer ≥ 1 | – | Rear position N + 1 |
| approach_target_id | String | – | Current last follower that the joining truck approaches (becomes its predecessor after the update) |
| target_gap_m | Number > 0 | m | Target gap behind the approach target |
| target_speed_mps | Number ≥ 0 | m/s | Target platoon speed |

### 4.3 JOIN_REJECT, LEAVE_REJECT

| Field | Type | Description |
|---|---|---|
| reason | String | PLATOON_FULL (n ≥ n_max), DRIVER_REJECTED, NOT_A_MEMBER, DEPARTURE_CONDITIONS_NOT_MET, COMMUNICATION_ERROR, INVALID_REQUEST, OPERATION_IN_PROGRESS (another join or leave is still open; only one membership change at a time) |

### 4.4 JOIN_COMPLETE

| Field | Type | Description |
|---|---|---|
| assigned_position | Integer ≥ 1 | Position at which the truck has physically joined |

### 4.5 LEAVE_REQUEST, LEAVE_ACCEPT, LEAVE_COMPLETE

Empty payload {}. Sender, receiver and operation are identified by the envelope.

### 4.6 MEMBERSHIP_UPDATE

One message per affected follower.

| Field | Type | Description |
|---|---|---|
| truck_id | String | Follower this configuration is for (equals receiver_id) |
| predecessor_id | String or null | New immediate predecessor (T0 for the first follower) |
| successor_id | String or null | New immediate follower; null for the last follower |
| membership_version | Integer ≥ 1 | New membership version; equal to the envelope's membership_version |

### 4.7 MEMBERSHIP_ACK

| Field | Type | Description |
|---|---|---|
| membership_version | Integer ≥ 1 | Version this acknowledgement refers to |
| status | String | APPLIED or REJECTED |
| reason | String or null | Why the update was rejected (OLDER_VERSION, INVALID_CONFIGURATION, WRONG_RECEIVER); null if applied |

The operation is correlated through the envelope's correlation_id, which is copied from the MEMBERSHIP_UPDATE.

The payload membership_version is always the version of the update being answered. The envelope membership_version is the version the follower holds after processing it. Both are equal for APPLIED and for a repeated acknowledgement of a duplicate. For REJECTED with OLDER_VERSION the envelope shows the follower's newer stored version, which tells the lead why the update was refused.

### 4.8 MESSAGE_ACK

| Field | Type | Description |
|---|---|---|
| acked_message_id | String | message_id of the received message |
| acked_message_type | String | message_type of the received message |

### 4.9 VEHICLE_STATUS

| Field | Type | Unit | Description |
|---|---|---|---|
| speed_mps | Number ≥ 0 | m/s | Current speed |
| acceleration_mps2 | Number | m/s² | Current acceleration (negative when braking) |
| brake_status | Boolean | – | Brakes active |

### 4.10 DISTANCE

From the activity Maintaining a Safe Distance (DISTANCE = truck_id, currentDistance, safeDistance). The truck ID is carried by sender_id.

| Field | Type | Unit | Description |
|---|---|---|---|
| current_distance_m | Number ≥ 0 | m | Locally measured distance to the predecessor |
| safe_distance_m | Number ≥ 0 | m | minDistance + timeGap × currentSpeed |

## 5. Sending rules

| Message | Sent when | Expected answer | If the answer is missing |
|---|---|---|---|
| JOIN_REQUEST | Joining truck decides to join | MESSAGE_ACK, then JOIN_ACCEPT / JOIN_REJECT | Retransmit after T_ack, at most MAX_RETRIES; then stay outside |
| JOIN_ACCEPT, JOIN_REJECT | Lead decision | MESSAGE_ACK | Retransmit after T_ack, at most MAX_RETRIES |
| JOIN_COMPLETE | Physical joining finished | MESSAGE_ACK, then MEMBERSHIP_UPDATE | Retransmit after T_ack, at most MAX_RETRIES; then (or after T_update_wait without update) membership unresolved, driver notified; the truck does not return to outside on its own |
| LEAVE_REQUEST | Follower decides to leave | MESSAGE_ACK, then LEAVE_ACCEPT / LEAVE_REJECT | Retransmit after T_ack, at most MAX_RETRIES; then stay in the platoon |
| LEAVE_ACCEPT, LEAVE_REJECT | Lead decision | MESSAGE_ACK | Retransmit after T_ack, at most MAX_RETRIES |
| LEAVE_COMPLETE | Physical departure finished | MESSAGE_ACK | Retransmit after T_ack, at most MAX_RETRIES; then outside, driver notified that the lead did not confirm |
| MEMBERSHIP_UPDATE | After the lead processed JOIN_COMPLETE / LEAVE_COMPLETE | MEMBERSHIP_ACK from every affected follower | Retransmit to the silent followers only, same version and correlation; after MAX_RETRIES the update is recorded NOT_CONFIRMED |
| MEMBERSHIP_ACK, MESSAGE_ACK | On reception of the acknowledged message (also of a duplicate) | – | – |
| VEHICLE_STATUS | Every T_status_period, only if the sender has a successor | – | Receiver timeout |
| DISTANCE | Once per control cycle (T_distance_period) | – | Lead timeout (NFR-05) |

Reliability rules (retransmission, duplicates, membership version) are specified in message-validation-and-ordering.md, sections 5 and 6.

## 6. Membership version

- The lead keeps a monotonically increasing membership_version. Example: initial topology 1, T4 joins → 2, T2 leaves → 3.
- The version changes only when the lead changes its authoritative membership list (after JOIN_COMPLETE or LEAVE_COMPLETE).
- Every follower stores the last version it applied.

## 7. JSON examples

The examples follow one timeline: T4 joins (version 1 → 2), later T2 leaves (version 2 → 3). Values are illustrative.

### 7.1 JOIN_REQUEST

T4 asks T0 to join. T4 is not a member yet, so it has no membership version.

```json
{
  "message_id": "T4-M-1",
  "message_type": "JOIN_REQUEST",
  "platoon_id": "P01",
  "sender_id": "T4",
  "receiver_id": "T0",
  "sequence_number": 1,
  "timestamp_ms": 100000,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": null,
  "payload": {
    "speed_mps": 21.5
  }
}
```

### 7.2 JOIN_ACCEPT

T0 accepts T4 at the rear, behind T3.

```json
{
  "message_id": "T0-M-57",
  "message_type": "JOIN_ACCEPT",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T4",
  "sequence_number": 57,
  "timestamp_ms": 100420,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 1,
  "payload": {
    "assigned_position": 4,
    "approach_target_id": "T3",
    "target_gap_m": 20.0,
    "target_speed_mps": 22.0
  }
}
```

### 7.3 JOIN_REJECT

Alternative decision: T0 rejects T4.

```json
{
  "message_id": "T0-M-57",
  "message_type": "JOIN_REJECT",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T4",
  "sequence_number": 57,
  "timestamp_ms": 100420,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 1,
  "payload": {
    "reason": "DRIVER_REJECTED"
  }
}
```

### 7.4 JOIN_COMPLETE

T4 reports that the physical joining manoeuvre is complete.

```json
{
  "message_id": "T4-M-2",
  "message_type": "JOIN_COMPLETE",
  "platoon_id": "P01",
  "sender_id": "T4",
  "receiver_id": "T0",
  "sequence_number": 2,
  "timestamp_ms": 131200,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": null,
  "payload": {
    "assigned_position": 4
  }
}
```

### 7.5 LEAVE_REQUEST

T2 asks to leave (later operation, version 2).

```json
{
  "message_id": "T2-M-812",
  "message_type": "LEAVE_REQUEST",
  "platoon_id": "P01",
  "sender_id": "T2",
  "receiver_id": "T0",
  "sequence_number": 812,
  "timestamp_ms": 450000,
  "correlation_id": "OP-LEAVE-T2-001",
  "membership_version": 2,
  "payload": {}
}
```

### 7.6 LEAVE_ACCEPT

T0 accepts the departure of T2.

```json
{
  "message_id": "T0-M-91",
  "message_type": "LEAVE_ACCEPT",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T2",
  "sequence_number": 91,
  "timestamp_ms": 450380,
  "correlation_id": "OP-LEAVE-T2-001",
  "membership_version": 2,
  "payload": {}
}
```

### 7.7 LEAVE_REJECT

Alternative decision: T0 rejects the departure.

```json
{
  "message_id": "T0-M-91",
  "message_type": "LEAVE_REJECT",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T2",
  "sequence_number": 91,
  "timestamp_ms": 450380,
  "correlation_id": "OP-LEAVE-T2-001",
  "membership_version": 2,
  "payload": {
    "reason": "DEPARTURE_CONDITIONS_NOT_MET"
  }
}
```

### 7.8 LEAVE_COMPLETE

T2 reports that it has physically left the platoon.

```json
{
  "message_id": "T2-M-815",
  "message_type": "LEAVE_COMPLETE",
  "platoon_id": "P01",
  "sender_id": "T2",
  "receiver_id": "T0",
  "sequence_number": 815,
  "timestamp_ms": 478900,
  "correlation_id": "OP-LEAVE-T2-001",
  "membership_version": 2,
  "payload": {}
}
```

### 7.9 MEMBERSHIP_UPDATE

After the join of T4, T0 sends version 2 to both affected followers. First to T3, the previous last follower, which gets T4 as its new successor.

```json
{
  "message_id": "T0-M-59",
  "message_type": "MEMBERSHIP_UPDATE",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T3",
  "sequence_number": 59,
  "timestamp_ms": 131230,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 2,
  "payload": {
    "truck_id": "T3",
    "predecessor_id": "T2",
    "successor_id": "T4",
    "membership_version": 2
  }
}
```

### 7.10 MEMBERSHIP_UPDATE for the joining truck

The second update of the same operation goes to T4 itself: T3 becomes its predecessor and, as the new last follower, it has no successor. The envelope carries the new version 2 because the lead sends it; T4 stores it only after applying the update.

```json
{
  "message_id": "T0-M-60",
  "message_type": "MEMBERSHIP_UPDATE",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T4",
  "sequence_number": 60,
  "timestamp_ms": 131231,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 2,
  "payload": {
    "truck_id": "T4",
    "predecessor_id": "T3",
    "successor_id": null,
    "membership_version": 2
  }
}
```

### 7.11 MEMBERSHIP_ACK

T3 confirms that it has applied version 2.

```json
{
  "message_id": "T3-M-530",
  "message_type": "MEMBERSHIP_ACK",
  "platoon_id": "P01",
  "sender_id": "T3",
  "receiver_id": "T0",
  "sequence_number": 530,
  "timestamp_ms": 131236,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 2,
  "payload": {
    "membership_version": 2,
    "status": "APPLIED",
    "reason": null
  }
}
```

### 7.12 MESSAGE_ACK

T0 confirms receipt of T4's JOIN_COMPLETE.

```json
{
  "message_id": "T0-M-58",
  "message_type": "MESSAGE_ACK",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T4",
  "sequence_number": 58,
  "timestamp_ms": 131205,
  "correlation_id": "OP-JOIN-T4-001",
  "membership_version": 1,
  "payload": {
    "acked_message_id": "T4-M-2",
    "acked_message_type": "JOIN_COMPLETE"
  }
}
```

### 7.13 VEHICLE_STATUS

T2 sends its own status to its follower T3 (periodic, not acknowledged).

```json
{
  "message_id": "T2-S-48120",
  "message_type": "VEHICLE_STATUS",
  "platoon_id": "P01",
  "sender_id": "T2",
  "receiver_id": "T3",
  "sequence_number": 48120,
  "timestamp_ms": 200010,
  "correlation_id": null,
  "membership_version": 2,
  "payload": {
    "speed_mps": 22.0,
    "acceleration_mps2": -0.4,
    "brake_status": true
  }
}
```

### 7.14 DISTANCE

Existing message kept for FR-07 / NFR-05: T3 reports to the lead.

```json
{
  "message_id": "T3-D-4210",
  "message_type": "DISTANCE",
  "platoon_id": "P01",
  "sender_id": "T3",
  "receiver_id": "T0",
  "sequence_number": 4210,
  "timestamp_ms": 200100,
  "correlation_id": null,
  "membership_version": 2,
  "payload": {
    "current_distance_m": 49.2,
    "safe_distance_m": 49.0
  }
}
```

## 8. Acceptance criteria

- Every message of the catalogue has a sender, receiver, purpose and payload definition.
- All messages use the same envelope with sender_id and receiver_id.
- MESSAGE_ACK and MEMBERSHIP_ACK are clearly separated.
- Periodic messages are not individually acknowledged.
- Valid JSON examples are given for all 12 membership and status message types (and for the kept DISTANCE message), including the MEMBERSHIP_UPDATE for each of the two followers affected by a join.
