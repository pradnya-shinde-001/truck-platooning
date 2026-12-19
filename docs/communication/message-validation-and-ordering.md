# V2V Message Validation and Ordering

## 1. Purpose

This document defines how a receiving truck validates incoming `VEHICLE_STATUS` messages before using them for driving coordination.

The validation rules apply to the hybrid communication architecture. Vehicle-status messages are exchanged between a truck and its immediate follower.

## 2. Validation Rules

A received message must pass all the following checks before it can be accepted.

### 2.1 Sender Identity

- The sender's `truck_id` must match the receiver's currently assigned immediate predecessor.
- Messages from other trucks or unknown senders are rejected.

### 2.2 Platoon Identity

- The message's `platoon_id` must match the receiver's current platoon ID.
- Messages with a missing, empty or different platoon ID are rejected.

### 2.3 Sequence Number

- The sequence number must be greater than the last accepted sequence number from that sender.
- A message with the same sequence number is treated as a duplicate and rejected.
- A message with a lower sequence number is treated as an old or out-of-order message and rejected.

### 2.4 Timestamp and Message Freshness

- The timestamp represents simulation time in milliseconds when the message was generated.
- The receiver calculates message age using its current simulation time.
- Messages older than 30 ms are rejected as stale.
- Messages with a timestamp later than the receiver's current simulation time are rejected as future-dated.

The initial simulation uses a shared simulation-time reference for all trucks.

### 2.5 Required Fields and Data Validation

Messages with missing required fields, incorrect data types or invalid values are rejected.

| Field | Validation |
|---|---|
| `message_type` | Must be `VEHICLE_STATUS` |
| `platoon_id` | Must be a non-empty string matching the current platoon |
| `truck_id` | Must be a non-empty string matching the expected predecessor |
| `sequence_number` | Must be a non-negative integer |
| `timestamp_ms` | Must be a non-negative integer |
| `speed_mps` | Must be numeric and greater than or equal to zero |
| `acceleration_mps2` | Must be numeric; positive, zero and negative values are valid |
| `brake_status` | Must be Boolean (`true` or `false`) |

## 3. Handling Rejected Messages

When a message fails any validation check:

- Discard the message.
- Do not use its vehicle-status data for driving control.
- Do not update the stored predecessor status.
- Do not update the last accepted sequence number.
- Continue monitoring for subsequent valid messages.

## 4. Handling Valid Messages

When a message passes all validation checks:

- Accept the message.
- Update the stored predecessor vehicle status.
- Update the last accepted sequence number.
- Make the accepted status available to the driving-control logic.

## 5. Communication Failure Relationship

The initial simulation uses these timing assumptions:

- Maximum accepted message age: 30 ms.
- Communication failure timeout: 50 ms without receiving a valid message.

If no valid message is received within 50 ms, the communication monitor declares a communication failure and triggers the local fallback behaviour.

Local sensors remain available for distance monitoring and local safety assessment during communication failure.

These timing values are initial simulation assumptions and must be evaluated through testing. They are not real-world safety standards.

## 6. Sequence Number Reset and Session Handling

If a truck restarts, leaves or rejoins a platoon, its sequence number may start again.

The receiver must not accept a lower sequence number simply because it has received one. Sequence-number tracking should be reinitialised only after the new communication session or predecessor assignment has been confirmed through the membership/recovery process.

The exact session-identification and reset mechanism remains an open design decision.

## 7. Relationship to the Hybrid Architecture

This specification covers vehicle-status messages used for driving coordination.

- Driving coordination uses predecessor-to-follower vehicle-status communication.
- Membership operations are coordinated by the lead truck.
- Membership-update message formats and their validation rules are outside the scope of this document.
- Each follower uses local sensors for its own distance and safety monitoring.

## 8. Acceptance Criteria

- Sender and platoon identity checks are defined.
- Duplicate, old and out-of-order messages are handled.
- Stale and future-dated messages are rejected.
- Required fields and basic data validation are specified.
- Rejected messages do not modify the last accepted status or sequence number.
- Valid messages update the stored status and sequence number.
- Communication failure timing and local fallback are connected to the validation process.
- Sequence-number reset and session handling are documented as an open design decision.
