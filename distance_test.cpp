#include <gtest/gtest.h>

bool isDistanceSafe(double distance) {
    return distance >= 20.0;
}

TEST(DistanceTest, Boundary) {
    EXPECT_TRUE(isDistanceSafe(20.0));
}
