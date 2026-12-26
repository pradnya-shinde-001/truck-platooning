# Truck Platooning – Communication Protocol

## 1. Scope and communication

The platoon already exists: one manually driven lead truck (T0) and one or more autonomous follower trucks (T1…TN). Platoon creation and leader election are out of scope.

- The lead coordinates joining and leaving.
- A new follower joins at the rear.
- A follower may request to leave; the lead accepts or rejects the request.
- Each follower receives VEHICLE_STATUS from its immediate predecessor.
- Each follower uses its own sensors to maintain a safe distance. Communication is not the only source for local safety decisions.
- Followers send DISTANCE reports to the lead for monitoring and departure supervision.
- Emergency braking (UC04) is a local function of every follower. It uses local sensors only and needs no message and no approval from the lead.

## 2. Messages

| Message | Sender → receiver | Purpose / payload |
|---|---|---|
| JOIN_REQUEST | Joining truck → lead | Request to join; current speed |
| JOIN_ACCEPT | Lead → joining truck | Assigned position, predecessor, target gap and target speed |
| JOIN_REJECT | Lead → joining truck | Rejection reason |
| JOIN_COMPLETE | Joining truck → lead | Physical joining manoeuvre completed |
| LEAVE_REQUEST | Follower → lead | Request to leave |
| LEAVE_ACCEPT | Lead → follower | Approve supervised departure before separation |
| LEAVE_REJECT | Lead → follower | Rejection reason |
| SEPARATION_PREPARE | Lead → affected remaining followers | Initialise monitoring for the departing truck |
| SEPARATION_CONTROL | Lead → departing truck | Permit one step, hold progression or request completion reporting |
| SEPARATION_STATUS | Departing truck → lead | Report the physical result of a step |
| LEAVE_COMPLETE | Leaving truck → lead | Physical departure completed |
| PLATOON_UPDATE | Lead → affected followers | Truck ID, predecessor ID, successor ID and platoon version |
| PLATOON_ACK | Affected follower → lead | Platoon version, APPLIED or REJECTED, and reason if rejected |
| MESSAGE_ACK | Receiver → sender | Acknowledged message ID and message type |
| VEHICLE_STATUS | Each truck → immediate follower | Speed, acceleration and brake status |
| DISTANCE | Follower → lead | Measured predecessor ID, current distance and required safe distance |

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
| JOIN_REQUEST | speed_mps | Number ≥ 0, m/s | Current speed of the joining truck, 0 because trucks join at standstill |
| JOIN_ACCEPT | truck_id | String | Accepted truck (equal to receiver_id) |
| | assigned_position | Integer ≥ 1 | Rear position N + 1 assigned to the joining truck |
| | predecessor_id | String | Current last follower that the joining truck approaches. It becomes the confirmed predecessor with the PLATOON_UPDATE |
| | target_gap_m | Number > 0, m | Target gap behind the predecessor |
| | target_speed_mps | Number ≥ 0, m/s | Target platoon speed |
| JOIN_REJECT | reason | String | PLATOON_FULL, DRIVER_REJECTED, COMMUNICATION_ERROR or OPERATION_IN_PROGRESS |
| JOIN_COMPLETE | assigned_position | Integer ≥ 1 | Position at which the truck has physically joined |
| LEAVE_REQUEST | – | – | Empty payload. The leaving truck is sender_id |
| LEAVE_ACCEPT | truck_id | String | Truck authorised to enter supervised separation (equal to receiver_id) |
| LEAVE_REJECT | reason | String | NOT_A_MEMBER, DRIVER_REJECTED, DEPARTURE_CONDITIONS_NOT_MET, COMMUNICATION_ERROR or OPERATION_IN_PROGRESS |
| SEPARATION_PREPARE | departing_truck_id | String | Member leaving the platoon |
| SEPARATION_CONTROL | command | String | PROCEED, HOLD or FINISH |
| | step_id | Integer ≥ 1 | Increasing within the operation. HOLD cancels movement for this step and earlier ones. FINISH references the cleared step |
| | valid_until_ms | Integer or null | Absolute simulation deadline for PROCEED, null for HOLD and FINISH |
| SEPARATION_STATUS | step_id | Integer ≥ 1 | Step just evaluated |
| | result | String | IN_PROGRESS if still following P, CLEAR if physical clearance has been verified locally |
| LEAVE_COMPLETE | – | – | Empty payload. The sender confirms completion for this operation |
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

