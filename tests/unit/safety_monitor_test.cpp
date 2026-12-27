#include <gtest/gtest.h>
#include "safety_monitor.h"
#include "uc04_parameters.h"

// Sensor data: {currentDistance, distanceRate, valid}

// FR-11: collision risk

TEST(CollisionRiskTest, RequiredDeceleration) {
    // 10 m/s closing speed, 10 m left until dEmergency: 100 / 20
    EXPECT_DOUBLE_EQ(requiredDeceleration(D_EMERGENCY + 10, -10), 5.0);
    EXPECT_DOUBLE_EQ(requiredDeceleration(D_EMERGENCY + 10, 0), 0.0);
    EXPECT_DOUBLE_EQ(requiredDeceleration(D_EMERGENCY + 10, 5), 0.0);
}

TEST(CollisionRiskTest, ImminentFromTriggerValue) {
    // 6 m/s closing speed needs exactly aTrigger when this distance is left
    double limit = D_EMERGENCY + 6.0 * 6.0 / (2 * A_TRIGGER);
    EXPECT_EQ(evaluateCollisionRisk({limit, -6, true}), RISK_IMMINENT);
    EXPECT_EQ(evaluateCollisionRisk({limit + 0.1, -6, true}), RISK_PRESENT);
}

TEST(CollisionRiskTest, ImminentWhenTooCloseAndClosing) {
    EXPECT_EQ(evaluateCollisionRisk({D_EMERGENCY, -0.1, true}), RISK_IMMINENT);
    EXPECT_EQ(evaluateCollisionRisk({D_EMERGENCY, 0, true}), RISK_PRESENT);
}

TEST(CollisionRiskTest, InvalidDataIsUnknown) {
    EXPECT_EQ(evaluateCollisionRisk({1, -10, false}), RISK_UNKNOWN);
    EXPECT_EQ(evaluateCollisionRisk({50, 0, false}), RISK_UNKNOWN);
}

// FR-12: release condition

TEST(CollisionRiskTest, ClearedFromReleaseDistance) {
    double releaseDistance = D_EMERGENCY + D_RELEASE_MARGIN;
    EXPECT_EQ(evaluateCollisionRisk({releaseDistance, 0, true}), RISK_CLEARED);
    EXPECT_EQ(evaluateCollisionRisk({releaseDistance - 0.1, 0, true}), RISK_PRESENT);
    EXPECT_EQ(evaluateCollisionRisk({releaseDistance, -0.1, true}), RISK_PRESENT);
}

class EmergencyBrakeManagerTest : public ::testing::Test {
protected:
    EmergencyBrakeManager manager;

    void SetUp() override { initEmergencyBrakeManager(&manager); }

    // One cleared measurement less than needed for the release
    void almostRelease() {
        for (int i = 1; i < N_RELEASE; i++)
            EXPECT_TRUE(updateBrakeRequest(&manager, RISK_CLEARED));
    }
};

// FR-11

TEST_F(EmergencyBrakeManagerTest, NoRequestWithoutImminentRisk) {
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_CLEARED));
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_PRESENT));
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_UNKNOWN));
}

// NFR-07: no second measurement is needed. The time itself is not measured here.
TEST_F(EmergencyBrakeManagerTest, OneImminentMeasurementIsEnough) {
    SensorData data = {10, -10, true};
    EXPECT_TRUE(updateBrakeRequest(&manager, evaluateCollisionRisk(data)));
}

// FR-12

TEST_F(EmergencyBrakeManagerTest, ReleaseAfterEnoughClearedMeasurements) {
    updateBrakeRequest(&manager, RISK_IMMINENT);
    almostRelease();
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_CLEARED));
}

TEST_F(EmergencyBrakeManagerTest, CountStartsAgainWhenRiskIsNotCleared) {
    updateBrakeRequest(&manager, RISK_IMMINENT);
    for (CollisionRisk risk : {RISK_UNKNOWN, RISK_PRESENT, RISK_IMMINENT}) {
        almostRelease();
        EXPECT_TRUE(updateBrakeRequest(&manager, risk));
    }
    almostRelease();
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_CLEARED));
}

TEST_F(EmergencyBrakeManagerTest, InvalidDataNeverReleases) {
    updateBrakeRequest(&manager, RISK_IMMINENT);
    for (int i = 0; i < 10 * N_RELEASE; i++)
        EXPECT_TRUE(updateBrakeRequest(&manager, RISK_UNKNOWN));
}

TEST_F(EmergencyBrakeManagerTest, CanBrakeAgainAfterRelease) {
    updateBrakeRequest(&manager, RISK_IMMINENT);
    almostRelease();
    EXPECT_FALSE(updateBrakeRequest(&manager, RISK_CLEARED));
    EXPECT_TRUE(updateBrakeRequest(&manager, RISK_IMMINENT));
}
