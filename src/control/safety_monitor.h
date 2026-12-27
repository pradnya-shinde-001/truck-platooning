/* SafetyMonitor of a follower truck: decides when brakeRequest is active. */
#ifndef SAFETY_MONITOR_H
#define SAFETY_MONITOR_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double currentDistance;  /* m */
    double distanceRate;     /* m/s, negative when the gap gets smaller */
    bool valid;
} SensorData;

typedef enum {
    RISK_UNKNOWN,   /* sensor data missing or invalid */
    RISK_CLEARED,
    RISK_PRESENT,   /* not imminent, but not cleared either */
    RISK_IMMINENT
} CollisionRisk;

/* States of stm_EmergencyBrakeManager */
typedef enum { RELEASED, REQUESTED, CHECKING_RELEASE } BrakeManagerState;

typedef struct {
    BrakeManagerState state;
    int clearedCount;
} EmergencyBrakeManager;

double requiredDeceleration(double currentDistance, double distanceRate);
CollisionRisk evaluateCollisionRisk(SensorData data);

void initEmergencyBrakeManager(EmergencyBrakeManager *manager);

/* Call once per measurement. Returns true while brakeRequest is active. */
bool updateBrakeRequest(EmergencyBrakeManager *manager, CollisionRisk risk);

#ifdef __cplusplus
}
#endif

#endif