Reject reasons: PLATOON_FULL means n ≥ n_max. COMMUNICATION_ERROR includes missing, invalid or stale required DISTANCE evidence. OPERATION_IN_PROGRESS means another join or leave is still open.

Driving messages

| Message | Payload field | Type | Description |
|---|---|---|---|
| VEHICLE_STATUS | speed_mps | Number ≥ 0, m/s | Actual speed of the sender, 0 when it stands still |
| | acceleration_mps2 | Number, m/s² | Actual acceleration of the sender, not the requested one. Negative when the truck slows down |
| | brake_status | Boolean | true when the brakes are active, for normal and for emergency braking |
| DISTANCE | current_distance_m | Number ≥ 0, m | Distance to the predecessor measured by the follower's own sensors |
| | safe_distance_m | Number ≥ 0, m | Configured safe distance: minDistance + timeGap × currentSpeed |
| DISTANCE | predecessor_id | String | Immediate physical predecessor identified for this sample (§5.1) |

DISTANCE uses sender_id and timestamp_ms from the envelope. For this message timestamp_ms is the sampling time. Create the report at measurement and preserve that time across transmission. All followers must supply predecessor_id, including during normal driving. Legacy reports without it cannot qualify a pair.

### 3.3 Which message is acknowledged by what

| Message | Acknowledged by | Meaning of the acknowledgement |
|---|---|---|
| JOIN_REQUEST, JOIN_ACCEPT, JOIN_REJECT, JOIN_COMPLETE, LEAVE_REQUEST, LEAVE_ACCEPT, LEAVE_REJECT, LEAVE_COMPLETE | MESSAGE_ACK | The message was received |
| SEPARATION_PREPARE | MESSAGE_ACK | Receipt only. Recheck required pairs before granting motion |
| SEPARATION_CONTROL (PROCEED, HOLD) | No receipt ACK | A permission expires independently of delivery |
| SEPARATION_CONTROL (FINISH), SEPARATION_STATUS | MESSAGE_ACK | Receipt only. LEAVE_COMPLETE remains mandatory |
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
    "speed_mps": 0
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
    "predecessor_id": "T2",
    "current_distance_m": 49.2,
    "safe_distance_m": 49.0
  }
}
```

## 4. Join procedure

Trucks join at standstill.

1. The joining truck sends JOIN_REQUEST; the lead acknowledges receipt with MESSAGE_ACK.
2. The lead checks the request (space in the platoon, valid DISTANCE reports, no other operation open) and obtains its driver's decision.
3. The lead sends JOIN_ACCEPT or JOIN_REJECT; the joining truck acknowledges the decision with MESSAGE_ACK.
4. If accepted, the truck performs the physical joining manoeuvre at the rear.
5. After the manoeuvre it sends JOIN_COMPLETE; the lead acknowledges receipt.
6. The lead adds the truck to its membership list and increments platoon_version.
7. The lead sends PLATOON_UPDATE to the joining truck and to the previous last follower.
8. Each recipient applies its new predecessor and successor and answers with PLATOON_ACK.
9. The joining truck becomes an active member only after it has applied a valid PLATOON_UPDATE. Receiving JOIN_ACCEPT, or a MESSAGE_ACK for JOIN_COMPLETE, does not make it a member.

If JOIN_COMPLETE is not acknowledged after MAX_RETRIES, or no valid PLATOON_UPDATE arrives within T_update_wait, the truck is physically joined but not confirmed (MembershipUnresolved). Distance control has not started yet, because it starts only after a valid PLATOON_UPDATE. A late valid PLATOON_UPDATE still makes it a member. What happens if no valid PLATOON_UPDATE arrives is an open point of UC-01. If no JOIN_COMPLETE arrives within T_join_manoeuvre, the lead closes the join and notifies its driver.

## 5. Leave procedure (UC-02)

The lead T0 coordinates departure. The departing follower D and its immediate neighbours continue local control. The affected recipients are D’s predecessor P and successor S, excluding T0 and any absent neighbour. T0 handles its own successor change locally. Only one membership change may run at a time.

### 5.1 Required pairs and concurrent monitoring · FR-07, NFR-01, NFR-05

Maintain Safe Distance runs continuously. The lead evaluates reports by ordered pair (sender_id, predecessor_id). The first ID identifies the measuring follower. A truck’s old gap cannot establish its new gap.

| Phase | Required measurements |
|---|---|
| Request and each step while D is in line | (D, P) and, when S exists, (S, D) |
| After physical clearance | (S, P) when S exists. No new following pair for a rear departure |

P can be T0. The lead never sends a follower report to itself. Unchanged gaps remain under normal monitoring. During the accepted manoeuvre S may observe P before its configuration changes. Store this evidence separately. Never let it satisfy (S, D) or change configured links. If S switches early, withhold movement and await clearance evidence. Reject unrelated pairs, self-pairs and unidentifiable targets. Physical target identification is a simulator assumption that must be supported by the implementation.

At each decision use the newest valid sample for each required pair, all evaluated at the same simulation time. Require 0 ≤ now − timestamp_ms ≤ T_distance_max and a clear per-follower watchdog. The diagram’s T_timeout for sample age maps to T_distance_max. T_distance_timeout separately bounds silence since the last valid receipt. A different pair cannot refresh the required pair’s evidence. Each current_distance_m must be ≥ its own safe_distance_m. Never average gaps or substitute an earlier safe measurement for a newer unsafe one.

### 5.2 Request and decision · FR-04

1. D sends LEAVE_REQUEST. T0 returns MESSAGE_ACK. A valid request from a non-member receives LEAVE_REJECT(NOT_A_MEMBER). Reject a conflicting operation with OPERATION_IN_PROGRESS.
2. Identify neighbours from the current membership order. Check §5.1 before approval. Missing, stale or invalid required evidence gives COMMUNICATION_ERROR. An insufficient gap or failed departure condition gives DEPARTURE_CONDITIONS_NOT_MET. Retain the existing lead driver decision under “other departure conditions” with DRIVER_REJECTED for refusal. Recheck evidence at decision time.
3. Send exactly one decision. D acknowledges it. Rejection ends the attempt without membership changes. LEAVE_ACCEPT admits D to supervised separation. It never by itself triggers motion or removal.
4. After receipt is acknowledged, T0 sends SEPARATION_PREPARE to each affected follower. Each registers the operation and initialises local separation monitoring. Wait for all required MESSAGE_ACKs before issuing any step. The acknowledgements establish receipt only. Local control continues throughout.

### 5.3 Supervised loop · FR-05

The following messages implement the activity diagram’s actions across trucks. They are protocol design choices. All use the leave correlation_id. Periodic DISTANCE stays independent of the operation.

1. Recheck §5.1. Missing or stale required evidence after approval suspends the attempt (§5.5). With fresh reports but an unsafe gap or failed separation condition, defer movement and repeat monitoring. Never reject a previously approved departure.
2. When all guards pass, T0 sends SEPARATION_CONTROL(PROCEED) to D for one step. Start step_id at 1 and increment it for each new step. Set valid_until_ms to the earliest of now + T_step and the expiry times of all supporting measurements. Skip a grant with no time remaining. D acts once only if accepted, still following P, locally safe and before expiry. Concurrently affected members update local following control and report DISTANCE continuously. They need no movement grant. Local speed, acceleration and response constraints remain in force (NFR-02–04).
3. D ends the authorised action by expiry or earlier on a local veto or HOLD. It sends SEPARATION_STATUS for the step after assessing its physical position. IN_PROGRESS means still in formation. CLEAR requires locally verified physical separation. If position is uncertain, retain local safety control and suspend. T0 acknowledges status. No step may overlap or proceed without the previous result.
4. For IN_PROGRESS require fresh evidence for the original pairs sampled after the step result before another grant. For CLEAR permanently stop granting movement and collect fresh evidence for the remaining pair, if any, sampled after CLEAR. Allow up to T_distance_timeout for a newly required sample, without exceeding an existing watchdog or using stale evidence. With fresh but inadequate gaps keep monitoring without moving. With no successor the remaining pair test is empty, but CLEAR is still required.
5. Once CLEAR and the post-step safety check both hold, T0 sends SEPARATION_CONTROL(FINISH) for that step to D. This conveys the diagram’s successful decision across the system boundary. D accepts it only after its own CLEAR, acknowledges it, sends LEAVE_COMPLETE and transitions to independent driving safety control (FR-10). Independent protection is available from physical clearance even if communication fails. D never waits for a configuration update.

### 5.4 Membership and following relationships · FR-06

1. T0 acknowledges a valid LEAVE_COMPLETE. Only then remove D once, increment platoon_version once and update T0’s local links. Send PLATOON_UPDATE separately to each affected remaining follower. Until application use local sensors whenever the physical target differs from the configured predecessor.
2. Each recipient applies its predecessor and successor, informs active safety control, resets the driving session if its predecessor changed and replies with PLATOON_ACK. Count APPLIED once per expected sender, matching operation and current version.
3. Close successfully only when all required applications are confirmed. If there are no recipients, close immediately after the local change. There is no second LEAVE_ACCEPT.

| Original order | Departure | Required changes |
|---|---|---|
| T0, T1, T2, T3, T4 | T2 | T1 sets successor T3 and T3 sets predecessor T1. T4 receives no update |
| T0, T1, T2 | T1 | T0 sets successor T2 locally and T2 sets predecessor T0 |
| T0, T1, T2 | T2 | T1 sets successor null |
| T0, T1 | T1 | T0 clears its successor locally. No follower ACK is required. Further platoon formation is outside UC-02 |

### 5.5 Failure handling

- **Active step.** If a guard fails, T0 sends HOLD to D for that step. Cancel further progression locally and remember the cancelled ID even if HOLD arrives first. Never replay PROCEED. Expiry bounds a lost HOLD. A fresh but unsafe gap permits later reevaluation after the step result. A timeout requires suspension.
- **Unresolved departure.** On missing required evidence, manoeuvre timeout or exhausted retries before completion, stop grants, retain local safety control, alert the driver and record the unresolved operation. Keep membership and version unchanged. Watchdog recovery alone cannot resume it. Block conflicting changes until physical position and outstanding messages are reconciled. A verified truck still in formation may start a new request only after coordinated reset. A physically clear truck stays outside. Reconcile the original operation through CLEAR, fresh remaining evidence, FINISH and LEAVE_COMPLETE without repeating movement. A lost receipt ACK after removal never reverses removal.
- **Pending update.** Retry only missing recipients within §7 limits. REJECTED or NOT_CONFIRMED ends the retry round but leaves reconfiguration pending. Alert the driver, preserve accepted acknowledgements and reconcile missing responses for the same version. Accept matching late APPLIED while pending. A corrected configuration requires a newer version and fresh APPLIED responses from all affected recipients. Never roll back physical departure or repeat removal.

### 5.6 Worked example

In T0–T1–T2–T3, T2 requests departure. Before approval T0 needs T2 measuring T1 and T3 measuring T2. After T2 reports CLEAR, even a recent T3 report about T2 cannot establish the new gap. T0 needs a new T3 measurement of T1 before sending FINISH. After LEAVE_COMPLETE, T1 and T3 both receive updates. If only T1 answers APPLIED, the update stays pending and only T3 is retried.

## 6. Periodic messages

- A truck sends VEHICLE_STATUS to its immediate follower every T_status_period, if it has a follower behind it.
- Each follower sends DISTANCE to the lead every T_distance_period.
- Periodic messages are not acknowledged. The next message replaces a lost one, and longer gaps are detected by the timeouts.
- Each follower controls its distance with its own sensor measurements; predecessor status is an input to its longitudinal control and supports earlier reaction, but never replaces the local measurement.
- There is no separate message for emergency braking. The braking truck continues to send VEHICLE_STATUS with brake_status true and its actual acceleration. For the follower this is additional information: it neither triggers emergency braking nor replaces the follower's own evaluation of the collision risk.
- Open design decision: how the local emergency braking of one follower interacts with the other followers.

## 7. Acknowledgement rules

- MESSAGE_ACK confirms receipt only. PLATOON_ACK confirms whether a follower applied the new platoon configuration (APPLIED) or not (REJECTED, with reason).
- Every affected follower must acknowledge PLATOON_UPDATE. The lead tracks each follower separately and resends only to followers whose PLATOON_ACK is missing.
- The result of an update is CONFIRMED (all APPLIED), REJECTED (at least one REJECTED, follower and reason recorded) or NOT_CONFIRMED (acknowledgements still missing after MAX_RETRIES). REJECTED and NOT_CONFIRMED are reported to the lead driver and never reverse a completed physical join or departure.
- The lead waits for MESSAGE_ACK after SEPARATION_PREPARE, SEPARATION_CONTROL(FINISH) and every JOIN_* and LEAVE_* message it sends, including JOIN_REJECT and LEAVE_REJECT, and retransmits after T_ack, at most MAX_RETRIES times.
- A valid step result or LEAVE_COMPLETE may arrive ahead of a receipt ACK. Process it once under §5. A missing receipt never cancels verified progress.
- The lead handles one join or leave at a time. A request that arrives while another operation is open is acknowledged and rejected with OPERATION_IN_PROGRESS.
- MESSAGE_ACK and PLATOON_ACK are not acknowledged themselves.

Validation, duplicate, retransmission and version rules are in section 8; timeout values are in communication-timeout-and-failure-detection.md.

## 8. Message validation

### 8.1 Common checks

Every receiver checks every incoming message before using it. A message is used only if all checks pass. A message that fails is discarded: no stored data changes, and no watchdog or recovery count is reset. There are two exceptions: a duplicate requiring an acknowledgement is acknowledged again but not processed a second time, and a PLATOON_UPDATE with an older or invalid version is answered with PLATOON_ACK(REJECTED) and a reason.

| # | Check | Rule |
|---|---|---|
| C1 | Message type | message_type is one of the 16 messages in section 2 |
| C2 | Envelope fields | All envelope fields are present with the correct data type |
| C3 | Sender | sender_id is allowed to send this message type (section 8.2) |
| C4 | Receiver | receiver_id equals the receiving truck |
| C5 | Platoon ID | platoon_id equals the receiver's platoon. For LEAVE_REQUEST and its replies use the addressed platoon even when membership is disputed. For JOIN_REQUEST it is the platoon the lead manages; for JOIN_ACCEPT and JOIN_REJECT it is the platoon the joining truck asked to join |
| C6 | Sequence number | Greater than the last accepted number from this sender on this channel. A retransmission (same message_id) is handled as a duplicate |
| C7 | Timestamp | timestamp_ms is not in the future |
| C8 | Message age | now − timestamp_ms ≤ T_status_max for VEHICLE_STATUS, T_distance_max for DISTANCE, T_membership_msg_max for membership messages and acknowledgements |
| C9 | Payload | All payload fields required for this message type are present (section 3.2) |
| C10 | Field values | Values are in range: speeds and distances ≥ 0, brake_status Boolean, known reason and status values, platoon_version ≥ 1 |
| C11 | Correlation ID | A valid SEPARATION_PREPARE from the lead opens local context for an affected neighbour. A suspended operation retains context for reconciliation. SEPARATION_STATUS must match the known operation and step. For other membership messages, correlation_id must identify an operation known to the receiver. For messages belonging to an active operation, the operation must still be open. A MESSAGE_ACK may refer to a recently closed operation if its acked_message_id and acked_message_type match a message previously sent in that operation. Closed operation records must be retained for the acknowledgement/retransmission window. Acknowledgements do not reopen closed operations. A new JOIN_REQUEST or LEAVE_REQUEST opens a new operation. |
| C12 | Platoon version | PLATOON_UPDATE: only a valid newer platoon_version is applied |

Retransmissions keep their original timestamp_ms, so T_membership_msg_max must be longer than the time needed for all retransmissions, (1 + MAX_RETRIES) × T_ack.

### 8.2 Allowed senders and type-specific checks

| Message | Allowed sender → receiver | Additional check |
|---|---|---|
| JOIN_REQUEST | Truck that is not a member → lead | Sender is not already a member |
| JOIN_ACCEPT, JOIN_REJECT | Lead → truck with an open join operation | correlation_id matches the open JOIN_REQUEST |
| JOIN_COMPLETE | Accepted joining truck → lead | correlation_id matches the accepted join |
| LEAVE_REQUEST | Identifiable requesting truck → lead | Membership is checked by the lead as a departure condition |
| LEAVE_ACCEPT, LEAVE_REJECT | Lead → truck with an open leave operation | correlation_id matches the open LEAVE_REQUEST |
| SEPARATION_PREPARE | Lead → affected follower | D is a current neighbour and no conflicting operation is active |
| SEPARATION_CONTROL | Lead → D | Apply §5.3. Only D may receive FINISH |
| SEPARATION_STATUS | D → lead | Match the current issued step and accepted sender. CLEAR ends movement permission |
| LEAVE_COMPLETE | Departing truck → lead | Match D and an accepted operation for which FINISH was issued. Reconcile late completion without authorising movement |
| PLATOON_UPDATE | Lead → follower | truck_id equals receiver_id; payload platoon_version equals the envelope platoon_version; predecessor_id and successor_id are not the receiver itself |
| PLATOON_ACK | Affected follower → lead | Sender is one of the followers that received this version |
| MESSAGE_ACK | Receiver of a membership message → its sender | acked_message_id and acked_message_type refer to a message the receiver has sent. A repeated MESSAGE_ACK changes nothing |
| VEHICLE_STATUS | Current predecessor → follower | sender_id equals the receiver's predecessor_id. Messages from an old predecessor are discarded |
| DISTANCE | Member → lead | Sender is a member. Validate the observed pair under §5.1 before updating the watchdog |

### 8.3 Fault cases

| Fault | Detected by | Reaction |
|---|---|---|
| Delayed VEHICLE_STATUS or DISTANCE | C8 | Discarded; the watchdog keeps running |
| Missing VEHICLE_STATUS | No valid status within T_status_max / T_status_timeout | StatusDelayed, then CommunicationLost; the Follower Longitudinal Controller changes to CommunicationFallback (timeout document) |
| Missing DISTANCE | No valid report within T_distance_timeout | Lead flags the follower and alerts its driver |
| Missing acknowledgement for a reliable message | No MESSAGE_ACK or PLATOON_ACK within T_ack | Retransmission, at most MAX_RETRIES |
| Duplicated message | Same message_id as an accepted message | Repeat any required acknowledgement, never process twice (section 8.4) |
| Out-of-order or older message | C6 | Discarded; never replaces newer accepted data |
| Future-dated message | C7 | Discarded |
| Corrupted or incomplete message | C1, C2, C9, C10 | Discarded |
| Wrong sender, receiver or platoon | C3, C4, C5 | Discarded |
| Late answer to a closed operation | C11 | Discarded; never used as an answer to a new operation |
| Older or invalid PLATOON_UPDATE | C10, C12 | Not applied; PLATOON_ACK(REJECTED, OLDER_VERSION or INVALID_CONFIGURATION) |

### 8.4 Duplicates, retransmissions and versions

- A retransmission reuses the same message_id, correlation_id, sequence_number, timestamp_ms, platoon_version and payload.
- A receiver that gets an acknowledgement-eligible message it has already accepted sends the acknowledgement again (MESSAGE_ACK, or the previous PLATOON_ACK) and does not process it again. For a duplicate JOIN_REQUEST or LEAVE_REQUEST that is already decided, it resends its previous answer.
- A periodic message with a sequence number equal to or lower than the last accepted one is discarded.
- PLATOON_UPDATE: a valid newer version is applied (APPLIED); the same version is not applied again and the previous PLATOON_ACK is resent; an older version is rejected with OLDER_VERSION; invalid content is rejected with INVALID_CONFIGURATION.
- A discarded VEHICLE_STATUS does not change the recovery count (validCount in the Follower Longitudinal Controller). During recovery, only a missing or too old stored status resets it. This rule is to be confirmed for UC-03.
- After a new predecessor has been applied, sequence tracking for VEHICLE_STATUS restarts with the first valid message from the new predecessor.


For UC-02, use channel M for preparation, status and control. Never retry a movement permission. A duplicate cannot extend the deadline. Keep completed operation records through the retry window so repeated LEAVE_COMPLETE and LEAVE_ACCEPT can be acknowledged even after removal. Match duplicates against cached identity and contents before testing current membership or open state. For a repeated request replay only a recorded acceptance or rejection, never a movement command.
