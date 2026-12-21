# V2V Message Validation and Ordering

## 1. Purpose

This document defines how a receiving truck checks every incoming message before it uses it, how duplicates and out-of-order messages are handled, and how the membership version and the acknowledgements make membership changes reliable. Message formats: v2v-message-structure.md. Timeouts: communication-timeout-and-failure-detection.md.

## 2. Common checks (every message)

A message is accepted only if all checks pass. Otherwise it is discarded (section 7).

| # | Check | Rule |
|---|---|---|
| C1 | Message type | message_type is a type of the catalogue |
| C2 | Envelope fields | All envelope fields present with the correct data type |
| C3 | Sender identity | sender_id is allowed to send this type (table in section 3) |
| C4 | Receiver identity | receiver_id equals the receiving truck |
| C5 | Platoon ID | platoon_id equals the receiver's platoon (for JOIN_REQUEST: the platoon the lead manages) |
| C6 | Sequence number | Greater than the last accepted number from this sender on this channel; exception: a retransmission (same message_id) is handled as a duplicate (section 5) |
| C7 | Timestamp | timestamp_ms ≤ now (not future-dated) |
| C8 | Message age | now − timestamp_ms ≤ the maximum age for this type: T_status_max for VEHICLE_STATUS, T_distance_max for DISTANCE, T_membership_msg_max for membership messages and acknowledgements |
| C9 | Payload | All required payload fields present (section 4 of v2v-message-structure.md) |
| C10 | Field values | Values in range: speeds ≥ 0, distances ≥ 0, Boolean brake status, known reason / status values, version ≥ 1 |
| C11 | Correlation ID | Event-driven messages: correlation_id belongs to an operation the receiver knows and that is still open (section 6.3); a new JOIN_REQUEST / LEAVE_REQUEST opens a new operation |
| C12 | Membership version | Where relevant: rules in section 6.1 |

Retransmissions keep their original timestamp_ms, so T_membership_msg_max must be longer than MAX_RETRIES × T_ack.

## 3. Type-specific checks

| Message | Allowed sender → receiver | Additional checks |
|---|---|---|
| JOIN_REQUEST | non-member → lead | Sender is not already a member |
| JOIN_ACCEPT, JOIN_REJECT | lead → truck with an open join operation | correlation_id matches the open JOIN_REQUEST |
| JOIN_COMPLETE | accepted joining truck → lead | correlation_id matches the accepted join |
| LEAVE_REQUEST | member → lead | Membership of the sender is checked as a departure condition, not here |
| LEAVE_ACCEPT, LEAVE_REJECT | lead → truck with an open leave operation | correlation_id matches the open LEAVE_REQUEST |
| LEAVE_COMPLETE | accepted leaving truck → lead | correlation_id matches the accepted leave |
| MEMBERSHIP_UPDATE | lead → follower | truck_id = receiver_id; payload version = envelope version; predecessor_id / successor_id not equal to the receiver |
| MEMBERSHIP_ACK | affected follower → lead | Sender is in the set of followers that received this version |
| MESSAGE_ACK | any → sender of the acknowledged message | acked_message_id and acked_message_type refer to a message the receiver has sent; correlation_id equals that message's correlation_id. A repeated MESSAGE_ACK for a message already acknowledged changes nothing |
| VEHICLE_STATUS | current predecessor → follower | sender_id = predecessor_id of the receiver |
| DISTANCE | member → lead | Sender is in the lead's membership list |

## 4. Fault cases

| Fault | Detection | Reaction |
|---|---|---|
| Delayed VEHICLE_STATUS | C8: older than T_status_max | Discarded; status watchdog keeps running |
| Missing VEHICLE_STATUS | No valid status for T_status_max / T_status_timeout | Delayed / communication lost (timeout document) |
| Missing DISTANCE | No valid report for T_distance_timeout | Lead flags the follower (NFR-05) |
| Missing membership message or reply | No MESSAGE_ACK / MEMBERSHIP_ACK within T_ack | Retransmission, at most MAX_RETRIES (section 5) |
| Duplicated message | Same message_id as an already accepted message | Section 5; never processed twice |
| Out-of-order / older message | C6: lower sequence number | Discarded; never replaces newer accepted data |
| Future-dated message | C7 | Discarded |
| Corrupted / incomplete message | C1, C2, C9, C10 | Discarded |
| Wrong sender, receiver or platoon | C3, C4, C5 | Discarded |
| Late response to a finished operation | C11: correlation_id of a closed operation | Discarded; never used as a response to a new operation |
| Older membership version | C12 | MEMBERSHIP_ACK(REJECTED, OLDER_VERSION) |

