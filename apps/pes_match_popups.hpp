// PES's popup screens as it plays and fills them: goal, title, big score, cards, injuries, substitutions, statistics, messages
// (pes::MatchPopups, docs/ports/pes-port-MatchHud.md 7).
#pragma once

#include "pes/match_frame.hpp"

void SetPopupFrame(int frame);  // the frame the labels played from now on belong to
void ReadPopups(pes::MatchPopups& out);
