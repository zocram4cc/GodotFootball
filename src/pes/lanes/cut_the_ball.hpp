    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// Whether an opponent can cut a ball played from where it is to a place, meant for one of ours.
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// The answer is not a time: it is how far the opponent stands off the ball's way (m), or -1 when he cannot cut it.
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// He cannot when he is behind the ball, or when he is both further from the ball than the place and further from the place than our man,
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// or when our man stands between him and the way, or when he is too far off the way for the time the ball takes to reach his side.
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {#pragma once
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {#include <cmath>
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {#include "numbers.hpp"
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {namespace pes::lanes {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {inline constexpr float kCannot = -1.0f;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// Places are {x, y, z}, m. W answers from PES: bearing_to_man(), bearing_to_place() (degrees, from the ball), ticks_per_second(),
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {// ball_speed() (m/s).
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {template <typename W>
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {float OffTheWay(W& w, const float* ball, const float* place, const float* man, const float* opponent, bool mind_our_man,
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {                const Numbers& n = kNumbers) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float ball_x = ball[0], ball_z = ball[2];
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  float way_x = place[0] - ball_x, way_z = place[2] - ball_z;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float length = std::sqrt(way_z * way_z + way_x * way_x);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  if (length != 0.0f) way_x /= length, way_z /= length;  // and when the length is not a number
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float across_x = -way_z;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float his_x = opponent[0], his_z = opponent[2];
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float ball_along = -(ball_z * way_z + ball_x * way_x);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float ball_across = -(ball_z * way_x + across_x * ball_x);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float his_across = across_x * his_x + his_z * way_x + ball_across;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float his_along = his_z * way_z + his_x * way_x + ball_along;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  if (0.0f > his_along && std::fabs(his_along) > n.behind_the_ball_m) return kCannot;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  if (mind_our_man) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    const float his_from_ball = (his_z - ball_z) * (his_z - ball_z) + (his_x - ball_x) * (his_x - ball_x);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    const float place_from_ball = (ball_z - place[2]) * (ball_z - place[2]) + (ball_x - place[0]) * (ball_x - place[0]);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    if (his_from_ball > place_from_ball) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {      const float his_from_place = (place[2] - his_z) * (place[2] - his_z) + (place[0] - his_x) * (place[0] - his_x);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {      const float ours_from_place = (place[2] - man[2]) * (place[2] - man[2]) + (place[0] - man[0]) * (place[0] - man[0]);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {      if (his_from_place > ours_from_place) return kCannot;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    }
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    const float our_across = man[2] * way_x + across_x * man[0] + ball_across;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    const float our_along = man[2] * way_z + man[0] * way_x + ball_along;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    const float to_man = w.bearing_to_man();
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    float apart = w.bearing_to_place() - to_man;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    if (std::fabs(apart) > n.turned_back_degrees) apart -= (0.0f > apart ? -1.0f : 1.0f) * n.full_circle_degrees;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {|| !(n.man_near_way_m <= our_across)) && !(his_along <= our_along)) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {      if (n.beside_our_man_m > std::fabs(his_across - our_across)) return kCannot;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {      if (std::fabs(his_across) > std::fabs(our_across)) return kCannot;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {    }
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  }
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float seconds = his_along / w.ball_speed();
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  float per_second = n.run_scale / (w.ticks_per_second() * n.run_pace);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float ticks = w.ticks_per_second();
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  per_second *= seconds;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float covers = ticks * per_second + n.body_m;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  const float off = std::fabs(his_across);
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  if (off > n.surely_cuts_m && off > covers) return kCannot;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {  return off;
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {}
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {
    if ((n.same_bearing_degrees > std::fabs(apart) || n.man_near_way_m > our_across) && his_along > our_along) {}  // namespace pes::lanes