## 5. Retransmission and duplicates

1. A sender that receives no acknowledgement within T_ack retransmits the same message: same message_id, sequence_number, timestamp_ms, correlation_id and payload.
2. After MAX_RETRIES retransmissions without acknowledgement, the sender gives up (reaction per message in v2v-message-structure.md, section 5).
3. A receiver that gets a message whose message_id it has already accepted:
   - sends the acknowledgement again (MESSAGE_ACK, or the same MEMBERSHIP_ACK for a MEMBERSHIP_UPDATE),
   - does not process the message again, so no physical operation and no membership change is executed twice,
   - for a duplicate request (JOIN_REQUEST, LEAVE_REQUEST) whose operation has already been decided, resends its previous response (JOIN_ACCEPT / JOIN_REJECT, LEAVE_ACCEPT / LEAVE_REJECT).
4. A periodic message (VEHICLE_STATUS, DISTANCE) with a sequence number equal to or lower than the last accepted one is discarded. An older status never replaces a newer accepted status.

## 6. Membership version and acknowledgements

### 6.1 Follower rules for MEMBERSHIP_UPDATE

| Received version vs stored version | Valid content | Reaction |
|---|---|---|
| Newer | yes | Apply predecessor / successor, store the version, send MEMBERSHIP_ACK(APPLIED) |
| Newer | no | Do not apply, send MEMBERSHIP_ACK(REJECTED, INVALID_CONFIGURATION) |
| Same | – | Duplicate: do not apply again, resend the previous MEMBERSHIP_ACK |
| Older | – | Do not apply, send MEMBERSHIP_ACK(REJECTED, OLDER_VERSION) |

Applying a new configuration starts a new driving-communication session (section 8).

### 6.2 Lead rules

- The lead tracks the acknowledgement of each affected follower separately: pending, APPLIED or REJECTED.
- Followers that have not answered after T_ack receive the same MEMBERSHIP_UPDATE again (same version, same correlation_id). A retry is not a new membership change.
- Result of an update:
  - CONFIRMED – every affected follower answered APPLIED;
  - REJECTED – at least one answered REJECTED; the driver is notified;
  - NOT_CONFIRMED – at least one follower did not answer after MAX_RETRIES.
- The physical membership (who is physically in the platoon, recorded on JOIN_COMPLETE / LEAVE_COMPLETE) and the acknowledgement status of the update are stored separately. NOT_CONFIRMED or REJECTED never means that the join or departure was reversed.

### 6.3 Operations and correlation

- One join or leave operation is open per truck at a time. It is opened by the request and closed when the lead has recorded the result of the membership update, when the join was closed by T_join_manoeuvre, or when the request was rejected and the reject has been acknowledged (or its retries have run out). Until then the correlation_id stays valid, so the MESSAGE_ACK for a JOIN_REJECT / LEAVE_REJECT is still accepted.
- Every message of the operation carries its correlation_id: request, decision, completion, every MESSAGE_ACK, every MEMBERSHIP_UPDATE and every MEMBERSHIP_ACK. Retransmissions keep it unchanged. A message with the correlation_id of a closed operation is discarded.
- A request rejected with OPERATION_IN_PROGRESS keeps its own correlation_id; it is not mixed with the operation that is still open.

## 7. Rejected (discarded) messages

- The message is not used.
- No stored data changes: last accepted status, last sequence number, membership configuration, operation state.
- The status watchdog and the DISTANCE watchdog are not reset.
- During recovery, an invalid VEHICLE_STATUS resets the recovery counter.

## 8. Accepted messages

- Stored data is updated (status, distance report, operation state, membership).
- The last accepted sequence number of the sender and channel is updated.
- A valid VEHICLE_STATUS resets the follower's status watchdog; a valid DISTANCE resets the lead's watchdog for that follower.

## 9. New driving-communication session

Sequence tracking for VEHICLE_STATUS restarts only when a MEMBERSHIP_UPDATE with a new predecessor_id has been applied. From then on, VEHICLE_STATUS from the old predecessor is rejected (C3). The first valid message from the new predecessor sets the reference sequence number.

## 10. Acceptance criteria

- All checks C1–C12 are defined.
- Delayed, missing, duplicated, out-of-order, late and corrupted messages are handled.
- Invalid messages change no state and do not reset a watchdog.
- Retransmissions are identifiable and never executed twice.
- Membership version rules and per-follower acknowledgement tracking are defined.
