# Control behaviour

This folder describes the control behaviour of the follower trucks.



| Use case | File | Responsible | Status |
|---|---|---|---|
| UC-01 Joining a Platoon | | |  |
| UC-02 Leaving a Platoon | | |  |
| UC-03 Maintaining a Safe Distance | |  |  |
| UC-04 Local Emergency Braking | [uc04-emergency-braking.md](uc04-emergency-braking.md) | Pradnya | Draft |

Each use case can have purpose, requirements, inputs and outputs, control behaviour, failure cases, parameters, open points.


### 1. Signal between UC-03 and UC-04

- The SafetyMonitor sends brakeRequest to the LongitudinalController. While brakeRequest is active, setAcceleration is blocked and validCount = 0. After the release the controller starts in Recovery.


- [stm_FollowerLongitudinalController](../diagrams/design/state-machines/stm_FollowerLongitudinalController.png) contains the states of UC-03 and UC-04. Only one person should edit the file.


- The values below are used by more than one use case. Whoever changes one of them tells the others, because UC-04 depends on minAcceleration and minDistance. The reason is explained in the [parameters of UC-04](uc04-emergency-braking.md#4-parameters).

### 2. Signal names

The block diagrams and the UC-03 and UC-04 diagrams use different names for the same signals:

| Block diagrams | UC-03 and UC-04 | Meaning | Where in the block diagrams |
|---|---|---|---|
| localGap | currentDistance, distanceRate, valid | Measured distance to the object ahead, its change and the validity of the measurement. valid is used only in UC-04 | 01 FollowerTruck, 02 LongitudinalController, 04 SafetyMonitor |
| normalCommand | acceleration | Normal control command before brakeRequest is considered | 02 LongitudinalController |

brakeRequest and brakeDemand have the same name in the block diagrams and in the UC-04 diagrams.

Need to update block diagram with these signals.

## Shared values

All values are configurable simulation values and not certified safety values.

| Value | Meaning | Value | Status |
|---|---|---|---|
| minDistance | Distance at standstill | 5 m | Simulation value, to confirm in UC-03 |
| timeGapNormal | Time gap with valid VEHICLE_STATUS | 2 s | Used in the shared state machine |
| timeGapFallback | Time gap in Recovery and CommunicationFallback | 3 s | Used in the shared state machine |
| minAcceleration | Strongest braking of normal control | −3 m/s² | Simulation value, to confirm in UC-03 |
| maxAcceleration | Strongest acceleration of normal control | 1 m/s² | Simulation value, to confirm in UC-03 |
| kp, kv, ka | Gains of the UC-03 control law | 0.4 1/s², 1.0 1/s, 0.3 | Proposed in the UC-03 constraint diagram, where kv is named kd |
| Control cycle | Period of distance control | 100 ms | Used in the shared state machine |
| N_recovery | Valid messages in a row before NormalFollowing | 3 | Used in the shared state machine |
| T_max (T_status_timeout) | Maximum age of the last valid VEHICLE_STATUS | To be agreed | Open |

safeDistance = minDistance + timeGap × currentSpeed

The timeouts of the communication are listed in [communication-timeout-and-failure-detection.md](../communication/communication-timeout-and-failure-detection.md).
