# Truck Platooning – Communication Protocol

## 1. Scope and communication

The platoon already exists: one manually driven lead truck (T0) and one or more autonomous follower trucks (T1…TN). Platoon creation and leader election are out of scope.

- The lead coordinates joining and leaving.
- A new follower joins at the rear.
- A follower may request to leave; the lead accepts or rejects the request.
- Each follower receives VEHICLE_STATUS from its immediate predecessor.
- Each follower uses its own sensors to maintain a safe distance. Communication is not the only source for local safety decisions.
- Followers send DISTANCE reports to the lead for monitoring and departure supervision.

## 2. Messages

| Message | Sender → receiver | Purpose / payload |
|---|---|---|
| JOIN_REQUEST | Joining truck → lead | Request to join; current speed |
| JOIN_ACCEPT | Lead → joining truck | Assigned position, predecessor, target gap and target speed |
| JOIN_REJECT | Lead → joining truck | Rejection reason |
| JOIN_COMPLETE | Joining truck → lead | Physical joining manoeuvre completed |
| LEAVE_REQUEST | Follower → lead | Request to leave |
| LEAVE_ACCEPT | Lead → follower | Permission to leave |
| LEAVE_REJECT | Lead → follower | Rejection reason |
| LEAVE_COMPLETE | Leaving truck → lead | Physical departure completed |
| PLATOON_UPDATE | Lead → affected followers | Truck ID, predecessor ID, successor ID and platoon version |
| PLATOON_ACK | Affected follower → lead | Platoon version, APPLIED or REJECTED, and reason if rejected |
| MESSAGE_ACK | Receiver → sender | Acknowledged message ID and message type |
| VEHICLE_STATUS | Each truck → immediate follower | Speed, acceleration and brake status |
| DISTANCE | Follower → lead | Current measured distance and configured safe distance |

The fields of every message are defined in section 3.

## 3. Message structure

All messages are exchanged as JSON objects. Every message consists of the common envelope and a type-specific payload.

### 3.1 Common envelope

| Field | Type | Required | Purpose |
|---|---|---|---|
| message_id | String | Mandatory | Unique ID of the message, built as sender_id-channel-sequence_number (channel M for membership messages and acknowledgements, S for VEHICLE_STATUS, D for DISTANCE). A retransmission keeps the original message_id |
| message_type | String | Mandatory | One of the message names in section 2 |
| platoon_id | String | Mandatory | Platoon the message belongs to, e.g. P01. A joining truck uses the ID of the platoon it wants to join |
| sender_id | String | Mandatory | Truck that sends the message, e.g. T4 |
| receiver_id | String | Mandatory | Truck that the message is for, e.g. T0 |
| sequence_number | Integer ≥ 1 | Mandatory | Counter of the sender, separate for each channel, increased by one for every new message. Used to detect duplicates and out-of-order messages. A retransmission keeps the original number |
| timestamp_ms | Integer ≥ 0 | Mandatory | Simulation time in ms when the message was first created. Used to detect outdated messages |
| correlation_id | String or null | Conditional: membership messages | Identifies one join or leave operation, e.g. OP-JOIN-T4-001. Created by the requesting truck in JOIN_REQUEST or LEAVE_REQUEST and copied into every later message of the same operation, including MESSAGE_ACK, PLATOON_UPDATE and PLATOON_ACK. null for VEHICLE_STATUS and DISTANCE |
| platoon_version | Integer or null | Conditional: when the sender holds a version | Platoon version the sender currently holds. null for a truck that is not yet a member. In PLATOON_UPDATE it is the new version |
| payload | Object | Mandatory | Type-specific content (section 3.2). {} if the message has no payload fields |

### 3.2 Payloads

Identity fields are not repeated in the payload when the envelope already carries them: the requesting or reporting truck is always sender_id, and the operation is always correlation_id.

Membership messages

| Message | Payload field | Type | Description |
|---|---|---|---|
| JOIN_REQUEST | speed_mps | Number ≥ 0, m/s | Current speed of the joining truck |
| JOIN_ACCEPT | truck_id | String | Accepted truck (equal to receiver_id) |
| | assigned_position | Integer ≥ 1 | Rear position N + 1 assigned to the joining truck |
| | predecessor_id | String | Current last follower that the joining truck approaches. It becomes the confirmed predecessor with the PLATOON_UPDATE |
| | target_gap_m | Number > 0, m | Target gap behind the predecessor |
| | target_speed_mps | Number ≥ 0, m/s | Target platoon speed |
| JOIN_REJECT | reason | String | PLATOON_FULL, DRIVER_REJECTED, COMMUNICATION_ERROR or OPERATION_IN_PROGRESS |
| JOIN_COMPLETE | assigned_position | Integer ≥ 1 | Position at which the truck has physically joined |
| LEAVE_REQUEST | – | – | Empty payload. The leaving truck is sender_id |
| LEAVE_ACCEPT | truck_id | String | Truck allowed to leave (equal to receiver_id) |
| LEAVE_REJECT | reason | String | NOT_A_MEMBER, DRIVER_REJECTED, DEPARTURE_CONDITIONS_NOT_MET, COMMUNICATION_ERROR or OPERATION_IN_PROGRESS |
| LEAVE_COMPLETE | – | – | Empty payload. The departed truck is sender_id |
| PLATOON_UPDATE | truck_id | String | Follower this configuration is for (equal to receiver_id) |
| | predecessor_id | String | New immediate predecessor (T0 for the first follower) |
| | successor_id | String or null | New immediate follower, null for the last follower |
| | platoon_version | Integer ≥ 1 | New platoon version, equal to the envelope platoon_version |
| PLATOON_ACK | platoon_version | Integer ≥ 1 | Version of the PLATOON_UPDATE being answered |
| | status | String | APPLIED or REJECTED |
| | reason | String or null | OLDER_VERSION or INVALID_CONFIGURATION when rejected, null when applied |
| MESSAGE_ACK | acked_message_id | String | message_id of the received message |
| | acked_message_type | String | message_type of the received message |

