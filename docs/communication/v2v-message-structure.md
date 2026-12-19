# V2V Message Structure

## 1. Purpose

This document defines the structure of vehicle status messages exchanged between trucks in the platoon.

Each truck sends its own vehicle status to its immediate follower. The receiver uses this information for platoon coordination.

## 2. Message Format

JSON is selected as the message representation for the initial simulation.

The message consists of a message header and a vehicle status payload.

## 3. Message Fields

| Field | Data type | Description | Unit / format |
|---|---|---|---|
| `message_type` | String | Identifies the type of message | `VEHICLE_STATUS` |
| `platoon_id` | String | Identifies the platoon | Example: `P01` |
| `truck_id` | String | Identifies the sending truck | Example: `F1` |
| `sequence_number` | Integer | Identifies the message order from the sender | 1, 2, 3, ... |
| `timestamp_ms` | Integer | Simulation time when the message was generated | Milliseconds |
| `speed_mps` | Number | Current speed of the sending truck | m/s |
| `acceleration_mps2` | Number | Current acceleration of the sending truck | m/s² |
| `brake_status` | Boolean | Indicates whether the brakes are active | `true` / `false` |

## 4. Example Message

```json
{
  "message_type": "VEHICLE_STATUS",
  "platoon_id": "P01",
  "truck_id": "F1",
  "sequence_number": 125,
  "timestamp_ms": 1250,
  "payload": {
    "speed_mps": 20.5,
    "acceleration_mps2": 0.4,
    "brake_status": false
  }
}
```

The values are illustrative examples.

## 5. Communication Categories

The platoon uses a hybrid communication architecture with two communication responsibilities:

### 5.1 Driving Coordination

Vehicle-status messages are exchanged between a truck and its immediate follower.

- The lead sends its vehicle status to the first follower.
- Each follower sends its own vehicle status to the next follower.
- Followers use the received status of their immediate predecessor for speed coordination.
- Local sensors are used to measure the distance to the vehicle ahead.

### 5.2 Membership Management

Membership operations such as platoon creation, joining and leaving are coordinated by the lead truck.

- The lead coordinates membership changes.
- Affected trucks must receive the relevant membership updates.
- The exact distribution mechanism and membership-update message structure will be specified separately.

The current `VEHICLE_STATUS` message format is intended for driving coordination. It does not define membership-update messages.

## 6. Message Transmission

- The lead truck sends its status to its immediate follower.
- Each follower sends its own status to the next follower.
- Each sender maintains its own sequence number.
- The initial simulation transmission interval is 10 ms (100 messages per second).
- A 100 ms interval (10 messages per second) will be used as a comparison during testing.

These transmission intervals are initial simulation assumptions, not real-world safety standards.

## 7. Design Considerations

The message structure supports:

- Identification of the sending truck and its platoon.
- Exchange of speed, acceleration and braking status.
- Message ordering using sequence numbers.
- Message freshness checks using timestamps.
- Future validation and communication failure handling.

## 8. Open Design Decisions

- Whether additional message types are required.
- How sequence numbers are reset when a truck joins or leaves a platoon.
- How invalid, duplicated and out-of-order messages are handled.
- How message timestamps are checked for freshness.

## 9. Acceptance Criteria

- All message fields and their meanings are documented.
- Data types and units are specified.
- A JSON example is provided.
- Message direction follows the agreed platoon communication architecture.
- Transmission intervals are documented as simulation assumptions.
- The structure supports future validation and failure handling.
