// Addresses and offsets in PES's memory that more than one part of pes_match reads (docs/ports/pes-port-MatchInGf.md and the pages
// named below).
#pragma once
#include <cstdint>

constexpr uint64_t kGraphRun = 0x141B4F730;  // one run of the frame's job graph (the graph, the frame's time)
constexpr float kDrawStep_s = 1.0f / 60.0f;                              // PES draws at 60 Hz
// The match in PES's memory (docs/ports/pes-port-MatchInGf.md).
constexpr uint64_t kMatchSlot = 0x1436F3F78, kMenSlots = 0x1436F3FC0;  // match::Match*; its 25 men: 22 match::Player*, then the officials
// match::CameraListener*; the object it points to at +0x40 makes the cameras and stays when another match is loaded, the listener is a new one. Both
// refer to match::registry's records: a table that names the record's type, a switch, the record.
constexpr uint64_t kMatchCameraListener = 0x7A0, kListenerWorld = 0x40, kReferenceRecord = 0x10;
// The screen fades that keep a picture (their drawing: 0x141F17B70, 0x141F17110). state 2: the kept picture alone; 3: it goes (0x141F162D0).
constexpr uint64_t kCrossFadeVtable = 0x142B9EB50, kWipeVtable = 0x142B9E938;
constexpr uint64_t kFadeState = 0x08, kFadeLasts_s = 0x0C, kFadeElapsed_s = 0x10, kFadeAhead_s = 0x14;
constexpr int32_t kFadeKeeps = 2, kFadeGoes = 3;  // states: the screen is covered, the cover goes
// The switch of a draw::Ball, set by 0x141EBE000: whether PES draws it. The match, a replay and a scene each have their own balls.
constexpr uint64_t kDrawBallShown = 0x14;
// The replay (docs/ports/pes-port-MatchCamera.md): its people and ball are objects of its own, played from the recorder's buffer.
constexpr uint64_t kMatchOwner = 0x1437F89E0, kOwnerReplay = 0x138;                    // game_mode::MatchListener; its match::Replay while there is one
constexpr uint64_t kOwnerState = 0x28, kOwnerStep = 0x29;
// The players of PES's films (fox FixDemo): the director's in play, the replay's, and the owner's own for the walk-in and the end.
constexpr uint64_t kDirector = 0x1436F3F88, kDirectorScene = 0x1E0, kReplayScene = 0x350, kOwnerEntrance = 0x18F38, kOwnerEnding = 0x18F40;
// Whoever PES draws, a man of the match, of a scene or of a replay, is a draw::util::Human on one shared model per player.
constexpr uint64_t kManHuman = 0x7D0, kReplayManHuman = 0x48, kSceneManHuman = 0x48;
constexpr uint64_t kManFaceHands = 0x938, kSceneManFaceHands = 0x58, kReplayManFaceHands = 0x118;  // what moves his face and fingers
// A goal's scene: the director's FixDemoMatch, or the FixDemoReplay a replay ends with; the FixDemoMain it plays; that one's list of FixDemoHuman, with gaps.
constexpr uint64_t kPreReadStadium = 0x1437050C8, kStadiumId = 0x08;    // sys::PreReadStadium*; the stadium's number, u32
constexpr uint64_t kReplayManPosition = 0x2C, kReplayManHeading = 0x44, kReplayManId = 0x54, kReplayManBones = 0x1D0;
// PES's HUD (docs/ports/pes-port-MatchHud.md).
constexpr uint64_t kGameSlot = 0x1436F3DC8, kGameMatchInfo = 0x268, kInfoBlock = 0x10, kBlockHeader = 8, kInfoPeriod = 0x1168;
constexpr uint64_t kDataSlot = 0x143705E10, kDataTeams = 0x50, kTeams = 0x35960;  // the match's team data: two teams follow the chosen kits
