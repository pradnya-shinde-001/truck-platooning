/* LongitudinalController of a follower truck, only the part for UC-04.
 * The control law and the other state changes belong to UC-03. */
#ifndef LONGITUDINAL_CONTROLLER_H
#define LONGITUDINAL_CONTROLLER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* States of stm_FollowerLongitudinalController */
typedef enum {
    WAITING_FOR_PLATOON_UPDATE,
    RECOVERY,
    NORMAL_FOLLOWING,
    COMMUNICATION_FALLBACK,
    EMERGENCY_BRAKING
} ControllerState;

typedef struct {
    ControllerState state;
    int validCount;  /* valid VEHICLE_STATUS messages in a row */
} LongitudinalController;

typedef struct {
    double throttleDemand;  /* m/s^2 */
    double brakeDemand;     /* m/s^2, positive means braking */
} ActuatorDemand;

/* Enters EmergencyBraking, or Recovery after the release. */
void handleBrakeRequest(LongitudinalController *controller, bool brakeRequest);

/* acceleration is the normal command from UC-03. An active brakeRequest overrides it. */
ActuatorDemand calculateDemand(bool brakeRequest, double acceleration);

#ifdef __cplusplus
}
#endif

#endif
