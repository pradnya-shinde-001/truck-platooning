#include "safety_monitor.h"
#include "uc04_parameters.h"

double requiredDeceleration(double currentDistance, double distanceRate)
{
    if (distanceRate >= 0 || currentDistance <= D_EMERGENCY)
        return 0;
    return distanceRate * distanceRate / (2 * (currentDistance - D_EMERGENCY));
}

CollisionRisk evaluateCollisionRisk(SensorData data)
{
    if (!data.valid)
        return RISK_UNKNOWN;

    /* too close and still getting closer */
    if (data.distanceRate < 0 && data.currentDistance <= D_EMERGENCY)
        return RISK_IMMINENT;

    if (requiredDeceleration(data.currentDistance, data.distanceRate) >= A_TRIGGER)
        return RISK_IMMINENT;

    if (data.distanceRate >= 0 && data.currentDistance >= D_EMERGENCY + D_RELEASE_MARGIN)
        return RISK_CLEARED;

    return RISK_PRESENT;
}

void initEmergencyBrakeManager(EmergencyBrakeManager *manager)
{
    manager->state = RELEASED;
    manager->clearedCount = 0;
}

bool updateBrakeRequest(EmergencyBrakeManager *manager, CollisionRisk risk)
{
    switch (manager->state) {
    case RELEASED:
        if (risk == RISK_IMMINENT)
            manager->state = REQUESTED;
        break;

    case REQUESTED:
        if (risk == RISK_CLEARED) {
            manager->clearedCount = 1;
            manager->state = CHECKING_RELEASE;
        }
        break;

    case CHECKING_RELEASE:
        if (risk == RISK_CLEARED)
            manager->clearedCount++;
        else
            manager->state = REQUESTED;  /* the count starts again */
        break;
    }

    if (manager->state == CHECKING_RELEASE && manager->clearedCount >= N_RELEASE)
        manager->state = RELEASED;

    return manager->state != RELEASED;
}
