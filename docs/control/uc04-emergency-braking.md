# UC-04 Local Emergency Braking

## 1. Purpose

A follower truck brakes by itself when its own sensors show that a collision is about to happen. It does not need a V2V message or an approval from the lead truck.

UC-04 starts after PLATOON_UPDATE and ends when LEAVE_COMPLETE was sent. It runs in parallel with UC-02 and UC-03. Normal braking behind the predecessor belongs to UC-03. The lead truck is braked by its driver and is not part of UC-04.

Requirements: FR-11, FR-12, NFR-01, NFR-03, NFR-06 and NFR-07 in the [requirements diagram](../requirements/Truck_Platooning_Requirements.drawio).

## 2. Control behaviour

The sensors give currentDistance, distanceRate (negative when the gap gets smaller) and valid. The SafetyMonitor checks every new measurement.

### Start

While the gap gets smaller, the SafetyMonitor calculates how hard the truck has to brake to keep the distance dEmergency:

requiredDeceleration = distanceRate² / (2 × (currentDistance − dEmergency))

It sets brakeRequest to active if the measurement is valid, the gap gets smaller and one of these is true:

- requiredDeceleration ≥ aTrigger
- currentDistance ≤ dEmergency

One such measurement is enough.

### Braking

The LongitudinalController changes to EmergencyBraking immediately. It ignores the normal acceleration command, sets throttleDemand to 0 and brakes with aEmergency.

### Release

The brakes are released after N_release measurements in a row that are valid and show both:

- distanceRate ≥ 0
- currentDistance ≥ dEmergency + dReleaseMargin

The controller then goes to Recovery and uses the larger time gap. It returns to NormalFollowing after N_recovery valid VEHICLE_STATUS messages.

Diagrams: [activity](../diagrams/analysis/activity/UC04_Local_Emergency_Braking.png), [sequence](../diagrams/analysis/sequence/UC04_Local_Emergency_Braking_sd.png), [emergency brake manager](../diagrams/design/state-machines/stm_EmergencyBrakeManager.png), [follower controller](../diagrams/design/state-machines/stm_FollowerLongitudinalController.png).

## 3. Failure cases

| Case | What happens |
|---|---|
| V2V is delayed or lost | No effect on emergency braking. After the release the controller uses CommunicationFallback until V2V works again |
| Sensor data is missing or invalid while braking | The truck keeps braking and the release count starts again |
| Sensor data is missing or invalid before braking | UC-04 cannot detect the risk. This is still open |
| One wrong measurement | Can cause a short unnecessary braking |
| The brakes are weaker than requested | Not detected |

## 4. Parameters

These are our proposed values for the simulation. The team has not agreed on them yet, and they are not certified safety values.

| Parameter | Meaning | Proposed value |
|---|---|---|
| aTrigger | Required deceleration that starts the braking | 3 m/s² |
| dEmergency | Distance that should remain | 3 m |
| dReleaseMargin | Extra distance before the release | 2 m |
| N_release | Measurements in a row before the release | 3 |
| aEmergency | Emergency deceleration | 6 m/s² |
| T_sensor | Time between two measurements | 50 ms |
| Temergency | Maximum time from measurement to brakeRequest | 100 ms |

Two values depend on the [shared values](README.md#shared-values) of UC-03:

- aTrigger is not lower than the strongest normal braking (3 m/s²), so UC-03 can handle normal situations alone.
- dEmergency is smaller than minDistance (5 m), so UC-04 does not brake at the end of a normal stop. The release distance is not larger than minDistance, so a truck at its normal distance can be released.

## 5. Open points

- The team has to agree on the values above. The real braking limit of the truck is not known.
- The values will be checked later in the simulation, especially at high speed.
- What should the other followers do when one follower makes an emergency braking?
- What should happen with invalid sensor data before an emergency?
- May a follower start again by itself after an emergency stop? In the current design it does, when the truck ahead drives away.
- If another vehicle cuts in, UC-03 still uses the speed of the predecessor from V2V, but the sensor measures the other vehicle. UC-03 and UC-04 have to solve this together.
- If an object suddenly appears closer than the stopping distance (about 50 m at 22 m/s), braking alone cannot avoid the collision.
