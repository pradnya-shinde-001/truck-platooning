# Truck Platooning – Communication Protocol

## 1. Scope and communication

The platoon already exists: one manually driven lead truck (T0) and one or more autonomous follower trucks (T1…TN). Platoon creation and leader election are out of scope.

- The lead coordinates joining and leaving.
- A new follower joins at the rear.
- A follower may request to leave; the lead accepts or rejects the request.
- Each follower receives VEHICLE_STATUS from its immediate predecessor.
- Each follower uses its own sensors to maintain a safe distance. Communication is not the only source for local safety decisions.
- Followers send DISTANCE reports to the lead for monitoring and departure supervision.
- The lead truck is braked and accelerated by its driver. It has no automatic emergency braking.
- Emergency braking (UC04) is a local function of every follower. It uses local sensors only and needs no message and no approval from the lead.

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
| VEHICLE_STATUS | speed_mps | Number ≥ 0, m/s | Actual speed of the sender, 0 when it stands still |
| | acceleration_mps2 | Number, m/s² | Actual acceleration of the sender, not the requested one. Negative when the truck slows down |
| | brake_status | Boolean | true when the brakes are active, for normal and for emergency braking |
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

## 4. Join procedure

1. The joining truck sends JOIN_REQUEST; the lead acknowledges receipt with MESSAGE_ACK.
2. The lead checks the request (space in the platoon, valid DISTANCE reports, no other operation open) and obtains its driver's decision.
3. The lead sends JOIN_ACCEPT or JOIN_REJECT; the joining truck acknowledges the decision with MESSAGE_ACK.
4. If accepted, the truck performs the physical joining manoeuvre at the rear.
5. After the manoeuvre it sends JOIN_COMPLETE; the lead acknowledges receipt.
6. The lead adds the truck to its membership list and increments platoon_version.
7. The lead sends PLATOON_UPDATE to the joining truck and to the previous last follower.
8. Each recipient applies its new predecessor and successor and answers with PLATOON_ACK.
9. The joining truck becomes an active member only after it has applied a valid PLATOON_UPDATE. Receiving JOIN_ACCEPT, or a MESSAGE_ACK for JOIN_COMPLETE, does not make it a member.

If JOIN_COMPLETE is not acknowledged after MAX_RETRIES, or no valid PLATOON_UPDATE arrives within T_update_wait, the truck is physically joined but not confirmed (MembershipUnresolved). Its driver is notified. Distance control has not started yet, because it starts only after a valid PLATOON_UPDATE. A late valid PLATOON_UPDATE still makes it a member; otherwise the driver commands a separation. If no JOIN_COMPLETE arrives within T_join_manoeuvre, the lead closes the join and notifies its driver.

## 5. Leave procedure

1. A follower sends LEAVE_REQUEST; the lead acknowledges receipt with MESSAGE_ACK.
2. The lead checks the departure conditions (sender is a member, valid DISTANCE reports, no other operation open) and obtains its driver's decision.
3. The lead sends LEAVE_ACCEPT or LEAVE_REJECT; the follower acknowledges the decision with MESSAGE_ACK.
4. If accepted, the follower performs the departure manoeuvre while the lead supervises it with the DISTANCE reports.
5. After the departure the truck sends LEAVE_COMPLETE; the lead acknowledges receipt, removes the truck from its membership list and increments platoon_version.
6. The lead sends PLATOON_UPDATE to every remaining follower whose predecessor or successor changed.
7. Each affected follower applies its new configuration and answers with PLATOON_ACK.

A physically departed truck stays outside even if the lead has not yet received all acknowledgements. It does not wait for any PLATOON_UPDATE.

## 6. Periodic messages

