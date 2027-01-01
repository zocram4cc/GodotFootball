#include "snapshot.hpp"

namespace pes::match_snapshot {

void Take(Asks& ask, const Numbers& numbers) {
  ask.TakeTheBall();
  for (int man = 0, team = 0; man < numbers.players; ++team) {
    bool flagged = ask.TeamStartsFlagged(team);
    for (int number = 0; number < numbers.per_team; ++number, ++man) {
      if (!ask.IsOnThePitch(man)) {
        ask.TakeAbsent(man);
        continue;
      }
      ask.TakeMan(team, number);
      if (ask.Action(man) == numbers.flagging_action) flagged = true;
    }
    if (flagged) ask.SetTheTeamsFlag(team);
  }
}

}  // namespace pes::match_snapshot
