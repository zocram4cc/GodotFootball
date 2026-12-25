// Which team-mates a man keeps clear of, and by how much, as PES 2021 has it. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once

namespace pes::avoidance {

// Every number behind it that is not the owner's to tune. Metres and seconds.
struct Numbers {
  float looks_ahead = 5;                 // he looks at a mate from this far outside the mate's room
  float usual_room = 3, usual_core = 2;  // around a mate while his side has the ball
  float room_of_a_worker = 1;            // around one who goes to the opponent with the ball
  float core_of_a_receiver = 3;          // around one who runs to a ball nobody has
  float more_around_the_ball = 1;        // the ball needs more room than a man
  float core_of_the_carrier = 5, core_of_the_carrier_defending = 2;
  float more_core_ball_on_its_way = 1.5f, more_core_receiver = 2;
  float moves_on_s = 0.25f;              // a mate on the move needs room for so much of his way
  int mates_ahead = 2;                   // so many ahead of the ball, and the attack is under way
  float nothing = 1.1920929e-7f;         // PES's smallest distance and speed
};
inline constexpr Numbers kPes;

// The owner's settings, "avoid" of constant_player.bin. Metres and seconds.
struct Settings {
  float dist, dist_inner, dist_short, dist_defence;
  float kick_off_s, corner_kick_s, transition_s;
};

// To whom he gives way. Only a man of the side with the ball chooses; one of the other side keeps clear of those who go for it.
enum class GivesWay {
  kToEverybody,       // whose task comes before his
  kToTheCarrier,
  kWhileKeeperHolds,  // to everybody, by the owner's distance
  kToNobody,
};

// The room a mate is given: he bends his run around `room`, and nobody comes into the `core`.
struct Room {
  float room, core;
};
Room RoomWithTheBall(GivesWay gives_way, const Settings& settings, const Numbers& = kPes);

// How a mate of a side without the ball goes for it.
enum class GoesForIt {
  kAtTheOpponent,   // presses, INF
  kTowardsALooseBall,
  kPlaysIt,
};
Room RoomWithoutTheBall(GoesForIt how, const Settings& settings, const Numbers& = kPes);

}  // namespace pes::avoidance
