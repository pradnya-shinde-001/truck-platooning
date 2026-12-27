#include <gtest/gtest.h>
#include "longitudinal_controller.h"
#include "uc04_parameters.h"

// FR-11: brakeRequest overrides the normal command

TEST(CalculateDemandTest, BrakeRequestOverridesAcceleration) {
    for (double acceleration : {1.0, 0.0, -3.0}) {
        ActuatorDemand demand = calculateDemand(true, acceleration);
        EXPECT_DOUBLE_EQ(demand.brakeDemand, A_EMERGENCY);
        EXPECT_DOUBLE_EQ(demand.throttleDemand, 0);
    }
}

TEST(CalculateDemandTest, NormalCommandWithoutBrakeRequest) {
    ActuatorDemand demand = calculateDemand(false, 1);
    EXPECT_DOUBLE_EQ(demand.throttleDemand, 1);
    EXPECT_DOUBLE_EQ(demand.brakeDemand, 0);

    demand = calculateDemand(false, -2);
    EXPECT_DOUBLE_EQ(demand.throttleDemand, 0);
    EXPECT_DOUBLE_EQ(demand.brakeDemand, 2);
}

// NFR-06: braking starts with and without working V2V communication
TEST(HandleBrakeRequestTest, StartsFromEveryDrivingState) {
    for (ControllerState state : {RECOVERY, NORMAL_FOLLOWING, COMMUNICATION_FALLBACK}) {
        LongitudinalController controller = {state, 0};
        handleBrakeRequest(&controller, true);
        EXPECT_EQ(controller.state, EMERGENCY_BRAKING);
    }
}

// FR-12: the controller continues in Recovery after the release
TEST(HandleBrakeRequestTest, ReleaseStartsRecovery) {
    LongitudinalController controller = {NORMAL_FOLLOWING, 3};
    handleBrakeRequest(&controller, true);
    handleBrakeRequest(&controller, false);
    EXPECT_EQ(controller.state, RECOVERY);
    EXPECT_EQ(controller.validCount, 0);
}

TEST(HandleBrakeRequestTest, NoChangeWithoutBrakeRequest) {
    LongitudinalController controller = {NORMAL_FOLLOWING, 3};
    handleBrakeRequest(&controller, false);
    EXPECT_EQ(controller.state, NORMAL_FOLLOWING);
    EXPECT_EQ(controller.validCount, 3);
}

TEST(HandleBrakeRequestTest, IgnoredBeforePlatoonUpdate) {
    LongitudinalController controller = {WAITING_FOR_PLATOON_UPDATE, 0};
    handleBrakeRequest(&controller, true);
    EXPECT_EQ(controller.state, WAITING_FOR_PLATOON_UPDATE);
}