- A truck sends VEHICLE_STATUS to its immediate follower every T_status_period, if it has a follower behind it.
- Each follower sends DISTANCE to the lead every T_distance_period.
- Periodic messages are not acknowledged. The next message replaces a lost one, and longer gaps are detected by the timeouts.
- Each follower controls its distance with its own sensor measurements; predecessor status is an input to its longitudinal control and supports earlier reaction, but never replaces the local measurement.
- Coordinated braking and acceleration need no message of their own. When the predecessor slows down, stops or accelerates again, the follower sees this in VEHICLE_STATUS and adapts its speed. The predecessor does not have to stop before it accelerates again.
- The protocol defines no threshold for hard braking. If a simulation needs one, it is a configurable parameter that is still to be agreed.
- There is no separate message for emergency braking. The braking truck continues to send VEHICLE_STATUS with brake_status true and its actual acceleration. For the follower this is additional information: it neither triggers emergency braking nor replaces the follower's own evaluation of the collision risk.
- Open design decision: how coordinated braking interacts with the local emergency braking of a follower, and how the other followers react to it.

## 7. Acknowledgement rules

- MESSAGE_ACK confirms receipt only. PLATOON_ACK confirms whether a follower applied the new platoon configuration (APPLIED) or not (REJECTED, with reason).
- Every affected follower must acknowledge PLATOON_UPDATE. The lead tracks each follower separately and resends only to followers whose PLATOON_ACK is missing.
- The result of an update is CONFIRMED (all APPLIED), REJECTED (at least one REJECTED, follower and reason recorded) or NOT_CONFIRMED (acknowledgements still missing after MAX_RETRIES). REJECTED and NOT_CONFIRMED are reported to the lead driver and never reverse a completed physical join or departure.
- The lead waits for MESSAGE_ACK after every JOIN_* and LEAVE_* message it sends, including JOIN_REJECT and LEAVE_REJECT, and retransmits after T_ack, at most MAX_RETRIES times.
- The lead handles one join or leave at a time. A request that arrives while another operation is open is acknowledged and rejected with OPERATION_IN_PROGRESS.
- MESSAGE_ACK and PLATOON_ACK are not acknowledged themselves.

Validation, duplicate, retransmission and version rules are in section 8; timeout values are in communication-timeout-and-failure-detection.md.

## 8. Message validation

### 8.1 Common checks

Every receiver checks every incoming message before using it. A message is used only if all checks pass. A message that fails is discarded: no stored data changes, and no watchdog or recovery count is reset. There are two exceptions: a duplicate is acknowledged again but not processed a second time, and a PLATOON_UPDATE with an older or invalid version is answered with PLATOON_ACK(REJECTED) and a reason.

| # | Check | Rule |
|---|---|---|
| C1 | Message type | message_type is one of the 13 messages in section 2 |
| C2 | Envelope fields | All envelope fields are present with the correct data type |
| C3 | Sender | sender_id is allowed to send this message type (section 8.2) |
| C4 | Receiver | receiver_id equals the receiving truck |
| C5 | Platoon ID | platoon_id equals the receiver's platoon. For JOIN_REQUEST it is the platoon the lead manages; for JOIN_ACCEPT and JOIN_REJECT it is the platoon the joining truck asked to join |
| C6 | Sequence number | Greater than the last accepted number from this sender on this channel. A retransmission (same message_id) is handled as a duplicate |
| C7 | Timestamp | timestamp_ms is not in the future |
| C8 | Message age | now − timestamp_ms ≤ T_status_max for VEHICLE_STATUS, T_distance_max for DISTANCE, T_membership_msg_max for membership messages and acknowledgements |
| C9 | Payload | All payload fields required for this message type are present (section 3.2) |
| C10 | Field values | Values are in range: speeds and distances ≥ 0, brake_status Boolean, known reason and status values, platoon_version ≥ 1 |
| C11 | Correlation ID | For membership messages, correlation_id must identify an operation known to the receiver. For messages belonging to an active operation, the operation must still be open. A MESSAGE_ACK may refer to a recently closed operation if its acked_message_id and acked_message_type match a message previously sent in that operation. Closed operation records must be retained for the acknowledgement/retransmission window. Acknowledgements do not reopen closed operations. A new JOIN_REQUEST or LEAVE_REQUEST opens a new operation. |
| C12 | Platoon version | PLATOON_UPDATE: only a valid newer platoon_version is applied |

