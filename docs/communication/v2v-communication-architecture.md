# V2V Communication Architecture

**Project:** Truck Platooning  
**Work package:** DPS – Task 1  
**Parent Issue:** #21 – Specify V2V Communication Protocol  
**Sub-issue:** Define V2V Communication Architecture  
**Status:** Initial design proposal – to be reviewed

## 1. Objective

Define the communication architecture between the lead truck and follower trucks in the platoon.

The architecture must support:
- Vehicle status exchange.
- Speed synchronisation.
- Safe-distance maintenance.
- Platoon membership management.
- Communication failure detection and recovery.
- Safe fallback using local sensor information.

## 2. System configuration

The platoon consists of:
- Exactly one manually driven lead truck.
- N autonomously controlled follower trucks, where N ≥ 1.

The number of follower trucks is variable.

For illustration, the communication architecture can be represented as:

`Lead → Follower 1 → Follower 2 → ... → Follower N`

Each follower communicates with the truck immediately ahead of it for normal driving coordination.

## 3. Communication architecture

We propose a hybrid functional architecture with three responsibilities.

### 3.1 Driving coordination

Predecessor-to-follower communication is used for normal driving coordination.

Each follower receives vehicle status information from its immediate predecessor.

For example:
- Follower 1 receives status from the lead truck.
- Follower 2 receives status from Follower 1.
- Follower 3 receives status from Follower 2.

This supports speed synchronisation and safe-distance control.

### 3.2 Platoon membership management

The lead truck coordinates platoon membership operations, including:
- Creating a platoon.
- Accepting or rejecting joining requests.
- Managing trucks leaving the platoon.
- Coordinating membership changes.

When membership changes, affected followers must receive updated predecessor information.

The exact method for distributing membership updates remains to be specified.

### 3.3 Local safety monitoring

Each follower uses its own local sensors to monitor its surroundings.

Local information includes:
- Distance to the vehicle ahead.
- Relative speed, if available from the sensor or calculated locally.
- Obstacle detection.
- Own vehicle speed.

Local sensor information is used together with received vehicle status information for driving and safety decisions.

A follower must not depend exclusively on V2V communication for detecting nearby hazards.

## 4. Vehicle status information

For normal driving coordination, the preceding truck is expected to provide vehicle status information containing:

| Field | Description |
|---|---|
| Truck ID | Identifies the sending truck |
| Speed | Current vehicle speed |
| Acceleration | Current vehicle acceleration |
| Brake status | ON/OFF indication |
| Timestamp | Time at which the status was generated |
| Sequence number | Identifies message order |

Proposed units:
- Speed: metres per second (m/s).
- Acceleration: metres per second squared (m/s²).
- Brake status: Boolean.
- Timestamp: simulation time.

The exact message encoding, data types, validation rules and examples will be specified in Sub-issue 2.

## 5. Communication timing assumptions

The following values are initial simulation assumptions:

| Parameter | Proposed value |
|---|---:|
| Vehicle status transmission interval | 10 ms |
| Delayed communication threshold | 30 ms |
| Communication failure timeout | 50 ms |
| Recovery validation | 3 consecutive valid messages |

The simulation will initially use a 10 ms transmission interval. Performance and robustness will also be evaluated using a 100 ms interval.

These values are experimental settings and are not real-world safety-certified thresholds.

## 6. Communication failure behaviour

Each follower monitors communication with its immediate predecessor.

The proposed behaviour is:

1. If an expected message is missing, the follower waits for subsequent messages.
2. If no valid message is received for 30 ms, communication is marked as delayed.
3. If no valid message is received for 50 ms, communication failure is declared.
4. The follower enters local fallback mode.
5. It monitors local sensor information and maintains controlled speed temporarily only when local conditions permit.
6. If a collision risk is detected, emergency braking is initiated.
7. If continued movement cannot be considered safe, the follower initiates a controlled safe stop.

## 7. Communication recovery

After communication failure, the follower must not immediately return to normal following mode upon receiving a single message.

The proposed recovery procedure is:

1. Detect that communication has resumed.
2. Validate the received messages.
3. Require three consecutive valid messages.
4. Resume normal following only after successful validation.

The detailed validation and recovery rules will be refined in Sub-issue 3.

## 8. Initial design assumptions

1. The platoon has exactly one manually driven lead truck.
2. There can be one or more autonomous follower trucks.
3. Each follower has one immediate predecessor while it is following in the platoon.
4. Driving coordination uses predecessor-to-follower communication.
5. The lead truck coordinates membership management.
6. Each follower has access to local sensor information.
7. Local safety decisions must remain possible during V2V communication failure.
8. The proposed timing values apply to the simulation and require evaluation.

## 9. Open design questions

The following details are not yet finalised:

- How are membership updates distributed to affected followers?
- What happens if a follower leaves and its successor must change predecessor?
- How are invalid, duplicate and out-of-order messages handled?
- What exact sensor model and detection range will the simulation use?
- How is controlled speed determined during communication failure?
- What conditions determine that a safe stop is necessary?

These questions will be addressed in the related communication, control and safety work packages.

## 10. Expected deliverables

- V2V communication architecture diagram.
- Description of lead and follower communication responsibilities.
- Description of local sensor responsibilities.
- Communication timing and failure assumptions.
- Documented design decisions and open questions.

## 11. Acceptance criteria

- The architecture supports one lead truck and N followers.
- Predecessor-to-follower communication is clearly defined.
- Lead-coordinated membership management is included.
- Local sensor responsibilities are identified.
- Communication failure and recovery behaviour are documented.
- Timing assumptions are explicitly identified as simulation values.
- The architecture is consistent with the project's use cases and analysis models.
