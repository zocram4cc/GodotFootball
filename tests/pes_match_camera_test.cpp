#include "pes_match_camera.hpp"

#include <gtest/gtest.h>

TEST(MatchCamera, DynamicWideIsWhatTheCapturedMatchHolds) {
  EXPECT_EQ(CameraOfMenu(5, 9, 9, 9), (MatchCameraChoice{10, 2, 2, 0, 5}));  // its record begins 0A 00 02 02 00, its camera's mode is 5
}

TEST(MatchCamera, OnlyTheOwnKindsTakeTheSteps) {
  EXPECT_EQ(CameraOfMenu(6, 1, 2, 3), (MatchCameraChoice{11, 1, 2, 3, 5}));
  EXPECT_EQ(CameraOfMenu(12, 1, 2, 7), (MatchCameraChoice{12, 2, 3, 6, 6}));
}

TEST(MatchCamera, RefusesWhatPesHasNot) {
  EXPECT_FALSE(CameraOfMenu(14, 0, 0, 0));
  EXPECT_FALSE(CameraOfMenu(6, 11, 0, 0));
  EXPECT_FALSE(TakeCameraOrder("camera 5"));
  EXPECT_FALSE(TakeCameraOrder("camera 5 0 0 0 0"));
  EXPECT_TRUE(TakeCameraOrder("camera 5 0 0 0"));
}