Retransmissions keep their original timestamp_ms, so T_membership_msg_max must be longer than the time needed for all retransmissions, (1 + MAX_RETRIES) × T_ack.

### 8.2 Allowed senders and type-specific checks

| Message | Allowed sender → receiver | Additional check |
|---|---|---|
| JOIN_REQUEST | Truck that is not a member → lead | Sender is not already a member |
| JOIN_ACCEPT, JOIN_REJECT | Lead → truck with an open join operation | correlation_id matches the open JOIN_REQUEST |
| JOIN_COMPLETE | Accepted joining truck → lead | correlation_id matches the accepted join |
| LEAVE_REQUEST | Member → lead | Membership is checked by the lead as a departure condition |
| LEAVE_ACCEPT, LEAVE_REJECT | Lead → truck with an open leave operation | correlation_id matches the open LEAVE_REQUEST |
| LEAVE_COMPLETE | Accepted leaving truck → lead | correlation_id matches the accepted leave |
| PLATOON_UPDATE | Lead → follower | truck_id equals receiver_id; payload platoon_version equals the envelope platoon_version; predecessor_id and successor_id are not the receiver itself |
| PLATOON_ACK | Affected follower → lead | Sender is one of the followers that received this version |
| MESSAGE_ACK | Receiver of a membership message → its sender | acked_message_id and acked_message_type refer to a message the receiver has sent. A repeated MESSAGE_ACK changes nothing |
| VEHICLE_STATUS | Current predecessor → follower | sender_id equals the receiver's predecessor_id. Messages from an old predecessor are discarded |
| DISTANCE | Member → lead | Sender is in the lead's membership list |

### 8.3 Fault cases

| Fault | Detected by | Reaction |
|---|---|---|
| Delayed VEHICLE_STATUS or DISTANCE | C8 | Discarded; the watchdog keeps running |
| Missing VEHICLE_STATUS | No valid status within T_status_max / T_status_timeout | StatusDelayed, then CommunicationLost; the Follower Longitudinal Controller changes to CommunicationFallback (timeout document) |
| Missing DISTANCE | No valid report within T_distance_timeout | Lead flags the follower and alerts its driver |
| Missing membership message or acknowledgement | No MESSAGE_ACK or PLATOON_ACK within T_ack | Retransmission, at most MAX_RETRIES |
| Duplicated message | Same message_id as an accepted message | Acknowledged again, never processed twice (section 8.4) |
| Out-of-order or older message | C6 | Discarded; never replaces newer accepted data |
| Future-dated message | C7 | Discarded |
| Corrupted or incomplete message | C1, C2, C9, C10 | Discarded |
| Wrong sender, receiver or platoon | C3, C4, C5 | Discarded |
| Late answer to a closed operation | C11 | Discarded; never used as an answer to a new operation |
| Older or invalid PLATOON_UPDATE | C10, C12 | Not applied; PLATOON_ACK(REJECTED, OLDER_VERSION or INVALID_CONFIGURATION) |

### 8.4 Duplicates, retransmissions and versions

- A retransmission reuses the same message_id, correlation_id, sequence_number, timestamp_ms, platoon_version and payload.
- A receiver that gets a message it has already accepted sends the acknowledgement again (MESSAGE_ACK, or the previous PLATOON_ACK) and does not process it again. For a duplicate JOIN_REQUEST or LEAVE_REQUEST that is already decided, it resends its previous answer.
- A periodic message with a sequence number equal to or lower than the last accepted one is discarded.
- PLATOON_UPDATE: a valid newer version is applied (APPLIED); the same version is not applied again and the previous PLATOON_ACK is resent; an older version is rejected with OLDER_VERSION; invalid content is rejected with INVALID_CONFIGURATION.
- A discarded VEHICLE_STATUS does not change the recovery count (validCount in the Follower Longitudinal Controller). During recovery, only a missing or too old stored status resets it. This rule is to be confirmed for UC-03.
- After a new predecessor has been applied, sequence tracking for VEHICLE_STATUS restarts with the first valid message from the new predecessor.
