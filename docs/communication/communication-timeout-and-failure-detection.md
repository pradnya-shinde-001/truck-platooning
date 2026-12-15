# Communication Timeout and Failure Detection

## 1. Objective

This document specifies how each follower truck detects communication failure with its immediate predecessor, enters local fallback mode, and recovers normal communication.

The specification applies to the hybrid communication architecture:
- Vehicle-status messages are exchanged between an immediate predecessor and its follower.
- Each follower independently monitors its communication with its assigned predecessor.
- Each follower uses local sensors to support safety decisions during communication failure.

## 2. Communication Timer

Each follower maintains its own communication timer.

The timer:
- Tracks the simulation time at which the last valid `VEHICLE_STATUS` message was received.
- Is reset only after a message passes all validation checks defined in the Message Validation and Ordering specification.
- Is not reset by invalid, duplicate, out-of-order, stale, or incorrectly formatted messages.

### Initialisation

When a follower enters `FOLLOWING` mode and its immediate predecessor assignment is confirmed:
1. Initialise its communication timer.
2. Start waiting for a valid `VEHICLE_STATUS` message.
3. If no valid message is received within 50 ms, declare communication failure.

## 3. Timeout and Failure Detection

The initial communication timeout is **50 ms**.

The Communication Monitor continuously checks the elapsed time since the last valid message.

Communication failure is declared when:

`current_simulation_time - last_valid_message_time >= 50 ms`

On timeout:
1. The Communication Monitor declares `COMMUNICATION_FAILURE`.
2. The follower changes from `NORMAL_FOLLOWING` to `LOCAL_FALLBACK`.
3. New predecessor status information is no longer available for normal driving coordination.
4. The follower continues local safety monitoring.

Invalid messages do not prevent timeout detection.

## 4. Local Fallback Behaviour

During `LOCAL_FALLBACK`, the follower uses locally available sensor information to assess its driving conditions.

The follower shall:
1. Monitor the distance to the vehicle ahead using local sensors.
2. Assess local collision risk.
3. Control speed conservatively using available local information.
4. Initiate emergency braking if collision risk is detected.
5. Perform a controlled safe stop if continued movement cannot be considered safe.

The follower shall not blindly maintain the last received speed because that information may become outdated.

Local fallback is not equivalent to normal platooning operation. Local sensors support safety monitoring but do not replace all information normally received from the predecessor.

## 5. Communication Recovery

When incoming messages resume, the follower validates them using the rules defined in the Message Validation and Ordering specification.

Recovery procedure:
1. Start or continue the recovery counter when a valid message is received.
2. Increment the counter for each consecutive valid message.
3. Reset the counter to zero if an invalid message is received.
4. Declare communication recovered after three consecutive valid messages.
5. Return to `NORMAL_FOLLOWING` only when local safety conditions permit it.

The follower must not resume normal following solely because packets have started arriving again.

## 6. Timing Assumptions

The following values are initial simulation assumptions. They are not real-world safety standards.

| Parameter | Initial value |
|---|---:|
| Normal message transmission interval | 10 ms |
| Comparison transmission interval | 100 ms |
| Maximum accepted message age | 30 ms |
| Communication delay threshold | 30 ms |
| Communication failure timeout | 50 ms |
| Valid messages required for recovery | 3 consecutive messages |

The timeout is measured from the reception time of the last valid message, not from the arrival of an invalid packet.

## 7. Main Behavioural States

| State | Description |
|---|---|
| `NORMAL_FOLLOWING` | Follower receives and validates predecessor status messages. |
| `COMMUNICATION_DELAYED` | No valid message has been received for 30 ms. The delay is flagged, but failure is not yet declared. |
| `COMMUNICATION_FAILURE` | Communication Monitor has detected that the timeout threshold has been reached. This is the detected failure condition. |
| `LOCAL_FALLBACK` | Follower uses local sensor information and conservative control. |
| `RECOVERY_CHECK` | Incoming messages are validated and consecutive valid messages are counted. |

The expected transitions are:

- `NORMAL_FOLLOWING` → `COMMUNICATION_DELAYED`: 30 ms elapsed without a valid message.
- `COMMUNICATION_DELAYED` → `NORMAL_FOLLOWING`: a valid message is received before 50 ms.
- `COMMUNICATION_DELAYED` → `COMMUNICATION_FAILURE`: 50 ms elapsed without a valid message.
- `COMMUNICATION_FAILURE` → `LOCAL_FALLBACK`: failure response is activated.
- `LOCAL_FALLBACK` → `RECOVERY_CHECK`: incoming messages resume.
- `RECOVERY_CHECK` → `LOCAL_FALLBACK`: an invalid message is received before three consecutive valid messages, or 50 ms elapse without a valid message.
- `RECOVERY_CHECK` → `NORMAL_FOLLOWING`: three consecutive valid messages are received and local safety conditions permit resumption.

## 8. Open Design Points

The following details require further design or implementation decisions:
- The exact criteria for determining whether continued movement is safe.
- How the safe-stop manoeuvre is controlled and completed.
- How a new predecessor assignment is confirmed after a membership change.
- How the recovery counter and sequence-number tracking are initialised for a new communication session.
- How the three recovery messages are spaced and timed.

## 9. Acceptance Criteria

The specification is considered ready for review when:
- Each follower has an independent communication timer.
- Only fully validated messages reset the timer.
- A 50 ms timeout triggers communication failure.
- Communication failure activates local fallback.
- Local sensor information supports fallback safety decisions.
- Collision risk can trigger emergency braking.
- Unsafe continued movement can trigger a controlled safe stop.
- Three consecutive valid messages are required for recovery.
- Invalid messages reset the recovery counter.
- All timing values are clearly identified as simulation assumptions.
