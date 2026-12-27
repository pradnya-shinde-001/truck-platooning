#include "longitudinal_controller.h"
#include "uc04_parameters.h"

void handleBrakeRequest(LongitudinalController *controller, bool brakeRequest)
{
    if (controller->state == WAITING_FOR_PLATOON_UPDATE)
        return;  /* UC-04 has not started yet */

    if (brakeRequest) {
        controller->state = EMERGENCY_BRAKING;
    } else if (controller->state == EMERGENCY_BRAKING) {
        controller->state = RECOVERY;
        controller->validCount = 0;
    }
}

ActuatorDemand calculateDemand(bool brakeRequest, double acceleration)
{
    ActuatorDemand demand = {0, 0};

    if (brakeRequest)
        demand.brakeDemand = A_EMERGENCY;
    else if (acceleration < 0)
        demand.brakeDemand = -acceleration;
    else
        demand.throttleDemand = acceleration;

    return demand;
}