MESSAGE_ACK has no status field: it only confirms receipt. APPLIED or REJECTED is reported by PLATOON_ACK.

Reject reasons: PLATOON_FULL means n ≥ n_max. COMMUNICATION_ERROR means DISTANCE reports of a follower are missing. OPERATION_IN_PROGRESS means another join or leave is still open.

Driving messages

| Message | Payload field | Type | Description |
|---|---|---|---|
| VEHICLE_STATUS | speed_mps | Number ≥ 0, m/s | Current speed of the sender |
| | acceleration_mps2 | Number, m/s² | Current acceleration, negative when braking |
| | brake_status | Boolean | true when the brakes are active |
| DISTANCE | current_distance_m | Number ≥ 0, m | Distance to the predecessor measured by the follower's own sensors |
| | safe_distance_m | Number ≥ 0, m | Configured safe distance: minDistance + timeGap × currentSpeed |

The activity diagram writes DISTANCE as truck_id, currentDistance, safeDistance. In the message these are sender_id, current_distance_m and safe_distance_m.

### 3.3 Which message is acknowledged by what

| Message | Acknowledged by | Meaning of the acknowledgement |
|---|---|---|
| JOIN_REQUEST, JOIN_ACCEPT, JOIN_REJECT, JOIN_COMPLETE, LEAVE_REQUEST, LEAVE_ACCEPT, LEAVE_REJECT, LEAVE_COMPLETE | MESSAGE_ACK | The message was received |
| PLATOON_UPDATE | PLATOON_ACK from every affected follower | The configuration was applied (APPLIED) or not (REJECTED) |
| PLATOON_ACK, MESSAGE_ACK | – | Acknowledgements are not acknowledged |
| VEHICLE_STATUS, DISTANCE | – | Periodic; the next message replaces a lost one and timeouts detect longer gaps |

### 3.4 Examples

The examples follow one timeline: T4 joins a platoon T0 to T3 and the platoon version changes from 1 to 2. Values are illustrative.

JOIN_REQUEST from T4 to the lead. T4 is not a member yet, so it has no platoon version.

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
  "platoon_version": null,
  "payload": {
    "speed_mps": 21.5
  }
}
```

PLATOON_UPDATE to T3, the previous last follower, after T4 has completed the join. T3 gets T4 as its new successor. A second PLATOON_UPDATE of the same operation goes to T4 with predecessor_id T3 and successor_id null.

```json
{
  "message_id": "T0-M-59",
  "message_type": "PLATOON_UPDATE",
  "platoon_id": "P01",
  "sender_id": "T0",
  "receiver_id": "T3",
  "sequence_number": 59,
  "timestamp_ms": 131230,
  "correlation_id": "OP-JOIN-T4-001",
  "platoon_version": 2,
  "payload": {
    "truck_id": "T3",
    "predecessor_id": "T2",
    "successor_id": "T4",
    "platoon_version": 2
  }
}
```

PLATOON_ACK with APPLIED: T3 has applied version 2.

```json
{
  "message_id": "T3-M-530",
  "message_type": "PLATOON_ACK",
  "platoon_id": "P01",
  "sender_id": "T3",
  "receiver_id": "T0",
  "sequence_number": 530,
  "timestamp_ms": 131236,
  "correlation_id": "OP-JOIN-T4-001",
  "platoon_version": 2,
  "payload": {
    "platoon_version": 2,
    "status": "APPLIED",
    "reason": null
  }
}
```

PLATOON_ACK with REJECTED: a delayed copy of the update of the same operation carrying an older version (1) reaches T3, which already holds version 2. T3 does not apply it. The envelope shows the version T3 holds, the payload the version it answers.

```json
{
  "message_id": "T3-M-531",
  "message_type": "PLATOON_ACK",
  "platoon_id": "P01",
  "sender_id": "T3",
  "receiver_id": "T0",
  "sequence_number": 531,
  "timestamp_ms": 131410,
  "correlation_id": "OP-JOIN-T4-001",
  "platoon_version": 2,
  "payload": {
    "platoon_version": 1,
    "status": "REJECTED",
    "reason": "OLDER_VERSION"
  }
}
```

VEHICLE_STATUS from T2 to its immediate follower T3 (periodic, not acknowledged).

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
  "platoon_version": 2,
  "payload": {
    "speed_mps": 22.0,
    "acceleration_mps2": -0.4,
    "brake_status": true
  }
}
```

DISTANCE report from T3 to the lead (periodic, not acknowledged).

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
  "platoon_version": 2,
  "payload": {
    "current_distance_m": 49.2,
    "safe_distance_m": 49.0
  }
}
```
