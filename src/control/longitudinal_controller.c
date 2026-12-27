#include "longitudinal_controller.h"
#include "uc04_parameters.h"

void handleBrakeRequest(LongitudinalController *controller, bool brakeRequest)
{
    if (controller->state == WAITING_FOR_PLATOON_UPDATE)
        return;

    if (brakeRequest) {
        controller->state = EMERGENCY_BRAKING;
    } else if (controller->state == EMERGENCY_BRAKING) {
        controller->state = RECOVERY;
        controller->validCount = 0;
    }
}

ActuatorDemand calculateDemand(bool brakeRequest, double acceleration)
{
    if (brakeRequest)
        return (ActuatorDemand){0, A_EMERGENCY};
    if (acceleration < 0)
        return (ActuatorDemand){0, -acceleration};
    return (ActuatorDemand){acceleration, 0};
}
