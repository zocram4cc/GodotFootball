// pes_match: PES's own match, run by the translated C++, one pes::MatchFrame per logic frame on the standard output.
//
//   pes_match STATE_DIR IMAGE [PES_ROOT] [--teams | --menu | --home TEAM --away TEAM] [--seed N]
//
// --teams: lists the install's teams by number, and exits with 3 when no match runs in the state. --menu: the same for the menus before a match (pes_match_teams.hpp). --home, --away: the numbers of two of them. PES takes the state's match down and loads theirs (docs/ports/pes-port-AnyTeams.md).
// PES_ROOT: the game's directory, for the files the match reads while it plays (a goal's scenes). Without it PES waits for them and goes on.
// STATE_DIR holds the match's memory: native_maps.txt and native_ctx.bin (native_replay.py writes both), mem.bin, and start.txt, whose lines are
//   set ADDRESS VALUE   a 4-byte word the state did not hold, both hex
//   at FRAME ADDRESS VALUE   a 4-byte word set before that frame (decimal, from 1)
//   post FRAME MESSAGE  a message PES's menus send into the match, sent in that frame
//   call FIRST LAST FUNCTION RCX   a function of PES's called before each of these frames
// IMAGE is the unpacked game image.
//
// The memory sits at the addresses it had in the game, which only a process of its own can promise. No page of it is executable: every
// instruction that runs is this program's. The pipe is the clock: a frame is computed as soon as there is room for it, so the match stays a
// few frames ahead of its reader, on a core of its own, and ends with it.
//
// ponytail: the match starts from a captured state. PES's own loading (docs/ports/pes-port-MatchLife.md 2, 3) replaces STATE_DIR.
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/personality.h>
#include <unistd.h>

#include <xmmintrin.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cctype>
#include <cstring>
#include <deque>
#include <ctime>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes/match_report.hpp"
#include "pes/guarded/guarded.hpp"
#include "pes/pes_replace.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_debug.hpp"
#include "pes_match_drawing.hpp"
#include "pes_match_emulate.hpp"
#include "pes_match_objects.hpp"
#include "pes_match_light.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_popups.hpp"
#include "pes_match_sound.hpp"
#include "pes_match_teams.hpp"
#include "pes/vfs.hpp"
#include "pes_dispatch.hpp"
#include "pes_native.hpp"
#include "pes_state.hpp"

void pes_fn_14195D010(PesState& s);
extern "C" const char __executable_start;
void pes_fn_1414A8790(PesState& s);
void pes_fn_1415A756C(PesState& s);
void pes_fn_141B4B560(PesState& s);

namespace {

constexpr uint64_t kPage = 0x1000;
constexpr uint64_t kImageBase = 0x140000000;
constexpr uint64_t kTebStackBase = 0x08, kTebStackLimit = 0x10;          // NT_TIB: the thread's stack range
constexpr uint64_t kGraphRun = 0x141B4F730, kKernelFrame = 0x141B55FB0;  // one run of the frame's job graph; its caller, which readies it first
constexpr uint64_t kGraphWorkers = 0x78;                                 // graph: how many workers share the next run (0: the caller does it all)
constexpr uint64_t kOsArena = 0x3000000000, kOsArenaBytes = 0x100000000;  // import_stubs.json os_arena: what the VirtualAlloc model hands out
constexpr uint64_t kFadeTick = 0x141F16540;                              // (fade, xmm1 = seconds)
constexpr float kDrawStep_s = 1.0f / 60.0f;                              // PES draws at 60 Hz
constexpr unsigned kFrameLimit_s = 20;  // a frame takes milliseconds, the first one reads its pages from the disk: one that takes this long loops
// PES's file reader: 0x1414A8790 makes a handle for a path; a worker thread reads and unpacks it, which here happens between two frames.
constexpr uint64_t kReadFile = 0x1414A9280, kUnpackFile = 0x1414A8F10;  // rcx: the handle
constexpr uint64_t kFileState = 0x08;                                   // a byte: 2 to be read, 5 to be unpacked, 3 and 4 on the way
constexpr uint8_t kToRead = 2, kToUnpack = 5;                          // 0: made, not submitted yet, which may take some frames
// PES's two file threads (sys::FileReadProcessThread, sys::FilePostProcessThread) take a file from their list and read or unpack it. Loading a match waits
// until both lists are empty (0x14149ACB0). 0x1414B0DE0(thread, file) takes one out and says whether it was there.
constexpr uint64_t kReadThread = 0x143705DC8, kUnpackThread = 0x143705DD0, kTakeFromList = 0x1414B0DE0;
constexpr uint64_t kSceneCameraKey = 0x14213A180;  // the first function only a goal's scene reaches: a camera key between two others
constexpr char kCpkPrefixes[][9] = {"cpk_dat/", "cpk_snd/"};  // 0x1414A22E0 takes the first off before it asks for the file; the sound asks with its own
enum { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI };

// The match in PES's memory (docs/ports/pes-port-MatchInGf.md).
constexpr uint64_t kMatchSlot = 0x1436F3F78, kMenSlots = 0x1436F3FC0;  // match::Match*; its 25 men: 22 match::Player*, then the officials
constexpr uint64_t kManId = 0x20, kManAnime = 0x7D8;                   // match::Player: PES's player number; match::AnimePlayer*
constexpr uint64_t kAnimeBody = 0xA08;                                 // AnimePlayer: And::cobra::BodyAnimControl*
constexpr uint64_t kBodyRotations = 0x20, kBodyControl = 0x88, kBodyPlacement = 0x188;
constexpr uint64_t kControlPositions = 0x50;
constexpr uint64_t kPlacementForward = 0xC0, kPlacementPosition = 0xD0;  // the world matrix: its z row (the way he faces), his place
constexpr uint64_t kJointStride = 16;
// match::CameraListener* and its references to match::registry's records: a table that names the record's type, a switch, the record. The
// ball's stands in the object the listener points to at +0x40; that one stays when another match is loaded, the listener is a new one.
constexpr uint64_t kMatchCameraListener = 0x7A0, kListenerWorld = 0x40, kWorldBall = 0x118, kBallReferenceVtable = 0x14259AFB0, kReferenceRecord = 0x10;
// The camera (docs/ports/pes-port-MatchCamera.md): a list of views, the last one is on the screen (0x141EAFDD0).
constexpr uint64_t kViews = 0x1437F4A08, kViewCount = 0x1437F4A10;            // the list's end node (its +8: the last node), and its length
constexpr uint64_t kNodeBefore = 0x08, kNodeView = 0x10, kViewCamera = 0x10;  // view: its cobra::rc::camera::CameraImpl
constexpr uint64_t kCameraEye = 0x10, kCameraTarget = 0x1C, kCameraUp = 0x28, kCameraNear = 0x34, kCameraFar = 0x38, kCameraFov = 0x40;
constexpr uint64_t kCameraMoved = 0x58;  // a byte, by 0x141EAF630: 0 when the eye went 4 m or more in this frame, or its owner says it cut
// The screen fades that keep a picture (their drawing: 0x141F17B70, 0x141F17110). state 2: the kept picture alone; 3: it goes (0x141F162D0).
constexpr uint64_t kCrossFadeVtable = 0x142B9EB50, kWipeVtable = 0x142B9E938;
constexpr uint64_t kFadeState = 0x08, kFadeLasts_s = 0x0C, kFadeElapsed_s = 0x10, kFadeAhead_s = 0x14;
constexpr int32_t kFadeKeeps = 2, kFadeGoes = 3;
// The replay (docs/ports/pes-port-MatchCamera.md): its people and ball are objects of its own, played from the recorder's buffer.
constexpr uint64_t kMatchOwner = 0x1437F89E0, kOwnerReplay = 0x138;                    // game_mode::MatchListener; its match::Replay while there is one
constexpr uint64_t kOwnerState = 0x28, kOwnerStep = 0x29, kOwnerCommand = 0x2C;
constexpr uint64_t kReplayView = 0x20, kReplayBall = 0x170, kReplayMen = 0x178;        // match::ReplayBall, 25 match::ReplayHuman in the men's order
// Whoever PES draws, a man of the match, of a scene or of a replay, is a draw::util::Human on one shared model per player.
constexpr uint64_t kManHuman = 0x7D0, kReplayManHuman = 0x48, kSceneManHuman = 0x48;
constexpr uint64_t kHumanModel = 0x148, kHumanBones = 0x150;  // cobra::rc::scene::CharacterImpl; the ring of his finished poses
constexpr uint64_t kModelShown = 0x25;                        // CharacterImpl: a byte
constexpr uint64_t kRingOf = 0x08, kRingSets = 0x08, kRingSetsEnd = 0x10, kRingNext = 0x20;  // manager: its ring; the ring's sets, the next to be written
constexpr uint64_t kManFaceHands = 0x938, kSceneManFaceHands = 0x58, kReplayManFaceHands = 0x118;  // what moves his face and fingers
constexpr uint64_t kFaceHandsHands = 0x48;  // its ring of hands: the left and the right one after the other
// A goal's scene: the director's FixDemoMatch, or the FixDemoReplay a replay ends with; the FixDemoMain it plays; that one's list of FixDemoHuman, with gaps.
constexpr uint64_t kPreReadStadium = 0x1437050C8, kStadiumId = 0x08;    // sys::PreReadStadium*; the stadium's number, u32
constexpr uint64_t kDirector = 0x1436F3F88, kDirectorScene = 0x1E0, kReplayScene = 0x350, kOwnerEntrance = 0x18F38, kSceneMain = 0xE0, kMainMen = 0xC70, kMainMenEnd = 0xC78;
constexpr uint64_t kSceneManPosition = 0x08, kSceneManHeading_deg = 0x14, kSceneManId = 0x374, kSceneManPlays = 0x41A;
constexpr float kRadPerDegree = 3.14159265f / 180;
constexpr uint64_t kReplayBallPosition = 0x20, kReplayBallRotation = 0x2C;  // 0x14217C9B0 turns it between two recorded ones
constexpr uint64_t kReplayManPosition = 0x2C, kReplayManHeading = 0x44, kReplayManId = 0x54, kReplayManBones = 0x1D0;
constexpr uint64_t kBonesJoints = 0x10;                  // CharacterBonesRotTrans: a rotation and a position, 16 bytes each, for every joint but the body
constexpr int kBodyJoint = 0, kMiddleJoint = 8;          // the body has no bone; it is where the middle joint is
constexpr uint64_t kBallVtable = 0x14259AF10, kBallData = 0x10;     // Copy<BallInfo> and the memory of its two copies (0x14042F230), a place of its own
constexpr uint64_t kBallPosition = 0x8C, kBallRotation = 0x98;       // in there: sample 0 of the ball's predicted path: where it is now

// PES's HUD (docs/ports/pes-port-MatchHud.md).
constexpr uint64_t kGameSlot = 0x1436F3DC8, kGameMatchInfo = 0x268, kInfoBlock = 0x10, kBlockHeader = 8, kInfoPeriod = 0x1168;
constexpr uint64_t kMenuSlot = 0x1436F9B38, kMenuShortNames = 0x90, kMenuNameStride = 0x20, kMenuScreens = 0x58;  // the menu system's object
constexpr uint64_t kScreenRecord = 0x1818, kScreenPlates = 0x11A8;  // match2D::Screen::Manager: the record its screens read; the two NamePlates
constexpr uint64_t kRadarShown = 0x00, kPlateState = 0x4F0, kPlateStride = 0x3C, kPlateCard = 0x18, kPlateBlocks = 0x858, kPlateBlockStride = 0x44;
constexpr uint64_t kAttackLevel = 0x57C, kAttackStride = 0x10, kTactics = 0x598, kTacticsStride = 0x128, kTacticStride = 0x48;
constexpr uint64_t kScoreShown = 0x9C, kScore = 0x9E, kClock = 0xA0, kIsOver = 0xA4, kCards = 0xB0, kAddedShown = 0x114, kAdded = 0x118, kOver = 0x11C,
                   kLongExtraTime = 0x2DA8;
constexpr uint64_t kPlateStamina = 0x19, kPalette = 0x1434C08D0;  // 0x1420E1610: which of PES's colours the gauge has, 4 bytes each
constexpr uint32_t kStaminaLow = 0x10, kColourLow = 0x3B, kColourHigh = 0x3E;
// The name over the man in control (0x1420DD3E0, 0x1420DC6A0): model2D::ModelCursorName and its node for each side.
constexpr uint64_t kScreenCursorName = 0x1248, kCursorNameNodes = 0x100, kNodeMiddle = 0x2C, kControlShown = 0x4B0, kControlStride = 0x20;
constexpr uint64_t kInfoSceneStands = 0x177F, kInfoNoNames = 0x1777, kNamesOff = 0x13016;
constexpr uint64_t kPlateTeam = 0x50, kPlateNumber = 0xB0, kPlateName = 0xB8;  // match2D::NamePlate: what it shows; the name is a std::string
constexpr uint64_t kLicence = 0x1437F965C, kPesOwnScoreboard = 0x1437F968A;
constexpr uint64_t kDataSlot = 0x143705E10, kDataTeams = 0x50, kTeams = 0x35960;  // the match's team data: two teams follow the chosen kits
constexpr uint64_t kTeamsKits = 0x120, kTeamsFirst = 0x138, kTeamStride = 0x690, kTeamKitColours = 0x5D8;
constexpr uint64_t kRadarChoice = 0x1300E, kRadarColours = 0x1437065E0;  // the user's colour for each side; PES's ten colours, 4 floats each
constexpr int kColourChoices = 10;
// How the men are dressed (docs/ports/pes-port-MatchPeople.md).
constexpr uint64_t kUniformSlot = 0x1437F5C08, kUniformImpl = 0x8;           // draw::util::Uniform*, its Impl*
constexpr uint64_t kUniformKits = 0x10, kUniformCompetitions = 0x20;         // Impl: four kit ids; the two teams' competition codes
constexpr uint64_t kOfficialColours = 0x1437F4868, kColoursOwner = 0x8, kColoursMap = 0x28;  // RefereeColor.bin as std::map<category, colours>
constexpr uint64_t kNodeLeft = 0x0, kNodeParent = 0x8, kNodeRight = 0x10, kNodeIsNil = 0x19, kNodeKey = 0x1C, kNodeValue = 0x20;  // MSVC's tree
constexpr uint64_t kOfficialKitPick = 0x14152B2C0;                           // (colours): which of them stands out best from both teams' shirts
constexpr const char* kOfficialKitPath = "common/character0/model/character/uniform/team/referee/referee";
constexpr uint64_t kDatabaseSlot = 0x143705E10;                              // the edit data: +0x48 players and teams, +0x60 appearances
constexpr uint64_t kDatabasePlayers = 0x48, kPlayersTable = 0x30, kPlayerStride = 0x17C, kPlayerPrintName = 0x45, kPrintNameMax = 61;
constexpr uint64_t kDatabaseLooks = 0x60, kLooksTable = 0x50910;
constexpr uint64_t kManNumber = 0x7C;                                        // match::Player: shirt number

[[noreturn]] void Die(const char* what, unsigned long long at = 0) {
  std::fprintf(stderr, "pes_match: %s (%#llx)\n", what, at);
  std::_Exit(1);
}

struct Context {  // native_ctx.bin
  uint64_t entry, ret, teb, flags, mxcsr;
  uint64_t gpr[16];
  uint64_t xmm[16][2];
};

Context g_start;
PesState g_state;
int g_frame = 0;
float g_frame_ms = 0;  // what the last logic frame took

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

// ---- memory ----

constexpr int kSavedArena = 2;
struct Range { uint64_t va, size; off_t at; };
std::vector<Range> g_ranges, g_over;  // what this process holds of PES's memory; what a saved state lays over the reserved arenas
int g_mem = -1;

void Map(const std::string& dir, const char* image) {
  const int ctx = open((dir + "/native_ctx.bin").c_str(), O_RDONLY), mem = open((dir + "/mem.bin").c_str(), O_RDONLY),
            exe = open(image, O_RDONLY);
  if (ctx < 0 || read(ctx, &g_start, sizeof g_start) != ssize_t(sizeof g_start)) Die("the state has no native_ctx.bin");
  if (mem < 0 || exe < 0) Die("the state's mem.bin or the image cannot be opened");
  FILE* maps = std::fopen((dir + "/native_maps.txt").c_str(), "r");
  if (!maps) Die("the state has no native_maps.txt");
  unsigned long long va, size, offset;
  int source;  // 0: mem.bin, 1: the image, kSavedArena: mem.bin, over an arena this program reserves
  while (std::fscanf(maps, "%llx %llx %llx %d", &va, &size, &offset, &source) == 4) {
    if (source == kSavedArena) {
      g_over.push_back({va, size, off_t(offset)});
      continue;
    }
    g_ranges.push_back({va, size, 0});
    if (mmap(reinterpret_cast<void*>(va), size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED_NOREPLACE | MAP_NORESERVE, source ? exe : mem,
             off_t(offset)) != reinterpret_cast<void*>(va))
      Die("a range of the state is taken in this process", va);
  }
  std::fclose(maps);
  g_mem = mem;
  // Windows commits a stack on demand: back the reserve the game's thread has not touched yet.
  const uint64_t top = At<uint64_t>(g_start.teb + kTebStackBase);
  for (uint64_t p = At<uint64_t>(g_start.teb + kTebStackLimit) & ~(kPage - 1); p < top; p += kPage)
    if (mmap(reinterpret_cast<void*>(p), kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == reinterpret_cast<void*>(p))
      g_ranges.push_back({p, kPage, 0});
  if (mmap(reinterpret_cast<void*>(kOsArena), kOsArenaBytes, PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != reinterpret_cast<void*>(kOsArena))
    Die("the system memory's range is taken in this process", kOsArena);
}

// PES's heap methods, on memory of our own beside the state's blocks. A block's size is kept in the 16 bytes before it.
// ponytail: freed blocks are reused for the same size only, and a block the state brought along is never reused: a state that runs for
// hours would need PES's own coalescing.
class Heap {
 public:
  void Reserve() {
    if (mmap(reinterpret_cast<void*>(PesHeap::kArenaVa), kBytes, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != reinterpret_cast<void*>(PesHeap::kArenaVa))
      Die("the heap's range is taken in this process", PesHeap::kArenaVa);
  }
  uint64_t Alloc(uint64_t size, uint64_t align) {
    size = (std::max<uint64_t>(size, 1) + kUnit - 1) & ~(kUnit - 1);
    uint64_t to = kUnit;
    while (to < align) to *= 2;
    std::vector<uint64_t>& free = free_[size];
    for (size_t i = free.size(); i-- > 0;)
      if (free[i] % to == 0) {
        const uint64_t va = free[i];
        free[i] = free.back();
        free.pop_back();
        std::memset(reinterpret_cast<void*>(va), 0, size);  // PesHeap::Alloc's contract: a block is zero
        pes::HeapTaken(va, size);
        return va;
      }
    const uint64_t va = (next_ + kUnit + to - 1) & ~(to - 1);
    if (va + size > PesHeap::kArenaVa + kBytes) Die("the heap is full; bytes asked", size);
    next_ = va + size;
    std::memcpy(reinterpret_cast<void*>(va - kUnit), &size, sizeof size);
    pes::HeapTaken(va, size);
    return va;
  }
  uint64_t Resize(uint64_t va, uint64_t size) {
    if (va && !Holds(va)) Die("realloc of a block the state brought along", va);
    const uint64_t to = Alloc(size, kUnit);
    if (va) std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(va), std::min(size, At<uint64_t>(va - kUnit)));
    Free(va);
    return to;
  }
  static bool Holds(uint64_t va) { return va >= PesHeap::kArenaVa && va < PesHeap::kArenaVa + kBytes; }
  uint64_t Used() const { return next_ - PesHeap::kArenaVa; }
  void Write(FILE* to) const {
    std::fprintf(to, "%llx\n", static_cast<unsigned long long>(next_));
    for (const auto& [size, blocks] : free_)
      for (uint64_t va : blocks) std::fprintf(to, "%llx %llx\n", static_cast<unsigned long long>(size), static_cast<unsigned long long>(va));
  }
  void Read(FILE* from) {
    unsigned long long size, va;
    if (std::fscanf(from, "%llx", &va) != 1) Die("the state's heap.txt is empty");
    next_ = va;
    while (std::fscanf(from, "%llx %llx", &size, &va) == 2) free_[size].push_back(va);
  }
  void Free(uint64_t va) {
    if (va) pes::HeapGivenBack(va);
    if (Holds(va)) free_[At<uint64_t>(va - kUnit)].push_back(va);
  }

 private:
  static constexpr uint64_t kBytes = 4ULL << 30;
  static constexpr uint64_t kUnit = PesHeap::kMinAlign;
  uint64_t next_ = PesHeap::kArenaVa;
  std::map<uint64_t, std::vector<uint64_t>> free_;
} g_heap;

// ---- the game's files ----

class GameFiles : public PesFileSource {
 public:
  void Mount(const char* root) {
    std::string error;
    if (!vfs_.Mount(root, &error)) Die(("the game's files: " + error).c_str());
    pes_service_set_file_source(this);
    mounted_ = true;
    constexpr std::string_view kCommentary = "/sound/config/Rc/rc_config.bin";
    for (const std::string& path : vfs_.List(""))
      if (path.ends_with(kCommentary)) language_ = path.substr(0, path.size() - kCommentary.size());
  }
  // A file the install lacks is never read: PES waits for it as long as it would for a slow disk, and goes on without it.
  void Queue(uint64_t handle, const char* path) {
    path = InPacks(path);
    if (!mounted_) return;
    std::erase_if(waiting_, [&](const Asked& w) { return w.handle == handle; });  // the address may have been another file's
    std::erase(absent_, handle);
    if (std::string_view(path).ends_with(".fdc")) opened_.push_back(scene_file_ = path);
    if (vfs_.Exists(Installed(path))) waiting_.push_back({handle, 0, path});
    else lacking_ = path, absent_.push_back(handle), std::fprintf(stderr, "pes_match: frame %d: PES asks for a file the install lacks: %s\n", g_frame, path);
  }
  static const char* InPacks(const char* path) {  // without what PES puts before a file of its packs
    for (const char* prefix : kCpkPrefixes)
      if (const size_t size = std::strlen(prefix); !std::strncmp(path, prefix, size)) return path + size;
    return path;
  }
  bool Drop(uint64_t handle) {  // PES cannot wait for it to be read between two frames; false: there is none, or the install lacks it
    return std::erase_if(waiting_, [&](const Asked& w) { return w.handle == handle; }) != 0;
  }
  struct Asked { uint64_t handle, vtable; std::string path; };  // the vtable the finished object has: another one there later means it was given back
  std::vector<Asked> Take() { return std::exchange(waiting_, {}); }
  void Wait(Asked file) { waiting_.push_back(std::move(file)); }
  std::vector<uint64_t>& Absent() { return absent_; }  // files the install lacks that may still stand in the reader's list
  void TellCuts(pes::MatchCuts& cuts) {
    cuts.count = 0;
    for (; cuts.count < pes::MatchCuts::kMost && !opened_.empty(); opened_.pop_front())
      if (opened_.front().size() < pes::MatchCuts::kLength) std::strcpy(cuts.file[cuts.count++], opened_.front().c_str());
  }
  MatchRun Report() const {
    MatchRun run{g_frame_ms, {}, lacking_, scene_file_};
    for (const Asked& file : waiting_) run.waiting.push_back(file.path);
    return run;
  }

  int64_t Size(const char* path) override { return Load(path) ? int64_t(bytes_.size()) : -1; }
  int64_t Read(const char* path, uint64_t offset, uint8_t* dst, uint64_t n) override {
    if (!Load(path) || offset > bytes_.size()) return -1;
    n = std::min<uint64_t>(n, bytes_.size() - offset);
    std::memcpy(dst, bytes_.data() + offset, n);
    return int64_t(n);
  }

 private:
  // The commentary's files are asked for in the folder "xxx", which stands for its language: the install has one of them.
  std::string Installed(const std::string& path) const { return path.starts_with("xxx/") ? language_ + path.substr(3) : path; }
  bool Load(const char* path) {
    if (path == loaded_) return true;
    std::string error;
    auto bytes = vfs_.Read(Installed(path), &error);
    if (!bytes) return false;
    bytes_ = std::move(*bytes);
    loaded_ = path;
    return true;
  }
  pes::PesVfs vfs_;
  bool mounted_ = false;
  std::vector<Asked> waiting_;
  std::vector<uint64_t> absent_;
  std::string lacking_, scene_file_, language_;
  std::deque<std::string> opened_;  // cut files no frame has told of yet
  std::string loaded_;
  std::vector<uint8_t> bytes_;
} g_files;

void CopyText(uint64_t string, char* to, size_t room);

// ---- the C runtime calls the layer has no model for: rcx, rdx or xmm0, xmm1 in, rax or xmm0 out ----

const char* Text(uint64_t va) { return reinterpret_cast<const char*>(va); }
int Char(const PesState& s) { return int(uint32_t(s.gpr[RCX])); }
bool Ascii(int c) { return c >= 0 && c < 0x80; }
void Atol(PesState& s) { s.gpr[RAX] = uint32_t(std::clamp<long long>(std::strtoll(Text(s.gpr[RCX]), nullptr, 10), INT32_MIN, INT32_MAX)); }
void Atof(PesState& s) { s.set_x_f64(0, std::strtod(Text(s.gpr[RCX]), nullptr)); }
void Fmodf(PesState& s) { s.set_x_f32(0, std::fmod(s.x_f32(0), s.x_f32(1))); }
void Pow(PesState& s) { s.set_x_f64(0, std::pow(s.x_f64(0), s.x_f64(1))); }  // only the officials' kit pick asks for it
void Ceil(PesState& s) { s.set_x_f64(0, std::ceil(s.x_f64(0))); }
void Floor(PesState& s) { s.set_x_f64(0, std::floor(s.x_f64(0))); }
void Strcmp(PesState& s) {
  const int d = std::strcmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]));
  s.gpr[RAX] = uint32_t((d > 0) - (d < 0));
}
// The answers are ucrtbase's class bits (_DIGIT; _UPPER, _LOWER; _PUNCT; _HEX; _CONTROL) in the C locale.
void Isdigit(PesState& s) { s.gpr[RAX] = Char(s) >= '0' && Char(s) <= '9' ? 0x4 : 0; }
void Isalpha(PesState& s) { s.gpr[RAX] = Char(s) >= 'A' && Char(s) <= 'Z' ? 0x1 : Char(s) >= 'a' && Char(s) <= 'z' ? 0x2 : 0; }
void Isupper(PesState& s) { s.gpr[RAX] = Char(s) >= 'A' && Char(s) <= 'Z' ? 0x1 : 0; }
void Islower(PesState& s) { s.gpr[RAX] = Char(s) >= 'a' && Char(s) <= 'z' ? 0x2 : 0; }
void Isalnum(PesState& s) { Char(s) >= '0' && Char(s) <= '9' ? Isdigit(s) : Isalpha(s); }
void Ispunct(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && std::ispunct(Char(s)) ? 0x10 : 0; }
void Isxdigit(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && std::isxdigit(Char(s)) ? 0x80 : 0; }
void Iscntrl(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && (Char(s) < 0x20 || Char(s) == 0x7F) ? 0x20 : 0; }
void CreateLocale(PesState& s) {
  static uint64_t c_locale[2];  // a handle only: every call that would read it is modelled in the C locale
  s.gpr[RAX] = reinterpret_cast<uint64_t>(c_locale);
}
void FreeLocale(PesState&) {}
void Sleep(PesState&) {}  // one thread: nobody to wait for
// Windows' locks: with one thread nobody ever waits, only the record is made as Windows makes it (nobody in it: count -1).
void InitializeLock(PesState& s) {
  constexpr uint64_t kRecordBytes = 0x28, kLockCount = 8;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kRecordBytes);
  s.wr(s.gpr[RCX] + kLockCount, uint32_t(-1), 4);
  s.gpr[RAX] = 1;
}
void Yes(PesState& s) { s.gpr[RAX] = 1; }
void MakeMutex(PesState& s) { s.gpr[RAX] = 1; }  // a handle: nobody else is here to hold one, and the layer lets every wait through
void Modf(PesState& s) {  // (x, where the whole part goes): the rest
  double whole;
  const double rest = std::modf(s.x_f64(0), &whole);
  std::memcpy(reinterpret_cast<void*>(s.gpr[RDX]), &whole, sizeof whole);
  s.set_x_f64(0, rest);
}
void Frexp(PesState& s) {  // (x, where the exponent goes): the mantissa
  int exponent;
  s.set_x_f64(0, std::frexp(s.x_f64(0), &exponent));
  s.wr(s.gpr[RDX], uint32_t(exponent), 4);
}
// strncpy_s and strncat_s (to, room, from, count), strcpy_s's cousins: the text and its end fit, or the target becomes empty; count -1 cuts to what fits.
void Append(PesState& s, size_t held, uint64_t count) {
  constexpr uint64_t kTruncate = ~0ull;
  constexpr uint32_t kRange = 34, kCut = 80;  // ERANGE, STRUNCATE
  char* to = reinterpret_cast<char*>(s.gpr[RCX]);
  const char* from = Text(s.gpr[8]);
  const uint64_t room = s.gpr[RDX];
  uint64_t size = ::strnlen(from, count == kTruncate ? room : count);
  s.gpr[RAX] = 0;
  if (held + size >= room) {
    s.gpr[RAX] = count == kTruncate ? kCut : kRange;
    if (count != kTruncate) return void(to[0] = 0);
    size = room - held - 1;
  }
  std::memcpy(to + held, from, size);
  to[held + size] = 0;
}
void StrncpyS(PesState& s) { Append(s, 0, s.gpr[9]); }
void StrncatS(PesState& s) { Append(s, ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]), s.gpr[9]); }
void StrcatS(PesState& s) { Append(s, ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]), ~0ull - 1); }
void Strncpy(PesState& s) { std::strncpy(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[8]), s.gpr[RAX] = s.gpr[RCX]; }
void Strncat(PesState& s) { std::strncat(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[8]), s.gpr[RAX] = s.gpr[RCX]; }
void Strnlen(PesState& s) { s.gpr[RAX] = ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]); }
void Strspn(PesState& s) { s.gpr[RAX] = std::strspn(Text(s.gpr[RCX]), Text(s.gpr[RDX])); }
void Strcspn(PesState& s) { s.gpr[RAX] = std::strcspn(Text(s.gpr[RCX]), Text(s.gpr[RDX])); }
void Strpbrk(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strpbrk(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void Stricmp(PesState& s) { s.gpr[RAX] = uint32_t(::strcasecmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void Strnicmp(PesState& s) { s.gpr[RAX] = uint32_t(::strncasecmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[8])); }
void Wcslen(PesState& s) { s.gpr[RAX] = std::char_traits<char16_t>::length(reinterpret_cast<const char16_t*>(s.gpr[RCX])); }
uint64_t CallBack(PesState& s, uint64_t va, uint64_t rcx, uint64_t rdx) {  // a function of PES's, called from inside one of the system's
  constexpr uint64_t kCall_bytes = 0x40;  // the return address and the callee's room for its arguments, kept on a boundary of 16
  s.gpr[RSP] -= kCall_bytes;
  s.wr(s.gpr[RSP], 0, 8);
  s.gpr[RCX] = rcx, s.gpr[RDX] = rdx;
  pes_dispatch_lookup(va).fn(s);
  s.gpr[RSP] += kCall_bytes;
  return s.gpr[RAX];
}
// The C++ library's text streams (MSVCP140), as far as PES makes and unmakes one: the fields its constructors set, in its classes' places. The class tables
// PES writes itself right after; the locale stays 0.
void MakeStreambuf(PesState& s) {
  constexpr uint64_t kFields = 0x08, kPointers = 0x18, kCounts = 0x48, kCountPointers = 0x50, kEnd = 0x68;
  const uint64_t self = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(self + kFields), 0, kEnd - kFields);
  constexpr uint64_t kPointsTo[][2] = {{0, 0x08}, {8, 0x10}, {0x20, 0x28}, {0x28, 0x30}};  // from kPointers on: read and write, first and next
  for (const auto& p : kPointsTo) s.wr(self + kPointers + p[0], self + p[1], 8);
  s.wr(self + kCountPointers, self + kCounts, 8), s.wr(self + kCountPointers + 8, self + kCounts + 4, 8);
  s.gpr[RAX] = self;
}
void MakeOstream(PesState& s) {  // (stream, streambuf, standard); its table of bases names the place of the ios
  constexpr uint64_t kState = 0x10, kFormat = 0x18, kPrecision = 0x20, kBuffer = 0x48, kFill = 0x58, kIosBytes = 0x60;
  constexpr uint32_t kBad = 4, kSkipDecimal = 0x201;
  constexpr uint64_t kDigits = 6;
  const uint64_t ios = s.gpr[RCX] + int32_t(At<uint32_t>(At<uint64_t>(s.gpr[RCX]) + 4));
  std::memset(reinterpret_cast<void*>(ios + 8), 0, kIosBytes - 8);
  s.wr(ios + kState, s.gpr[RDX] ? 0 : kBad, 4), s.wr(ios + kFormat, kSkipDecimal, 4), s.wr(ios + kPrecision, kDigits, 8);
  s.wr(ios + kBuffer, s.gpr[RDX], 8), s.wr(ios + kFill, ' ', 1);
  s.gpr[RAX] = s.gpr[RCX];
}
void MakeIostream(PesState& s) {  // (stream, streambuf, standard): the count of what was read last, then as the other
  s.wr(s.gpr[RCX] + 8, 0, 8);
  MakeOstream(s);
}
void Unmake(PesState&) {}
bool Put(PesState& s, uint64_t buffer, uint8_t c) {  // streambuf::sputc: into the room the buffer has, else to its owner's overflow
  constexpr uint64_t kNext = 0x40, kLeft = 0x58, kOverflow = 3 * 8;
  constexpr uint32_t kEof = ~0u;
  const uint64_t next = At<uint64_t>(buffer + kNext), left = At<uint64_t>(buffer + kLeft);
  if (!At<uint64_t>(next) || int32_t(At<uint32_t>(left)) <= 0) return uint32_t(CallBack(s, At<uint64_t>(At<uint64_t>(buffer) + kOverflow), buffer, c)) != kEof;
  s.wr(At<uint64_t>(next), c, 1);
  s.wr(next, At<uint64_t>(next) + 1, 8), s.wr(left, At<uint32_t>(left) - 1, 4);
  return true;
}
void Sputc(PesState& s) {
  const uint8_t c = uint8_t(s.gpr[RDX]);
  s.gpr[RAX] = Put(s, s.gpr[RCX], c) ? c : ~0u;
}
void Sputn(PesState& s) {
  const uint64_t buffer = s.gpr[RCX], from = s.gpr[RDX], size = s.gpr[8];
  uint64_t put = 0;
  while (put < size && Put(s, buffer, At<uint8_t>(from + put))) ++put;
  s.gpr[RAX] = put;
}
void ForwardSputn(PesState& s) {
  constexpr uint64_t kXsputn = 9 * 8;
  pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(s.gpr[RCX]) + kXsputn)).fn(s);
}  // streambuf::sputn: xsputn of the buffer's class
void Setstate(PesState& s) {  // (ios, state, throw again): PES asks for no exceptions
  constexpr uint64_t kState = 0x10;
  s.wr(s.gpr[RCX] + kState, At<uint32_t>(s.gpr[RCX] + kState) | uint32_t(s.gpr[RDX]), 4);
}
// std::setw: PES calls the function in the pair it gets back, (ios, value).
constexpr uint64_t kIosWidth = 0x28, kSetw = 0x14252F990;  // the slot's own address stands for that function: nothing else is ever called there
void Setw(PesState& s) {
  s.wr(s.gpr[RCX], kSetw, 8), s.wr(s.gpr[RCX] + 8, uint64_t(int64_t(int32_t(s.gpr[RDX]))), 8);
  s.gpr[RAX] = s.gpr[RCX];
}
void SetWidth(PesState& s) { s.wr(s.gpr[RCX] + kIosWidth, s.gpr[RDX], 8); }
// ostream << a whole number of 32 bits, as the streams of MakeOstream are set: decimal, filled up on the left. Whether PES's entry takes signed ones is not
// known, and the one caller seen writes a stadium's number.
void PutNumber(PesState& s) {
  constexpr uint64_t kBuffer = 0x48, kFill = 0x58;
  const uint64_t stream = s.gpr[RCX], ios = stream + int32_t(At<uint32_t>(At<uint64_t>(stream) + 4)), buffer = At<uint64_t>(ios + kBuffer);
  if (int32_t(s.gpr[RDX]) < 0) Die("a stream is given a number above 31 bits", s.gpr[RDX]);
  std::string digits = std::to_string(uint32_t(s.gpr[RDX]));
  const uint64_t width = At<uint64_t>(ios + kIosWidth);
  if (digits.size() < width) digits.insert(0, width - digits.size(), char(At<uint8_t>(ios + kFill)));
  for (char c : digits) Put(s, buffer, uint8_t(c));
  s.wr(ios + kIosWidth, 0, 8);
  s.gpr[RAX] = stream;
}
void No(PesState& s) { s.gpr[RAX] = 0; }
// qsort(base, count, width, compare), compare a function of PES's. ucrtbase's own steps (a quicksort around the middle of three, short stretches by choosing
// the greatest), because the order in which equal entries end up depends on them.
struct Sorter {
  PesState& s;
  uint64_t width, compare;
  int Compare(uint64_t a, uint64_t b) { return int(uint32_t(CallBack(s, compare, a, b))); }
  void Swap(uint64_t a, uint64_t b) {
    if (a != b) std::swap_ranges(reinterpret_cast<char*>(a), reinterpret_cast<char*>(a) + width, reinterpret_cast<char*>(b));
  }
  void Sort(uint64_t lo, uint64_t hi) {  // the first and the last entry
    constexpr uint64_t kShort = 8;
    const uint64_t count = (hi - lo) / width + 1;
    if (count <= kShort) {
      for (; hi > lo; hi -= width) {
        uint64_t greatest = lo;
        for (uint64_t p = lo + width; p <= hi; p += width)
          if (Compare(p, greatest) > 0) greatest = p;
        Swap(greatest, hi);
      }
      return;
    }
    uint64_t mid = lo + count / 2 * width;
    if (Compare(lo, mid) > 0) Swap(lo, mid);
    if (Compare(lo, hi) > 0) Swap(lo, hi);
    if (Compare(mid, hi) > 0) Swap(mid, hi);
    uint64_t low = lo, high = hi;
    for (;;) {
      if (mid > low) do low += width; while (low < mid && Compare(low, mid) <= 0);
      if (mid <= low) do low += width; while (low <= hi && Compare(low, mid) <= 0);
      do high -= width; while (high > mid && Compare(high, mid) > 0);
      if (high < low) break;
      Swap(low, high);
      if (mid == high) mid = low;
    }
    high += width;
    if (mid < high) do high -= width; while (high > mid && Compare(high, mid) == 0);
    if (mid >= high) do high -= width; while (high > lo && Compare(high, mid) == 0);
    if (lo < high) Sort(lo, high);
    if (low < hi) Sort(low, hi);
  }
};
void Qsort(PesState& s) {
  const uint64_t base = s.gpr[RCX], count = s.gpr[RDX], width = s.gpr[8];
  if (count > 1 && width) Sorter{s, width, s.gpr[9]}.Sort(base, base + width * (count - 1));
}
void Ldexp(PesState& s) { s.set_x_f64(0, std::ldexp(s.x_f64(0), int(uint32_t(s.gpr[RDX])))); }
// Of these the last bit can differ from ucrtbase's; none has been asked for in a match so far.
template <float (*kOf)(float)>
void OfFloat(PesState& s) { s.set_x_f32(0, kOf(s.x_f32(0))); }
template <float (*kOf)(float, float)>
void OfFloats(PesState& s) { s.set_x_f32(0, kOf(s.x_f32(0), s.x_f32(1))); }
template <double (*kOf)(double)>
void OfDouble(PesState& s) { s.set_x_f64(0, kOf(s.x_f64(0))); }
void LocalTime(PesState& s) {  // rcx: a SYSTEMTIME; the date on the match's record (0x14213A420)
  timespec now;
  clock_gettime(CLOCK_REALTIME, &now);
  tm t;
  localtime_r(&now.tv_sec, &t);
  constexpr int kFirstYear = 1900;
  constexpr long kNsPerMs = 1'000'000;
  const uint16_t fields[] = {uint16_t(t.tm_year + kFirstYear), uint16_t(t.tm_mon + 1), uint16_t(t.tm_wday), uint16_t(t.tm_mday),
                             uint16_t(t.tm_hour), uint16_t(t.tm_min), uint16_t(t.tm_sec), uint16_t(now.tv_nsec / kNsPerMs)};
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), fields, sizeof fields);
}
void Chkstk(PesState&) {}  // touches the stack's pages below rsp, changes no register
// The layer copies in place where PES calls these; here a jump of the packer's enters them.
void Memcpy(PesState& s) {
  std::memmove(reinterpret_cast<void*>(s.gpr[RCX]), reinterpret_cast<const void*>(s.gpr[RDX]), s.gpr[8]);
  s.gpr[RAX] = s.gpr[RCX];
}
void Memset(PesState& s) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), int(uint8_t(s.gpr[RDX])), s.gpr[8]);
  s.gpr[RAX] = s.gpr[RCX];
}
void Malloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX], PesHeap::kMinAlign); }
void Calloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX] * s.gpr[RDX], PesHeap::kMinAlign); }
void Realloc(PesState& s) { s.gpr[RAX] = g_heap.Resize(s.gpr[RCX], s.gpr[RDX]); }
void AlignedMalloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX], s.gpr[RDX]); }
void FreeBlock(PesState& s) { g_heap.Free(s.gpr[RCX]); }
template <double (*F)(double)>
void Real(PesState& s) { s.set_x_f64(0, F(s.x_f64(0))); }
template <float (*F)(float)>
void Single(PesState& s) { s.set_x_f32(0, F(s.x_f32(0))); }
void Fmod(PesState& s) { s.set_x_f64(0, std::fmod(s.x_f64(0), s.x_f64(1))); }
// GetSystemMetrics: PES asks it only yes-or-no things (mouse buttons swapped, a remote session, the Windows edition); none holds here.
void NoSuchThing(PesState& s) { s.gpr[RAX] = 0; }
void Strtol(PesState& s) {
  char* end;
  const long long v = std::strtoll(Text(s.gpr[RCX]), &end, int(uint32_t(s.gpr[8])));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
  s.gpr[RAX] = uint32_t(std::clamp<long long>(v, INT32_MIN, INT32_MAX));
}
void Strtoul(PesState& s) {
  char* end;
  const unsigned long long v = std::strtoull(Text(s.gpr[RCX]), &end, int(uint32_t(s.gpr[8])));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
  s.gpr[RAX] = uint32_t(std::min<unsigned long long>(v, UINT32_MAX));
}
void Strtod(PesState& s) {  // strtold is the same on Windows
  char* end;
  s.set_x_f64(0, std::strtod(Text(s.gpr[RCX]), &end));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
}
void Tolower(PesState& s) { s.gpr[RAX] = uint32_t(Char(s) >= 'A' && Char(s) <= 'Z' ? Char(s) + ('a' - 'A') : Char(s)); }
void Isspace(PesState& s) { s.gpr[RAX] = Char(s) == ' ' || (Char(s) >= '\t' && Char(s) <= '\r') ? 0x8 : 0; }
void Strchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strchr(Text(s.gpr[RCX]), int(uint32_t(s.gpr[RDX])))); }
void Strrchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strrchr(Text(s.gpr[RCX]), int(uint32_t(s.gpr[RDX])))); }
void Memchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::memchr(Text(s.gpr[RCX]), int(s.gpr[RDX]), s.gpr[8])); }
void Strstr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strstr(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void StrtokS(PesState& s) {  // (text or null, delimiters, where it goes on): strtok_r
  s.gpr[RAX] = reinterpret_cast<uint64_t>(::strtok_r(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), reinterpret_cast<char**>(s.gpr[8])));
}
void Swap16(PesState& s) { s.gpr[RAX] = __builtin_bswap16(uint16_t(s.gpr[RCX])); }
void Swap32(PesState& s) { s.gpr[RAX] = __builtin_bswap32(uint32_t(s.gpr[RCX])); }
void Swap64(PesState& s) { s.gpr[RAX] = __builtin_bswap64(s.gpr[RCX]); }
// The solver of a stadium's light takes the time it needs, for a statistic.
constexpr uint64_t kCounterRate = 10000000;  // Windows' own on today's machines: 10 MHz
void CounterRate(PesState& s) { std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), &kCounterRate, sizeof kCounterRate), s.gpr[RAX] = 1; }
void Counter(PesState& s) {
  timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  const uint64_t ticks = uint64_t(now.tv_sec) * kCounterRate + uint64_t(now.tv_nsec) / (1000000000 / kCounterRate);
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), &ticks, sizeof ticks), s.gpr[RAX] = 1;
}
// _controlfp(new, mask) for what the solver asks of it: numbers too small for a normal exponent count as zero, and back.
void ControlFloats(PesState& s) {
  constexpr uint32_t kSmallMask = 0x3000000, kSmallAsZero = 0x1000000, kBoth = 0x8040;  // MXCSR's "flush to zero" and "denormals are zero"
  const uint32_t before = _mm_getcsr(), wanted = uint32_t(s.gpr[RCX]), mask = uint32_t(s.gpr[RDX]);
  if (mask & kSmallMask) _mm_setcsr((wanted & kSmallMask) == kSmallAsZero ? before | kBoth : before & ~kBoth);
  s.gpr[RAX] = (before & kBoth) == kBoth ? kSmallAsZero : 0;
}
void Finite(PesState& s) {
  double v;
  std::memcpy(&v, s.xmm[0], sizeof v), s.gpr[RAX] = std::isfinite(v);
}
constexpr struct { uint64_t slot; void (*model)(PesState&); } kRuntime[] = {
    {0x14252F428, CounterRate}, {0x14252F430, Counter}, {0x1425301D0, Finite}, {0x142530350, ControlFloats},  // the light's solver
    {0x142530708, Swap16}, {0x142530700, Swap32}, {0x142530710, Swap64},  // the big-endian menu movies
    {0x142530118, Malloc}, {0x142530148, Calloc}, {0x142530110, Realloc}, {0x142530120, AlignedMalloc}, {0x142530108, FreeBlock},
    {0x142530128, FreeBlock}, {0x142530268, Fmod}, {0x142530190, Single<std::round>}, {0x1425301B0, Single<std::log10>},
    {0x142530258, Single<std::exp>}, {0x1425302C0, Real<std::log10>}, {0x1425302C8, Real<std::exp>}, {0x1425302E8, Real<std::log>},
    {0x1425302B8, Real<std::sin>}, {0x1425302D8, Real<std::cos>}, {0x1425302A0, Real<std::tan>}, {0x1425300A0, Strtol}, {0x142530098, Strtoul},
    {0x14252FC90, NoSuchThing},
    {0x1425305C0, Tolower}, {0x142530628, Isspace}, {0x14252FD60, Strchr}, {0x14252FD58, Strrchr}, {0x14252FDA8, Strstr}, {0x14252FDC8, Memchr}, {0x142530670, StrtokS}, {0x15B9606C0, StrtokS},
    {0x142530070, Atol},   {0x142530090, Strtod},   {0x15B960100, Strtod},     {0x1425300B0, Atof},     {0x142530158, FreeLocale}, {0x142530160, CreateLocale},
    {0x142530198, Fmodf},  {0x1425301E0, Pow},  {0x142530248, Ceil},     {0x142530260, Floor},      {0x1425305A0, Strcmp},
    {0x1425305B0, Isdigit}, {0x1425305B8, Isalpha}, {0x142530608, Iscntrl},
    {0x14252F390, Sleep},  {0x15B960E20, Sleep}, {0x15B960F00, Chkstk}, 
    {0x142530250, Modf}, {0x15B960300, Modf}, {0x142530210, Frexp}, {0x15B9602D0, Frexp}, {0x142530220, Ldexp}, {0x15B9602D8, Ldexp}, {0x142530188, OfFloat<::cbrtf>}, {0x15B960268, OfFloat<::cbrtf>}, {0x1425301F8, OfFloat<::tanf>}, {0x15B960350, OfFloat<::tanf>}, {0x142530208, OfFloat<::cosf>}, {0x15B960288, OfFloat<::cosf>}, {0x142530218, OfFloat<::sinf>}, {0x15B960328, OfFloat<::sinf>}, {0x142530228, OfFloat<::acosf>}, {0x15B960230, OfFloat<::acosf>}, {0x142530230, OfFloat<::asinf>}, {0x15B960240, OfFloat<::asinf>}, {0x142530240, OfFloat<::atanf>}, {0x15B960260, OfFloat<::atanf>}, {0x142530278, OfFloat<::logf>}, {0x15B9602F8, OfFloat<::logf>}, {0x142530238, OfFloats<::atan2f>}, {0x15B960258, OfFloats<::atan2f>}, {0x142530290, OfFloats<::powf>}, {0x15B960310, OfFloats<::powf>}, {0x1425301A0, OfDouble<::fabs>}, {0x15B9602A8, OfDouble<::fabs>}, {0x142530270, OfDouble<::acos>}, {0x15B960228, OfDouble<::acos>}, {0x142530280, OfDouble<::asin>}, {0x15B960238, OfDouble<::asin>}, {0x142530288, OfDouble<::atan>}, {0x15B960248, OfDouble<::atan>}, {0x142530298, OfDouble<::tanh>}, {0x15B960358, OfDouble<::tanh>}, {0x1425302B0, OfDouble<::sinh>}, {0x15B960330, OfDouble<::sinh>}, {0x1425302D0, OfDouble<::cosh>}, {0x15B960290, OfDouble<::cosh>},
    {0x1425306F8, Qsort}, {0x15B960768, Qsort}, 
    {0x1425305C8, StrncpyS}, {0x15B9606A0, StrncpyS}, {0x1425305D0, StrncatS}, {0x15B960688, StrncatS}, {0x142530658, StrcatS}, {0x15B960650, StrcatS}, {0x142530630, Strncpy}, {0x15B960698, Strncpy}, {0x142530668, Strncat}, {0x15B960680, Strncat}, {0x142530648, Strnlen}, {0x15B9606A8, Strnlen}, {0x142530678, Strspn}, {0x15B9606B8, Strspn}, {0x142530640, Strcspn}, {0x15B960670, Strcspn}, {0x142530618, Strpbrk}, {0x15B9606B0, Strpbrk}, {0x142530588, Stricmp}, {0x15B9605E0, Stricmp}, {0x142530590, Strnicmp}, {0x15B9605E8, Strnicmp}, {0x142530680, Wcslen}, {0x15B9606E0, Wcslen},
    {0x1425305F8, Isupper}, {0x15B960640, Isupper}, {0x142530688, Islower}, {0x15B960628, Islower}, {0x142530610, Isalnum}, {0x15B960608, Isalnum}, {0x1425305E0, Ispunct}, {0x15B960630, Ispunct}, {0x1425305F0, Isxdigit}, {0x15B960648, Isxdigit},
    {0x14252FA10, MakeStreambuf}, {0x15B960F98, MakeStreambuf}, {0x14252F940, MakeOstream}, {0x15B960F90, MakeOstream}, {0x14252FAC8, MakeIostream}, {0x14252FAB0, Unmake}, {0x14252F990, Setw}, {0x14252F918, PutNumber}, {0x14252F948, Unmake}, {0x15B960F78, Unmake}, {0x14252FA08, Unmake}, {0x15B960FD8, Unmake}, {0x14252F930, Unmake}, {0x15B960FD0, Unmake}, {0x14252F968, Unmake}, {0x15B960FB8, Unmake},
    {0x14252F9F0, Sputc}, {0x15B961240, Sputc}, {0x14252F8D8, Sputn}, {0x15B9612A8, Sputn}, {0x14252F958, Setstate}, {0x15B961218, Setstate}, {0x14252FA48, No}, {0x15B961280, No}, {0x14252F7C0, Unmake}, {0x14252F7C8, Unmake}, {0x14252F7D0, Unmake}, {0x15B9610D8, Unmake}, {0x15B961118, Unmake}, {0x15B9611C8, Unmake}, {0x14252F928, Unmake}, {0x15B9610E0, Unmake},
    {0x14252F9E8, ForwardSputn}, {0x15B961248, ForwardSputn}, {0x14252F418, LocalTime}, {0x15B960B20, LocalTime}, {0x14252F338, InitializeLock}, {0x15B960C30, InitializeLock}, {0x14252F210, InitializeLock}, {0x15B960C40, InitializeLock}, {0x14252F1A8, MakeMutex}, {0x15B9609B0, MakeMutex}, {0x14252F1D8, Yes}, {0x15B960E80, Yes}, {0x14252FD70, Memcpy}, {0x14252FD68, Memcpy}, {0x14252FD98, Memset}};  // the table and the packer's copy of it
std::map<uint64_t, void (*)(PesState&)> g_runtime;  // by the address a call reaches: the state's import, or the one the layer was built from

void ReadRuntimeSlots(const char* image) {
  const int exe = open(image, O_RDONLY);
  for (const auto& r : kRuntime) {
    uint64_t built = 0;
    if (pread(exe, &built, sizeof built, off_t(r.slot - kImageBase)) != ssize_t(sizeof built)) Die("the image lacks an import slot", r.slot);
    g_runtime[built] = g_runtime[At<uint64_t>(r.slot)] = r.model;
  }
  g_runtime[kSetw] = SetWidth;
  close(exe);
}

// Listeners of the frame that talk to the system and hold no part of the match: online client.
constexpr uint64_t kSkippedListeners[] = {0x141217400};
void ReturnZero(PesState& s) { s.gpr[RAX] = 0; }

}  // namespace

// The linker sends the layer's calls of these here (CMakeLists.txt: --wrap).
extern "C++" {
PesDispatch __real_lookup(uint64_t va) __asm__("__real__Z19pes_dispatch_lookupm");
PesDispatch __wrap_lookup(uint64_t va) __asm__("__wrap__Z19pes_dispatch_lookupm");
void __wrap_missing(uint64_t va) __asm__("__wrap__Z20pes_dispatch_missingm");
void __wrap_alloc(PesState& s) __asm__("__wrap__Z21pes_native_heap_allocR8PesState");
void __wrap_free(PesState& s) __asm__("__wrap__Z20pes_native_heap_freeR8PesState");
void __real_pose(PesState& s) __asm__("__real__Z16pes_fn_14195D010R8PesState");
void __real_pose_now(PesState& s) __asm__("__real__Z16pes_fn_14195D080R8PesState");
void __wrap_pose_now(PesState& s) __asm__("__wrap__Z16pes_fn_14195D080R8PesState");
void __wrap_pose(PesState& s) __asm__("__wrap__Z16pes_fn_14195D010R8PesState");
void __real_region_free(PesState& s) __asm__("__real__Z16pes_fn_14038E6F0R8PesState");
void __wrap_region_free(PesState& s) __asm__("__wrap__Z16pes_fn_14038E6F0R8PesState");
void __real_file(PesState& s) __asm__("__real__Z16pes_fn_1414A8790R8PesState");
void __wrap_file(PesState& s) __asm__("__wrap__Z16pes_fn_1414A8790R8PesState");
void __real_anime(PesState& s) __asm__("__real__Z27pes_service_anime_singletonR8PesState");
void __wrap_anime(PesState& s) __asm__("__wrap__Z27pes_service_anime_singletonR8PesState");
void __wrap_op_create(PesState& s) __asm__("__wrap__Z24pes_service_fs_op_createR8PesState");
void __wrap_op_destroy(PesState& s) __asm__("__wrap__Z25pes_service_fs_op_destroyR8PesState");
}

// fox::RawFile is to read its file (this, result*): PES hands a command to the thread of fox::fs (0x1403C9890), which makes the file's buffer and fills it
// (0x1402B00A0, 0x1402B0190); this+0x78 holds the request until then. A stadium whose collision shape the install lacks is asked for this way
// (fox::geo::GeomFile). There is no such thread here, so the file is read at once and no request is ever made.
void pes_fn_1402B0360(PesState& s) {
  constexpr uint64_t kPathGood = 0x140288160, kPathText = 0x14022DFC0, kFreeText = 0x14038E6F0, kLoading = 0x14028ABA0, kBuffer = 0x1402AFDB0;
  constexpr uint64_t kPath = 0x28, kFile = 0x40, kError = 0x44, kText = 0x08, kRoom_bytes = 0x80, kTextInPlace = 0x10;
  constexpr uint32_t kFailed = 4, kNoPath = 0x84E8905D, kNotOpened = 0x84E8905C;
  const uint64_t file = s.gpr[RCX], result = s.gpr[RDX];
  uint32_t wrong = 0;
  if (!uint8_t(CallBack(s, kPathGood, file + kPath, 0))) {
    wrong = kNoPath;
  } else {
    s.gpr[RSP] -= kRoom_bytes;
    const uint64_t room = s.gpr[RSP] + 0x20;  // the callee's own room for its arguments lies below
    const uint64_t text = CallBack(s, kPathText, file + kPath, room) + kText;
    char path[512];
    CopyText(text, path, sizeof path);
    if (At<uint64_t>(text + 0x18) >= kTextInPlace) CallBack(s, kFreeText, At<uint64_t>(text), 0);
    s.gpr[RSP] += kRoom_bytes;
    CallBack(s, kLoading, file, 1);
    const char* const name = GameFiles::InPacks(path);
    const int64_t size = g_files.Size(name);
    const uint64_t buffer = size < 0 ? 0 : CallBack(s, kBuffer, file, uint64_t(size));
    if (!buffer) {
      std::fprintf(stderr, "pes_match: frame %d: fox::RawFile gets no file: %s\n", g_frame, path);
      s.wr(file + kFile, kFailed, 4), s.wr(file + kError, kNotOpened, 4);
    } else {
      g_files.Read(name, 0, reinterpret_cast<uint8_t*>(buffer), uint64_t(size));
    }
  }
  if (wrong) s.wr(file + kFile, kFailed, 4), s.wr(file + kError, wrong, 4);
  s.wr(result, wrong, 4);
  s.gpr[RAX] = result;
}

// sys::PreReadStadium takes another stadium (this, number): PES gives back the old stadium's pack to CRI's file system and opens the new one's. Here the
// files of every stadium's pack are at hand from the start (PesVfs), so only the number is left to do. 0x45: PES's own exception.
void pes_fn_1414A8420(PesState& s) {
  constexpr uint32_t kKeeps = 0x45;
  if (const uint32_t stadium = uint32_t(s.gpr[RDX]); stadium != kKeeps) s.wr(s.gpr[RCX] + kStadiumId, stadium, 4);
}

// PES's menus are not here, so this program gives their answers, in the place of the mode controller (a listener of the frame): it hears what the
// match's owner asks (the word a 0x1060001 carries) and sends the answer at its next tick. Before a restart the owner asks for the game plan
// (0x105001C; 0x105001E is the plan, left as it is), then reports "ready" (0x105001F), which the menu 0x1412F7660 answers with "go" (0x1050020).
// Before a shoot-out (its state 0x14) it asks for the order of the kickers (0x105002B) and goes on once that stands (0x105002F). RE-APPROX: read in
// the instructions, not seen in a run yet.
constexpr uint64_t kModeController = 0x14149B870, kMessageData = 0x10, kContextQueue = 8;
constexpr uint32_t kTick = 2, kRelayed = 0x1060001;
constexpr struct { uint32_t asked, answer; } kMenuAnswers[] = {{0x105001C, 0x105001E}, {0x105001F, 0x1050020}};
constexpr uint32_t kWhoKicks = 0x105002B, kKickersChosen = 0x105002F;  // before a shoot-out, asked without the relay; the order stays the game plan's.
// Between kicks PES sends the word again; an answer then would choose anew and leave one man a side.
constexpr uint8_t kShootOut = 0x14;  // the owner's state that waits for it
std::vector<uint32_t> g_answers;
constexpr uint64_t kNoText_bytes = 1, kPlanChoice_bytes = 0x10;  // the end of an empty text; what 0x1050012 carries: who opened the plan, and where
// Sends messages whose data are zeros from inside a listener's call, as PES's listeners do: into the queue of the context they are called with.
void SendFrom(PesState& s, uint64_t context, const std::vector<uint32_t>& messages, uint64_t data_bytes = kNoText_bytes) {
  static const uint8_t kZeros[kPlanChoice_bytes] = {};
  constexpr uint64_t kCall_bytes = 0x40, kData = 0x28, kDataSize = 0x30;  // the callee's fifth and sixth argument, above its return address
  const uint64_t queue = At<uint64_t>(context + kContextQueue);
  s.gpr[RSP] -= kCall_bytes;
  for (uint32_t message : messages) {
    s.gpr[RCX] = queue, s.gpr[RDX] = message, s.gpr[8] = s.gpr[9] = 0;
    s.wr(s.gpr[RSP], 0, 8), s.wr(s.gpr[RSP] + kData, reinterpret_cast<uint64_t>(kZeros), 8), s.wr(s.gpr[RSP] + kDataSize, data_bytes, 8);
    pes_fn_141B4B560(s);
  }
  s.gpr[RSP] += kCall_bytes;
}
void ModeController(PesState& s) {  // (listener, context, message)
  const uint64_t context = s.gpr[RDX], message = s.gpr[8];
  const uint32_t word = At<uint32_t>(message);
  if (word == kRelayed)
    for (const auto& a : kMenuAnswers)
      if (At<uint32_t>(message + kMessageData) == a.asked) g_answers.push_back(a.answer);
  if (word == kWhoKicks && At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerState) == kShootOut) g_answers.push_back(kKickersChosen);
  if (word == kTick) {
    SendFrom(s, context, std::exchange(g_answers, {}));
    SendFrom(s, context, CoachMessages(), kPlanChoice_bytes);
  }
  s.gpr[RAX] = 0;
}
bool g_listens = true;
// The answer for PES's sound listener where it cannot run: a state saved while it did not has missed the match that stands. Before the walk-out the owner tells it to load the match's sounds (0x10B0001) and waits until it
// says they are there (0x10B0002, 0x14147F3D0).
constexpr uint64_t kSoundLoad = 0x141485170;  // a step of PES's thread that loads the cue sheets (0x14148DC30)
constexpr uint64_t kSoundTick = 0x1414814E0;  // PES's main loop calls it once a frame (0x1403FF860): it opens the cue sheets asked for, and sets levels
constexpr uint64_t kSound = 0x14147F6D0;
constexpr uint32_t kLoadSounds = 0x10B0001, kSoundsLoaded = 0x10B0002;
void Sound(PesState& s) {  // (listener, context, message)
  static bool asked = false;
  const uint32_t word = At<uint32_t>(s.gpr[8]);
  if (word == kLoadSounds) asked = true;
  if (word == kTick && std::exchange(asked, false)) SendFrom(s, s.gpr[RDX], {kSoundsLoaded});
  s.gpr[RAX] = 0;
}
#ifdef PES_EMULATE
void PesGuarded(PesState& s, unsigned va) {  // apps of a development build define the functions behind the check that nobody has written out yet with this
  static std::map<unsigned, int> seen;
  if (++seen[va] == 1) {
    const uint64_t from = At<uint64_t>(s.gpr[RSP]);
    std::fprintf(stderr, "guarded: %d %09llX from %llx rcx %llx rdx %llx r8 %llx r9 %llx\n", g_frame, 0x100000000ull + va, static_cast<unsigned long long>(from),
                 static_cast<unsigned long long>(s.gpr[RCX]), static_cast<unsigned long long>(s.gpr[RDX]), static_cast<unsigned long long>(s.gpr[8]),
                 static_cast<unsigned long long>(s.gpr[9]));
  }
  s.gpr[RAX] = s.gpr[RCX];
}
[[gnu::weak]] void (*PesStandIn(uint64_t va))(PesState&);
#endif
PesDispatch Known(uint64_t va) {
  if (const auto written = pes::GuardedFunction(va)) return {written};
#ifdef PES_EMULATE
  if (const auto stand_in = PesStandIn ? PesStandIn(va) : nullptr) return {stand_in};
#endif
  if (const auto math = NetMath(va)) return {math};
  if (const auto light = LightService(va)) return {light};
  if (va == kModeController) return {ModeController};
  if (va == kSound && !g_listens) return {Sound};
  for (uint64_t skipped : kSkippedListeners)
    if (va == skipped) return {ReturnZero};
#ifdef PES_EMULATE  // PES_FORGET=ADDRESS: the emulator's own check, functions from there on count as missing
  static const uint64_t forgotten = std::getenv("PES_FORGET") ? std::strtoull(std::getenv("PES_FORGET"), nullptr, 16) : UINT64_MAX;
  if (va >= forgotten && va < kPesCodeHigh) return {nullptr};
#endif
  const PesDispatch d = __real_lookup(va);
  if (d.fn) return d;
  const auto runtime = g_runtime.find(va);
  if (runtime != g_runtime.end()) return {runtime->second};
  return {nullptr};
}
PesDispatch __wrap_lookup(uint64_t va) {
  if (const PesDispatch d = Known(va); d.fn) return d;
#ifdef PES_EMULATE
  if (va >= kPesCodeLow && va < kPesCodeHigh)  // elsewhere is a system call nobody models, or no address at all
    if (const auto f = PesEmulate(va, [](uint64_t a) { return Known(a).fn; })) return {f};
#endif
  std::fprintf(stderr, "pes_match: frame %d reaches a function the layer does not hold, from pes_match+%#tx (nm -n names it); PES's calls so far:", g_frame,
               static_cast<const char*>(__builtin_return_address(0)) - &__executable_start);
  int shown = 0;
  for (uint64_t at = g_state.gpr[RSP]; shown < 6 && at < At<uint64_t>(g_state.gs_base + kTebStackBase); at += 8)  // what looks like return addresses
    if (const uint64_t from = At<uint64_t>(at); from >= kPesCodeLow && from < 0x142530000) std::fprintf(stderr, " %#llx", static_cast<unsigned long long>(from)), ++shown;
  std::fprintf(stderr, "\n");
  Die("untranslated", va);
}
// A jump the caller's text calls missing: its target may have been translated after the caller.
void __wrap_missing(uint64_t va) { __wrap_lookup(va).fn(g_state); }
uint64_t pes_native_block(PesState&, uint64_t bytes, uint64_t align) { return g_heap.Alloc(bytes, align); }  // for the services that make an object of PES's themselves
void __wrap_alloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RDX], s.gpr[8]); }
void __wrap_free(PesState& s) {
  g_heap.Free(s.gpr[RDX]);
  s.gpr[RAX] = 1;
}
// PES's own allocator, asked past the entries above: strings of the match's sounds come from them and are given back here. Its cache of free
// blocks took them for its own, and the next match was the first to fall over it.
void __wrap_region_free(PesState& s) {
  if (Heap::Holds(s.gpr[RCX])) g_heap.Free(s.gpr[RCX]);
  else __real_region_free(s);
}
// Both hand out the next buffer of a ring of poses, but only when the renderer has read it (its reader count at +0x2C is 0): 0x14195D010 waits
// for that (the bodies), 0x14195D080 goes without (hands and faces). Godot reads a copy, so the count is taken to 0 first.
void ReleasePose(PesState& s) {
  const uint64_t ring = s.rd(s.gpr[RCX] + 8, 8), first = s.rd(ring + 8, 8);
  if (first != s.rd(ring + 0x10, 8)) s.wr(s.rd(first + 8 * s.rd(ring + 0x20, 4), 8) + 0x2C, 0, 4);
}
void __wrap_pose(PesState& s) {
  ReleasePose(s);
  __real_pose(s);
}
void __wrap_pose_now(PesState& s) {
  ReleasePose(s);
  __real_pose_now(s);
}
// Functions whose body the packer hides behind a check outside PES's image. That check is not run: what the function does is written out here. The
// library's functions are weak symbols, so these stand in for them everywhere.
// 0x14195C270 copies two arrays into a packet for PES's renderer and returns. The renderer is not here and its allocator answers "no memory"
// (tools/dev/translate/stubs.json, 141957C50), which PES does not expect in this place: it writes into the packet all the same.
void pes_fn_14195C270(PesState& s) {}
// 0x141978560 asks the renderer's scene whether it still draws parts of a stadium. PES waits for a "no" before it loads another match's; the parts leave
// the scene in a step of the renderer's, which is not here, long after the loader (0x141E8B390) gave them up.
void pes_fn_141978560(PesState& s) { s.gpr[RAX] = 0; }
// 0x141AE8590, asked in the same place: are the eight lists of cobra::And::AnimManager empty? Two hold the one entry they had when the state was captured,
// and nobody here takes it out (which step of PES's does is open).
void pes_fn_141AE8590(PesState& s) { s.gpr[RAX] = 1; }
// 0x141489930 hands the middleware the ears, the camera's place and direction, once a frame (0x14143BDB0). Godot has its own.
void pes_fn_141489930(PesState& s) {}
// PES's clock, in ticks of 0.1 us (0x141B34AD0 makes milliseconds of them): the time of the match's frames, so that a run repeats. Its timers wait by
// it, the crowd's cheer 250 ms after a goal among them.
constexpr uint64_t kClockTicksPerS = 10'000'000, kClockFramesPerS = 60;
void pes_fn_141B34A30(PesState& s) { s.gpr[RAX] = uint64_t(g_frame) * kClockTicksPerS / kClockFramesPerS; }
// The match's random numbers start from the clock's milliseconds in these calls, so in PES no two matches are the same: the match's own (0x140441FC0,
// 0x1404357E0, 0x140504100, 0x14051E400), every player's (0x1406EB670; his kicks scatter by it) and the program's (0x1415870F0). Here the seed is added
// to the time of the match's frames: the computer's clock, one value a run, or the one asked for. So a second match of a run is another one too.
uint64_t g_seed = 0;
constexpr uint64_t kSeedReturns[] = {0x14043581A, 0x1404422A7, 0x140504311, 0x14051E501, 0x1406EBAC9, 0x14158713C};
void pes_generated_141B34AD0(PesState& s);
void pes_fn_141B34AD0(PesState& s) {
  const bool seeds = std::ranges::find(kSeedReturns, At<uint64_t>(s.gpr[RSP])) != std::end(kSeedReturns);
  pes_generated_141B34AD0(s);
  if (seeds) s.gpr[RAX] += g_seed;
}
// The program's generator is made once, long before a state is saved, and every state brings the same one along: the men's condition for the day
// comes from it. This makes it anew from the seed, as 0x1415870F0 does.
void SeedProgram() {
  constexpr uint64_t kSlot = 0x1437066A8;
  const uint32_t start[] = {uint32_t(g_seed), 362436069, 521288629, 88675123};
  if (const uint64_t generator = At<uint64_t>(kSlot)) std::memcpy(reinterpret_cast<void*>(generator), start, sizeof start);
}
void __wrap_file(PesState& s) {
  g_files.Queue(s.gpr[RCX], Text(s.gpr[RDX]));
  __real_file(s);
}
// The layer's service stands for 0x141AEB7C0, which makes the animation's own system, and with it fox::ph::Daemon, the physics' one, where there is none
// (0x141AEACBE). The service leaves that out: a match that was taken down whole took it along, and the next one's nets and flags ask for it.
// The animation's system then says which bodies may touch (its record +0x28, 0x141AEB0E2) and has touching bodies share an island (0x141AEAFDB). With
// the physics' own rule everything touches everything: that filled the physics' memory within minutes, no body moved any more, and players whose
// ragdoll was on were drawn metres away from where they were.
void __wrap_anime(PesState& s) {
  constexpr uint64_t kAnimation = 0x1437CEA40, kPhysics = 0x1437785B0, kMakePhysics = 0x141861380, kStartPhysics = 0x1418631E0, kSwitches = 0xA8;
  constexpr uint64_t kSystem = 0x38, kWorld = 0x48, kWorldFlags = 0x344, kWhoTouches = 0x28, kSetWhoTouches = 0x1418791D0;
  constexpr uint32_t kIslands = 2;
  __real_anime(s);
  if (At<uint64_t>(kPhysics)) return;
  const uint64_t made = s.gpr[RAX];
  CallBack(s, kMakePhysics, 0, 0);
  s.wr(At<uint64_t>(kPhysics) + kSwitches, 0x101, 2);
  CallBack(s, kStartPhysics, At<uint64_t>(kPhysics), 0);
  const uint64_t system = At<uint64_t>(At<uint64_t>(kPhysics) + kSystem), flags = At<uint64_t>(system + kWorld) + kWorldFlags;
  s.wr(flags, At<uint32_t>(flags) | kIslands, 4);
  CallBack(s, kSetWhoTouches, system, At<uint64_t>(At<uint64_t>(kAnimation) + kWhoTouches));
  s.gpr[RAX] = made;
}
// 0x141481FD0: is the sound still busy loading a match's banks? The match's owner waits for it (its state 0xD). The banks are the sound middleware's, which
// does not run here: Godot plays the sounds, and nobody would ever say they are there.
void pes_fn_141481FD0(PesState& s) { s.gpr[RAX] = 0; }
// 0x1414A9730 waits until the file threads have read a file; the stadium's settings (*.xml) are read this way, in the middle of a frame. No thread will: it
// is read here and now.
void pes_fn_1414A9730(PesState& s) {
  const uint64_t file = s.gpr[RCX];
  if (!g_files.Drop(file)) return;
  if (At<uint8_t>(file + kFileState) == kToRead) CallBack(s, kTakeFromList, At<uint64_t>(kReadThread), file), CallBack(s, kReadFile, file, 0);
  if (At<uint8_t>(file + kFileState) == kToUnpack) CallBack(s, kTakeFromList, At<uint64_t>(kUnpackThread), file), CallBack(s, kUnpackFile, file, 0);
}
// The reader's operation object: the layer's own service takes it from a heap this program does not attach.
// The sound's stream reader (0x1422A7840, made when a match loads) writes into the loader it gets, so it gets PES's own: 0x1415A6CA8 is
// 0x1415A756C(where, 0), which takes one from the pool of the captured memory.
void __wrap_op_create(PesState& s) {
  constexpr uint64_t kOperationBytes = 0x160, kSoundReturn = 0x1422A78D3;
  if (s.rd(s.gpr[RSP] - 8, 8) == kSoundReturn) {
    s.gpr[RDX] = 0;
    s.gpr[RSP] -= 8;
    pes_fn_1415A756C(s);
    s.gpr[RSP] += 8;
    return;
  }
  s.wr(s.gpr[RCX], g_heap.Alloc(kOperationBytes, PesHeap::kMinAlign), 8);
  s.gpr[RAX] = 0;
}
void __wrap_op_destroy(PesState& s) { g_heap.Free(s.gpr[RCX]); }

namespace {

// ---- the match ----

struct Call { uint64_t va, rcx, rdx; float seconds = 0; };
void Run(const Call& call) {
  std::memcpy(g_state.gpr, g_start.gpr, sizeof g_start.gpr);
  std::memcpy(g_state.xmm, g_start.xmm, sizeof g_start.xmm);
  g_state.gpr[RCX] = call.rcx;
  g_state.gpr[RDX] = call.rdx;
  if (call.seconds != 0) std::memcpy(g_state.xmm[1], &call.seconds, sizeof call.seconds);
  const uint64_t rsp = g_state.gpr[RSP], no_return = 0;
  std::memcpy(reinterpret_cast<void*>(rsp), &no_return, sizeof no_return);  // where the CPU would push the return address
  pes_dispatch_lookup(call.va).fn(g_state);
  if (g_state.gpr[RSP] != rsp) Die("a call returned with another stack pointer", call.va);
}

// PES's three screens, each with five kinds of fade (made in 0x141F15650); all 0 before PES has made them.
using Fades = std::array<uint64_t, 3 * 5>;
Fades ScreenFades() {
  constexpr uint64_t kScreens = 0x1437F5CA8, kFades = 0x18;
  Fades fades{};
  if (const uint64_t screens = At<uint64_t>(kScreens))
    for (size_t i = 0; i < fades.size(); ++i) fades[i] = At<uint64_t>(At<uint64_t>(screens + i / 5 * 8) + kFades + i % 5 * 8);
  return fades;
}

// One frame of PES's. Its drawing (0x141F17B70) ticks the cross-fades; one tick more than PES's would halve them and bare a new scene's first frames.
// Ticked here: a wipe, which PES holds until its film has played (it does not play in this program; the replay waits for the end), and a fade PES
// did not draw.
void RunFrame(const Call& frame) {
  const Fades fades = ScreenFades();
  std::array<std::pair<int32_t, float>, std::tuple_size_v<Fades>> before;
  for (size_t i = 0; i < fades.size(); ++i)
    if (fades[i]) before[i] = {At<int32_t>(fades[i] + kFadeState), At<float>(fades[i] + kFadeElapsed_s)};
  Run(frame);
  for (size_t i = 0; i < fades.size(); ++i)
    if (fades[i] && (At<uint64_t>(fades[i]) == kWipeVtable || before[i] == std::pair(At<int32_t>(fades[i] + kFadeState), At<float>(fades[i] + kFadeElapsed_s))))
      Run({kFadeTick, fades[i], g_start.gpr[RDX], kDrawStep_s});
}

// From the kick-off's state to the last one before a match is taken down (0x15): there its owner takes kLeaveMatch.
bool MatchRuns() {
  constexpr uint8_t kPlay = 0x10, kDown = 0x15;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) >= kPlay && At<uint8_t>(owner + kOwnerState) < kDown;
}
constexpr uint32_t kLeaveMatch = 0x1050005;  // what the menus send when a match is over for them: its owner takes it down

uint64_t CallPes(uint64_t va, std::initializer_list<uint64_t> arguments) {  // of integer arguments, at most four
  constexpr int kInRegister[] = {RCX, RDX, 8, 9};
  std::memcpy(g_state.gpr, g_start.gpr, sizeof g_start.gpr);
  std::memcpy(g_state.xmm, g_start.xmm, sizeof g_start.xmm);
  size_t n = 0;
  for (uint64_t argument : arguments) g_state.gpr[kInRegister[n++]] = argument;
  const uint64_t rsp = g_state.gpr[RSP], no_return = 0;
  std::memcpy(reinterpret_cast<void*>(rsp), &no_return, sizeof no_return);
  pes_dispatch_lookup(va).fn(g_state);
  if (g_state.gpr[RSP] != rsp) Die("a call returned with another stack pointer", va);
  return g_state.gpr[RAX];
}

// PES's ProcessManager (0x140E98B10), outside the match's frame, does two things at every tick unless a switch holds them: it destroys the files that were
// given back, then works off the engine's load queue (0x1437F48A8). The match's physics listener does both too, but not while its switch 0x1436F09C2 is off,
// in a replay or an entrance: there scenes waited for their clips for ever, and thousands of frames of files given back were destroyed at the kick-off
// only, when their animations' shared entries belonged to others.
constexpr uint64_t kQueuesHeld = 0x1437F4898, kDestroyQueue = 0x141EA8880, kLoadQueue = 0x141EA8430;
// PES's main loop ends every tick (0x1404019B0) with the step of fixdemo::DataManager: it takes the cutscenes' tables and clips from "read" to "in use".
constexpr uint64_t kCutsceneData = 0x141F42060;
// The teams' crests (menusystem::utility::Symbol) load in steps of their own (0x140E5E570) that the menus' tick calls; a match with other teams waits for them.
// The first step reads the match's settings, which the owner makes in its state 8.
constexpr uint64_t kCrests = 0x1436F9B38, kCrestsStep = 0x2B4, kStepCrests = 0x140E5E570;
constexpr uint32_t kCrestsThere = 5;
constexpr uint64_t kSettings = 0x58;  // of the data slot

// The owner's state 0x13 is the break between two periods; in its step 2 the scene runs behind the menu until somebody presses "continue".
constexpr uint8_t kBreak = 0x13, kBreakWaits = 2, kContinue = 1;
constexpr int kBreakShown_frames = 10 * 60;  // ours, for a run nobody watches (BreaksWait)

// PES's video thread (0x141B6C6F0) carries out what the game asks of a movie's player. It is not here and no movie is decoded, but a player asked to
// stop has to say so: before the owner loads a match it waits until every movie of sys::MovieManager is closed (0x14149D1D0).
constexpr uint64_t kMovieManager = 0x143704EA8, kMovieList = 8, kMovieOfNode = 0x10, kPlayerOfMovie = 0x18, kPlayerImpl = 0x10;
constexpr uint64_t kPlayerStatus = 0xEA, kPlayerRequests = 0xEC;
constexpr uint32_t kStopRequests = 0x207;  // the bits 0x141B6C7D9 tests
constexpr uint8_t kPlayerStopped = 0;

void StopMovies() {
  const uint64_t manager = At<uint64_t>(kMovieManager);
  if (!manager) return;
  const uint64_t end = At<uint64_t>(manager + kMovieList);
  for (uint64_t node = At<uint64_t>(end); node != end; node = At<uint64_t>(node)) {
    const uint64_t player = At<uint64_t>(At<uint64_t>(node + kMovieOfNode) + kPlayerOfMovie), impl = player ? At<uint64_t>(player + kPlayerImpl) : 0;
    if (!impl || !(At<uint32_t>(impl + kPlayerRequests) & kStopRequests)) continue;
    *reinterpret_cast<uint32_t*>(impl + kPlayerRequests) = 0;
    *reinterpret_cast<uint8_t*>(impl + kPlayerStatus) = kPlayerStopped;
  }
}

// A button during the walk-in: its scenes' player (0x141F59380) sees this byte at its next step and ends them all, once everything is loaded and as
// long as PES lets them be skipped.
// False: PES still loads the match, and the button waits.
bool SkipWalkIn() {
  constexpr uint8_t kWalkIn = 0x0E, kWalkInRuns = 7;
  constexpr uint64_t kScenes = 0x18F38, kSkipPressed = 0x56;
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  if (!owner || At<uint8_t>(owner + kOwnerState) < kWalkIn) return false;
  if (At<uint8_t>(owner + kOwnerState) > kWalkIn) return true;
  if (At<uint8_t>(owner + kOwnerStep) < kWalkInRuns) return false;
  if (const uint64_t scenes = At<uint64_t>(owner + kScenes)) *reinterpret_cast<uint8_t*>(scenes + kSkipPressed) = 1;
  return true;
}

// The menu of a break: PES waits for somebody to go on.
bool WaitsAtBreak() {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  return owner && At<uint8_t>(owner + kOwnerState) == kBreak && At<uint8_t>(owner + kOwnerStep) == kBreakWaits;
}

// The same menu when the match and its replays are over. No period comes then: "continue" would show the end's scenes over and over; the match waits to be left.
bool WaitsAfterTheMatch() {
  constexpr uint32_t kFullTime = 10;
  return WaitsAtBreak() && At<uint32_t>(At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameMatchInfo) + kInfoBlock) + kBlockHeader + kInfoPeriod) == kFullTime;
}

void PressContinue() {
  static int shown = 0;
  const bool asked = AskedContinue();
  if (!WaitsAtBreak()) shown = 0;
  else if (!WaitsAfterTheMatch() && (asked || (++shown >= kBreakShown_frames && !BreaksWait()))) {
    shown = 0;
    *reinterpret_cast<uint8_t*>(At<uint64_t>(kMatchOwner) + kOwnerCommand) = kContinue;
  }
}

#ifdef PES_EMULATE
void TraceOwner() {  // every change of the owner's state and step, and of the match's load step
  constexpr uint64_t kMatchLoadStep = 0x08;  // match::Match, a u32: 0 to 0x1C it loads, 0x1D it plays (docs/ports/pes-port-MatchLife.md 2)
  static uint32_t last = ~0u;
  const uint64_t owner = At<uint64_t>(kMatchOwner), match = At<uint64_t>(kMatchSlot);
  const uint32_t now = uint32_t(owner ? At<uint16_t>(owner + kOwnerState) : 0xFFFF) << 16 | (match ? At<uint16_t>(match + kMatchLoadStep) : 0xFFFFu);
  if (now != last) std::fprintf(stderr, "pes_match: frame %d: owner %x step %x, match step %x\n", g_frame, now >> 16 & 0xFF, now >> 24, now & 0xFFFF);
  last = now;
}
#endif

// PES_SAVE="FRAME DIR": writes the state after that frame into DIR, as Map and main read one (only while no file and no answer is on its way).
void Save() {
  static const char* wish = std::getenv("PES_SAVE");
  static char dir[512];
  static int frame = 0;
  if (!wish) return;
  if (!frame && std::sscanf(wish, "%d %511s", &frame, dir) != 2) Die("PES_SAVE is not FRAME DIR");
  if (g_frame < frame || !g_files.Report().waiting.empty() || !g_answers.empty() || CoachWaits()) return;
  wish = nullptr;
  const std::string to = dir;
  mkdir(dir, 0755);
  FILE* maps = std::fopen((to + "/native_maps.txt").c_str(), "w");
  const int mem = open((to + "/mem.bin").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644), ctx = open((to + "/native_ctx.bin").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (!maps || mem < 0 || ctx < 0 || write(ctx, &g_start, sizeof g_start) != ssize_t(sizeof g_start)) Die("the state cannot be written");
  off_t at = 0;
  const auto keep = [&](uint64_t va, uint64_t size, int source) {
    static const char zero[kPage] = {};
    for (uint64_t p = va; p < va + size; p += kPage)  // a page of zeros stays a hole
      if (std::memcmp(reinterpret_cast<const void*>(p), zero, kPage) && pwrite(mem, reinterpret_cast<const void*>(p), kPage, at + off_t(p - va)) != ssize_t(kPage))
        Die("the state's memory cannot be written", p);
    std::fprintf(maps, "%llx %llx %llx %d\n", static_cast<unsigned long long>(va), static_cast<unsigned long long>(size), static_cast<unsigned long long>(at), source);
    at += off_t(size);
  };
  const auto pages = [](uint64_t bytes) { return (bytes + kPage - 1) & ~(kPage - 1); };
  for (const Range& r : g_ranges) keep(r.va, pages(r.size), 0);
  keep(PesHeap::kArenaVa, pages(g_heap.Used()), kSavedArena);
  keep(kOsArena, kOsArenaBytes, kSavedArena);
  if (ftruncate(mem, at)) Die("the state's memory cannot be written");
  std::fclose(maps), close(mem), close(ctx);
  FILE* heap = std::fopen((to + "/heap.txt").c_str(), "w");
  FILE* start = std::fopen((to + "/start.txt").c_str(), "w");
  FILE* sounds = g_listens ? std::fopen((to + "/sounds.txt").c_str(), "w") : nullptr;
  if (!heap || !start || !sounds) Die("the state cannot be written");
  WriteSounds(sounds);
  std::fclose(sounds);
  g_heap.Write(heap);
  std::fprintf(start, "frame %x\nseed %llx\n", g_frame, static_cast<unsigned long long>(g_seed));
  std::fclose(heap), std::fclose(start);
  std::fprintf(stderr, "pes_match: state after frame %d saved to %s\n", g_frame, dir);
}

bool TakeFromList(uint64_t thread, uint64_t file) {
  Run({kTakeFromList, At<uint64_t>(thread), file});
  return uint8_t(g_state.gpr[RAX]) != 0;
}

void ReadFiles() {
  if (!At<uint8_t>(kQueuesHeld)) Run({kDestroyQueue, 0, 0}), Run({kLoadQueue, 0, 0});
  Run({kCutsceneData, 0, 0});
  if (const uint64_t crests = At<uint64_t>(kCrests); crests && At<uint32_t>(crests + kCrestsStep) != kCrestsThere && At<uint64_t>(At<uint64_t>(kDataSlot) + kSettings)) Run({kStepCrests, crests, 0});
  for (GameFiles::Asked& file : g_files.Take()) {
    const uint64_t handle = file.handle, vtable = At<uint64_t>(handle);
    if (file.vtable && file.vtable != vtable) continue;  // given back before it was submitted
    file.vtable = vtable;
    const uint8_t state = At<uint8_t>(handle + kFileState);
    if (state == kToRead) TakeFromList(kReadThread, handle), Run({kReadFile, handle, 0});
    if (state == kToUnpack) TakeFromList(kUnpackThread, handle), Run({kUnpackFile, handle, 0});
    if (state <= kToUnpack) g_files.Wait(std::move(file));
  }
  std::erase_if(g_files.Absent(), [](uint64_t file) { return TakeFromList(kReadThread, file); });
}

void ReadMan(int index, pes::MatchMan& out) {
  out = {};
  const uint64_t man = At<uint64_t>(kMenSlots + 8 * uint64_t(index));
  const uint64_t anime = man ? At<uint64_t>(man + kManAnime) : 0, body = anime ? At<uint64_t>(anime + kAnimeBody) : 0;
  if (!body) return;
  const uint64_t control = At<uint64_t>(body + kBodyControl), placement = At<uint64_t>(body + kBodyPlacement);
  const uint64_t rotations = At<uint64_t>(body + kBodyRotations), positions = control ? At<uint64_t>(control + kControlPositions) : 0;
  if (!placement || !rotations || !positions) return;
  out.id = At<uint32_t>(man + kManId);
  if (!out.id) return;  // a match being loaded makes the men first and says later who they are
  out.present = 1;
  std::memcpy(out.position, reinterpret_cast<const void*>(placement + kPlacementPosition), sizeof out.position);
  out.heading_rad = std::atan2(At<float>(placement + kPlacementForward), At<float>(placement + kPlacementForward + 8));
  for (uint64_t j = 0; j < uint64_t(pes::kMatchJoints); ++j) {
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(positions + j * kJointStride), sizeof out.joint[j]);
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(rotations + j * kJointStride), sizeof out.rotation[j]);
  }
}

void CopyText(uint64_t string, char* to, size_t room) {  // a std::string of MSVC: 16 bytes in place, else a pointer; size; capacity
  const uint64_t size = At<uint64_t>(string + 0x10), from = At<uint64_t>(string + 0x18) < 0x10 ? string : At<uint64_t>(string);
  std::memset(to, 0, room);
  std::memcpy(to, reinterpret_cast<const void*>(from), std::min<uint64_t>(size, room - 1));
}

// The shown colours of a team's kit, as 0x1414C3A80 picks them: the entry of the team's ten that carries the chosen kit's three numbers.
void ReadKitColours(uint64_t teams, int side, uint8_t (&colour)[2][3]) {
  const uint32_t kit = At<uint32_t>(teams + kTeamsKits + 4 * uint64_t(side));
  const uint64_t entries = teams + kTeamsFirst + kTeamStride * uint64_t(side) + kTeamKitColours;
  uint64_t found = entries;
  for (uint64_t i = 0; i < 10; ++i) {
    const uint8_t kind = At<uint8_t>(entries + 8 * i), half = At<uint8_t>(entries + 8 * i + 1);
    if ((kind & 0xFu) == ((kit >> 9) & 0x1F) && (half & 1u) == ((kit >> 7) & 3) && uint32_t(kind >> 4) == (kit & 0x7F)) {
      found = entries + 8 * i;
      break;
    }
  }
  std::memcpy(colour, reinterpret_cast<const void*>(found + 2), sizeof colour);
}

void ReadHud(pes::MatchHud& out) {
  out = {};
  const uint64_t menu = At<uint64_t>(kMenuSlot), screens = menu ? At<uint64_t>(menu + kMenuScreens) : 0;
  if (!screens) return;
  const uint64_t record = screens + kScreenRecord;
  out.licence = At<uint8_t>(kPesOwnScoreboard) ? 0 : At<uint32_t>(kLicence);
  const uint64_t info = At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameMatchInfo) + kInfoBlock) + kBlockHeader;
  out.period = At<uint32_t>(info + kInfoPeriod);
  out.clock = At<float>(record + kClock);
  out.over = At<float>(record + kOver);
  out.added = At<float>(record + kAdded);
  out.is_over = At<uint8_t>(record + kIsOver);
  out.added_shown = At<uint8_t>(record + kAddedShown);
  out.long_extra_time = At<uint8_t>(record + kLongExtraTime);
  out.score_shown = At<uint8_t>(record + kScoreShown);
  out.radar_shown = At<uint8_t>(record + kRadarShown);
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams), teams = data + kTeams;
  const uint64_t tags = At<uint64_t>(screens + kScreenCursorName);
  const bool names = tags && !At<uint8_t>(info + kInfoSceneStands) && !At<uint8_t>(info + kInfoNoNames) && At<uint8_t>(data + kNamesOff) != 1;
  for (int side = 0; side < 2; ++side) {
    const uint64_t s = uint64_t(side);
    out.score[side] = At<uint8_t>(record + kScore + s);
    out.cards[side] = At<uint8_t>(record + kCards + s);
    ReadKitColours(teams, side, out.team_colour[side]);
    CopyText(menu + kMenuShortNames + kMenuNameStride * s, out.team_name[side], sizeof out.team_name[side]);
    const int choice = At<uint8_t>(data + kRadarChoice + s);
    if (choice > 0 && choice < kColourChoices)
      std::memcpy(out.radar_colour[side], reinterpret_cast<const void*>(kRadarColours + 16 * uint64_t(choice)), sizeof out.radar_colour[side]);
    else  // ponytail: PES's 0x1415146D0 may choose another of the kit's colours when the two teams' are alike
      for (int c = 0; c < 4; ++c) out.radar_colour[side][c] = c < 3 ? float(out.team_colour[side][0][c]) / 255.0f : 1.0f;
    const uint64_t state = record + kPlateState + kPlateStride * s,
                   blocks = record + kPlateBlocks + kPlateBlockStride * s;
    out.plate_shown[side] = At<uint8_t>(state) == 1 && !At<uint8_t>(blocks) && !At<uint8_t>(blocks + 1);  // 0x1420E7F10
    out.plate_card[side] = At<uint8_t>(state + kPlateCard);
    out.attack_level[side] = At<uint8_t>(record + kAttackLevel + kAttackStride * s);
    for (uint64_t t = 0; t < 4; ++t) out.tactics[side] |= uint8_t((At<uint8_t>(record + kTactics + kTacticsStride * s + kTacticStride * t) != 0) << t);
    out.stamina[side] = At<uint8_t>(state + kPlateStamina);
    std::memcpy(out.stamina_colour[side], reinterpret_cast<const void*>(kPalette + 4 * (out.stamina[side] > kStaminaLow ? kColourHigh : kColourLow)), 4);
    if (const uint64_t node = names ? At<uint64_t>(tags + kCursorNameNodes + 8 * s) : 0; node && At<uint8_t>(record + kControlShown + kControlStride * s)) {
      out.tag_shown[side] = 1;
      std::memcpy(out.tag_place[side], reinterpret_cast<const void*>(node + kNodeMiddle), sizeof out.tag_place[side]);
    }
  }
  for (uint64_t p = 0; p < 2; ++p) {  // the plates themselves go by their place on the screen
    const uint64_t plate = At<uint64_t>(screens + kScreenPlates + 8 * p);
    if (!plate) continue;
    const uint32_t team = At<uint32_t>(plate + kPlateTeam) & 1;
    out.plate_team[p] = uint8_t(team);
    out.plate_number[team] = At<int32_t>(plate + kPlateNumber);
    CopyText(plate + kPlateName, out.plate_name[team], sizeof out.plate_name[team]);
  }
}

// The officials' kit category of a competition, and its tag in the config's name (0x141EA2160; tags at 0x14351E460).
struct KitCategory { uint32_t key; const char* tag; };
KitCategory CategoryOf(uint32_t competition) {
  switch (competition) {
    case 5: return {1, "_LB_"};
    case 6: case 7: return {5, "_SDA_"};
    case 8: return {4, "_ACL_"};
    case 0x21: return {7, "_EU_"};
    default: return {0, "_DEF_"};
  }
}

uint64_t ColoursOf(uint32_t category) {
  const uint64_t head = At<uint64_t>(At<uint64_t>(At<uint64_t>(kOfficialColours) + kColoursOwner) + kColoursMap);
  for (uint64_t node = At<uint64_t>(head + kNodeParent); !At<uint8_t>(node + kNodeIsNil);) {
    const uint32_t key = At<uint32_t>(node + kNodeKey);
    if (key == category) return node + kNodeValue;
    node = At<uint64_t>(node + (category < key ? kNodeLeft : kNodeRight));
  }
  return 0;
}

// The officials' kit, as 0x141EA2160 names it. PES keeps only the files it loaded, so its pick runs again here.
void ReadOfficialKit(uint64_t uniform, char (&out)[sizeof(pes::MatchPeople::official_kit)]) {
  const uint32_t home = At<uint32_t>(uniform + kUniformCompetitions), away = At<uint32_t>(uniform + kUniformCompetitions + 4);
  KitCategory category = CategoryOf(home == away ? home : ~0u);
  uint64_t colours = ColoursOf(category.key);
  if (!colours) category = CategoryOf(~0u), colours = ColoursOf(category.key);
  int pick = 0;
  if (colours) {
    Run({kOfficialKitPick, colours, 0});
    pick = int(uint32_t(g_state.gpr[RAX]));
  }
  std::snprintf(out, sizeof out, "%s%s%d.bin", kOfficialKitPath, category.tag, pick + 1);
}

void ReadPeople(const pes::MatchFrame& frame, pes::MatchPeople& out) {
  static uint32_t known[pes::kMatchPlayers] = {};
  const uint64_t uniform = At<uint64_t>(At<uint64_t>(kUniformSlot) + kUniformImpl), database = At<uint64_t>(kDatabaseSlot);
  const auto* kits = reinterpret_cast<const void*>(uniform + kUniformKits);
  if (!out.official_kit[0] || std::memcmp(out.kit, kits, sizeof out.kit)) {  // the officials' goes by the teams' shirts: a new match, a new pick
    std::memcpy(out.kit, kits, sizeof out.kit);
    ReadOfficialKit(uniform, out.official_kit);
  }
  for (int i = 0; i < pes::kMatchPlayers; ++i) {
    const uint32_t id = frame.men[i].id;
    if (id == known[i]) continue;
    known[i] = id;
    if (!id) continue;  // nobody there: a match being loaded sets its men up one after the other
    out.number[i] = At<uint32_t>(At<uint64_t>(kMenSlots + 8 * uint64_t(i)) + kManNumber);
    for (const pes::CoachMan& man : frame.coach[i / pes::kOnPitch].man)  // a man who comes on is in a scene before he is in the match
      if (man.id == id) out.number[i] = man.shirt;
    std::memset(out.name[i], 0, sizeof out.name[i]);
    std::memset(out.look[i], 0, sizeof out.look[i]);
    if (const uint64_t player = Record(At<uint64_t>(database + kDatabasePlayers) + kPlayersTable, kPlayerStride, id))
      std::strncpy(out.name[i], Text(player + kPlayerPrintName), kPrintNameMax);
    if (const uint64_t look = Record(At<uint64_t>(database + kDatabaseLooks) + kLooksTable, sizeof out.look[i], id))
      std::memcpy(out.look[i], reinterpret_cast<const void*>(look), sizeof out.look[i]);
  }
}

uint64_t Ball() {
  const uint64_t match = At<uint64_t>(kMatchSlot), listener = match ? At<uint64_t>(match + kMatchCameraListener) : 0;
  const uint64_t world = listener ? At<uint64_t>(listener + kListenerWorld) : 0, reference = world + kWorldBall;
  if (!world || At<uint64_t>(reference) != kBallReferenceVtable) return 0;
  const uint64_t copy = At<uint64_t>(reference + kReferenceRecord);
  if (copy && At<uint64_t>(copy) != kBallVtable) Die("the ball's record is none", copy);
  return copy ? At<uint64_t>(copy + kBallData) : 0;
}

// The set of a ring of poses that was finished last, `back` sets before the next one to be written.
uint64_t FinishedSet(uint64_t manager, uint64_t back) {
  const uint64_t ring = manager ? At<uint64_t>(manager + kRingOf) : 0, sets = ring ? At<uint64_t>(ring + kRingSets) : 0;
  if (!sets) return 0;
  const uint64_t count = (At<uint64_t>(ring + kRingSetsEnd) - sets) / 8;
  return At<uint64_t>(sets + 8 * ((At<uint32_t>(ring + kRingNext) + count - back) % count));
}

void ReadBones(uint64_t bones, pes::MatchMan& out) {
  uint64_t at = At<uint64_t>(bones + kBonesJoints);
  for (int j = kBodyJoint + 1; j < pes::kMatchJoints; ++j, at += 2 * kJointStride) {
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(at), sizeof out.rotation[j]);
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(at + kJointStride), sizeof out.joint[j]);
  }
  std::memcpy(out.joint[kBodyJoint], out.joint[kMiddleJoint], sizeof out.joint[kBodyJoint]);
  out.rotation[kBodyJoint][0] = out.rotation[kBodyJoint][1] = out.rotation[kBodyJoint][2] = 0;
  out.rotation[kBodyJoint][3] = 1;
}

void ReadReplayMan(uint64_t man, pes::MatchMan& out) {
  out = {};
  const uint64_t bones = At<uint64_t>(man + kReplayManBones);
  if (!bones) return;
  out.present = 1;
  out.id = At<uint32_t>(man + kReplayManId);
  std::memcpy(out.position, reinterpret_cast<const void*>(man + kReplayManPosition), sizeof out.position);
  out.heading_rad = At<float>(man + kReplayManHeading);
  ReadBones(bones, out);
}

// The scene's player keeps a byte per kind of timing record, 1 while one of that kind runs (0x141F401B0); kinds 1 to 7 are the props the
// referee holds.
constexpr uint64_t kTimingRuns = 0xA80;
constexpr int kFirstProp = 1, kRefereeProps = 7;
uint32_t ReadRefereeProps(uint64_t player) {
  uint32_t held = 0;
  for (int i = 0; player && i < kRefereeProps; ++i) held |= uint32_t(At<uint8_t>(player + kTimingRuns + kFirstProp + i)) << i;
  return held;
}

bool Shown(uint64_t human) {
  const uint64_t model = human ? At<uint64_t>(human + kHumanModel) : 0;
  return model && At<uint8_t>(model + kModelShown);
}

void ReadHands(uint64_t face_hands, int index, pes::MatchHands& out) {
  out.known[index] = 0;
  const uint64_t manager = face_hands ? At<uint64_t>(face_hands + kFaceHandsHands) : 0;
  const uint64_t hands[2] = {FinishedSet(manager, 2), FinishedSet(manager, 1)};
  if (!hands[0] || !hands[1]) return;
  for (int side = 0; side < 2; ++side) {
    const uint64_t wrist = At<uint64_t>(hands[side] + kBonesJoints);
    if (At<float>(wrist + 12) != 1) return;  // not written yet: the wrist is the identity in every finished set
    for (uint64_t j = 0; j < uint64_t(pes::kFingerJoints); ++j)
      std::memcpy(out.finger[index][side][j], reinterpret_cast<const void*>(wrist + 2 * kJointStride * (j + 1)), sizeof out.finger[index][side][j]);
  }
  out.known[index] = 1;
}

// Whose place in the frame a man of a scene takes who is no man of the match yet, one who waits to come on: that of the man he comes on for, if that one
// is not in the scene himself, else another's of his side. -1: he does not wait (a substitute on the bench in the walk-out).
int PlaceForScene(const pes::MatchFrame& frame, uint32_t id, const bool (&taken)[pes::kMatchMen]) {
  for (int side = 0; side < 2; ++side) {
    const pes::MatchCoach& coach = frame.coach[side];
    const int first = side * pes::kOnPitch;
    for (int i = 0; i < coach.waiting; ++i) {
      if (coach.man[coach.on[i]].id != id || coach.off[i] >= pes::kOnPitch) continue;
      if (!taken[first + coach.off[i]]) return first + coach.off[i];
      for (int place = 1; place < pes::kOnPitch; ++place)
        if (!taken[first + place]) return first + place;
    }
  }
  return -1;
}

// The men a goal's scene moves: they take their players' models over from the match, which goes on with the others.
void ReadScene(pes::MatchFrame& frame) {
  const uint64_t director = At<uint64_t>(kDirector), owner = At<uint64_t>(kMatchOwner), replay = owner ? At<uint64_t>(owner + kOwnerReplay) : 0;
  uint64_t scene = director ? At<uint64_t>(director + kDirectorScene) : 0;
  if (!scene && replay) scene = At<uint64_t>(replay + kReplayScene);
  if (!scene && owner) scene = At<uint64_t>(owner + kOwnerEntrance);
  const uint64_t main = scene ? At<uint64_t>(scene + kSceneMain) : 0;
  ReadObjects(main, frame);
  ReadNets(frame.nets);
  frame.referee_props = ReadRefereeProps(main);
  if (!main) return;
  bool taken[pes::kMatchMen] = {};
  for (const bool of_the_match : {true, false})
    for (uint64_t at = At<uint64_t>(main + kMainMen); at < At<uint64_t>(main + kMainMenEnd); at += 8) {
      const uint64_t man = At<uint64_t>(at), human = man ? At<uint64_t>(man + kSceneManHuman) : 0;
      const uint64_t bones = human && At<uint8_t>(man + kSceneManPlays) ? FinishedSet(At<uint64_t>(human + kHumanBones), 1) : 0;
      if (!bones || At<uint64_t>(bones + kBonesJoints) == 0) continue;
      const uint32_t id = At<uint32_t>(man + kSceneManId);
      int i = 0;
      while (i < pes::kMatchMen && frame.men[i].id != id) ++i;
      if ((i < pes::kMatchMen) != of_the_match) continue;
      if (!of_the_match && (i = PlaceForScene(frame, id, taken)) < 0) continue;
      taken[i] = true;
      pes::MatchMan& out = frame.men[i];
      out.id = id;
      std::memcpy(out.position, reinterpret_cast<const void*>(man + kSceneManPosition), sizeof out.position);
      out.heading_rad = At<float>(man + kSceneManHeading_deg) * kRadPerDegree;
      ReadBones(bones, out);
      out.present = Shown(human);
      ReadHands(At<uint64_t>(man + kSceneManFaceHands), i, frame.hands);
    }
}

uint64_t ViewOnScreen() {
  return At<uint64_t>(kViewCount) ? At<uint64_t>(At<uint64_t>(At<uint64_t>(kViews) + kNodeBefore) + kNodeView) : 0;
}

// The replay whose picture is on the screen, or 0.
uint64_t ReplayOnScreen() {
  const uint64_t owner = At<uint64_t>(kMatchOwner), replay = owner ? At<uint64_t>(owner + kOwnerReplay) : 0;
  return replay && At<uint64_t>(replay + kReplayView) == ViewOnScreen() ? replay : 0;
}

// ponytail: a wipe uncovers with a movie of PES's, which nothing here plays: its picture goes at once.
float KeptPicture() {
  float kept = 0;
  for (uint64_t fade : ScreenFades()) {
    if (!fade) continue;
    const uint64_t kind = At<uint64_t>(fade);
    if (kind != kCrossFadeVtable && kind != kWipeVtable) continue;
    const int32_t state = At<int32_t>(fade + kFadeState);
    if (state == kFadeKeeps) return 1;
    if (state == kFadeGoes && kind == kCrossFadeVtable)
      kept = std::max(kept, 1 - (At<float>(fade + kFadeElapsed_s) + At<float>(fade + kFadeAhead_s)) / At<float>(fade + kFadeLasts_s));
  }
  return kept;
}

void ReadCamera(pes::MatchCamera& out) {
  static uint64_t last = 0;
  out = {};
  const uint64_t view = ViewOnScreen();
  if (!view) return;
  const uint64_t camera = At<uint64_t>(view + kViewCamera);
  std::memcpy(out.eye, reinterpret_cast<const void*>(camera + kCameraEye), sizeof out.eye);
  std::memcpy(out.target, reinterpret_cast<const void*>(camera + kCameraTarget), sizeof out.target);
  std::memcpy(out.up, reinterpret_cast<const void*>(camera + kCameraUp), sizeof out.up);
  out.fov_rad = At<float>(camera + kCameraFov);
  out.near_m = At<float>(camera + kCameraNear);
  out.far_m = At<float>(camera + kCameraFar);
  out.moved = camera == last && At<uint8_t>(camera + kCameraMoved);
  out.kept = KeptPicture();
  last = camera;
}

void Write(const pes::MatchFrame& frame) {
  const char* p = reinterpret_cast<const char*>(&frame);
  for (size_t left = sizeof frame; left > 0;) {
    const ssize_t n = write(STDOUT_FILENO, p, left);
    if (n <= 0) std::_Exit(0);  // the reader is gone
    p += n;
    left -= size_t(n);
  }
}

// The owner can take the match down (state 0x15) and build another one (0 to 0xD). PES shows its loading screen then: there is nothing to draw.
constexpr uint8_t kEntrance = 0x0E, kTakesDown = 0x15;
bool MatchStands() {
  const uint8_t state = At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerState);
  const uint64_t match = At<uint64_t>(kMatchSlot);
  return state >= kEntrance && state < kTakesDown && match && Ball() && At<uint64_t>(kMenSlots);
}

// What PES's sound has done since the last frame; what this one has no room for waits for the next.
void TellSound(pes::MatchCues& cues) {
  const auto put = [](const std::string& from, auto& to) {
    if (from.size() < sizeof to) std::strcpy(to, from.c_str());
    else std::fprintf(stderr, "pes_match: frame %d: too long for the frame: %s\n", g_frame, from.c_str()), to[0] = 0;
  };
  std::deque<SoundEvent>& events = SoundEvents();
  for (cues.count = 0; cues.count < pes::MatchCues::kMost && !events.empty(); events.pop_front()) {
    const SoundEvent& from = events.front();
    pes::MatchCue& to = cues.cue[cues.count++] = {.handle = from.handle, .value = from.volume, .ms = from.ms, .kind = pes::MatchCue::Kind(from.kind)};
    put(from.name, to.name);
    for (size_t i = 0; i < from.labels.size() && i < std::size(to.label); ++i) put(from.labels[i].second, to.label[i]);
  }
  cues.banks = 0;
  for (const std::string& bank : OpenSoundBanks())
    if (cues.banks < pes::MatchCues::kBanks) put(bank, cues.bank[cues.banks++]);
}

void ReadReport(pes::MatchReport& out) {
  constexpr uint64_t kGameEvents = 0x2A28, kEventsInBlock = 0x10, kEventsHeader = 8, kStatistics = 0x750D0;  // registry::EventInfo
  constexpr uint64_t kNames = kTeams + 0x1308;
  const uint64_t events = At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameEvents) + kEventsInBlock) + kEventsHeader;
  const uint64_t names = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams) + kNames;
  pes::ReadMatchReport(reinterpret_cast<const uint8_t*>(events + kStatistics), reinterpret_cast<const uint8_t*>(names), out);
}

void Send(int number) {
  static pes::MatchFrame frame{.magic = pes::kMatchFrameMagic};
  if (!MatchStands()) return;
  frame.number = uint32_t(number);
  frame.objects.no_stadium = frame.objects.count = 0;
  frame.stadium = At<uint32_t>(At<uint64_t>(kPreReadStadium) + kStadiumId);
  ReadSurroundings(frame);
  frame.over = WaitsAfterTheMatch();
  frame.at_break = WaitsAtBreak() && !frame.over;
  ReadReport(frame.report);
  if (!CoachPlanOpen()) ReadHud(frame.hud);
  ReadCoachBoard(frame.coach);
  ReadPopups(frame.popups);
  ReadDebug(g_files.Report(), frame.debug);
  g_files.TellCuts(frame.cuts);
  TellSound(frame.cues);
  const uint64_t replay = ReplayOnScreen();
  // The replay's view is up one frame before its camera and people hold a picture; PES's wipe covers that frame. The last one stays.
  if (replay && !At<uint64_t>(At<uint64_t>(replay + kReplayMen) + kReplayManBones)) {
    frame.camera.moved = 1;
    frame.camera.kept = KeptPicture();
    return Write(frame);
  }
  if (replay) {
    const uint64_t ball = At<uint64_t>(replay + kReplayBall);
    std::memcpy(frame.ball, reinterpret_cast<const void*>(ball + kReplayBallPosition), sizeof frame.ball);
    std::memcpy(frame.ball_rotation, reinterpret_cast<const void*>(ball + kReplayBallRotation), sizeof frame.ball_rotation);
    for (int i = 0; i < pes::kMatchMen; ++i) {
      const uint64_t man = At<uint64_t>(replay + kReplayMen + 8 * uint64_t(i));
      ReadReplayMan(man, frame.men[i]);
      frame.men[i].present &= Shown(At<uint64_t>(man + kReplayManHuman));
      ReadHands(At<uint64_t>(man + kReplayManFaceHands), i, frame.hands);
    }
  } else {
    const uint64_t ball = Ball();
    std::memcpy(frame.ball, reinterpret_cast<const void*>(ball + kBallPosition), sizeof frame.ball);
    std::memcpy(frame.ball_rotation, reinterpret_cast<const void*>(ball + kBallRotation), sizeof frame.ball_rotation);
    for (int i = 0; i < pes::kMatchMen; ++i) {
      const uint64_t man = At<uint64_t>(kMenSlots + 8 * uint64_t(i));
      ReadMan(i, frame.men[i]);
      frame.men[i].present &= man && Shown(At<uint64_t>(man + kManHuman));
      ReadHands(man ? At<uint64_t>(man + kManFaceHands) : 0, i, frame.hands);
    }
    ReadScene(frame);
  }
  ReadPeople(frame, frame.people);
  ReadCamera(frame.camera);
  Write(frame);
}

void OnFault(int sig, siginfo_t* info, void*) {
  char line[128];
  const int n = std::snprintf(line, sizeof line, "pes_match: frame %d: %s at %p\n", g_frame, sig == SIGALRM ? "loops" : strsignal(sig), info->si_addr);
  (void)!write(STDERR_FILENO, line, size_t(n));
  _exit(1);
}

}  // namespace

int main(int argc, char** argv) {
  constexpr int kNoMatch = 3;  // what --teams and --menu exit with for such a state
  uint32_t home = 0, away = 0;
  int plain = argc;  // the arguments before the first option
  std::optional<uint64_t> seed;
  bool one_match = false;
  bool teams_only = false, for_menus = false;
  const char* light_file = nullptr;  // only work out the light of --stadium, for --night, --weather and --season, into this file
  MatchSettings settings;
  for (int i = 1; i < argc; ++i) {
    const std::string_view option = argv[i];
    if (option == "--one-match") {
      one_match = true, plain = std::min(plain, i);
      continue;
    }
    if (option == "--teams" || option == "--menu") {
      (option == "--teams" ? teams_only : for_menus) = true, plain = std::min(plain, i);
      continue;
    }
    if (option == "--stadium-light") {
      plain = std::min(plain, i);
      if (++i == argc) break;
      light_file = argv[i];
      continue;
    }
    std::optional<uint32_t>* const setting = option.starts_with("--") ? Setting(settings, option.substr(2)) : nullptr;
    if (option != "--home" && option != "--away" && option != "--seed" && !setting) continue;
    plain = std::min(plain, i);
    if (++i == argc) break;
    const uint64_t value = std::strtoull(argv[i], nullptr, 10);
    if (setting) *setting = uint32_t(value);
    else if (option == "--seed") seed = value;
    else (option == "--home" ? home : away) = uint32_t(value);
  }
  if ((plain != 3 && plain != 4) || !home != !away) Die("usage: pes_match STATE_DIR IMAGE [PES_ROOT] [--teams | --menu | --home TEAM --away TEAM] [--seed N] [--one-match]\n"
        "       the next match's settings: [--minutes N] [--extra-time 0|1] [--shoot-out 0|1] [--stadium N] [--ball N] [--night 0|1] [--weather 0|1|2] [--season 0|1] [--grass 0|1|2] [--pitch 0|1|2]\n"
        "       [--level N] [--injuries 0|1] [--substitutions N] [--extra-substitutions N] [--home-condition N] [--away-condition N] [--home-kit N] [--away-kit N]");
  if (const int now = personality(0xFFFFFFFF); !(now & ADDR_NO_RANDOMIZE)) {  // a fixed layout: this program never lands on the state's ranges
    if (personality((unsigned long)(now) | ADDR_NO_RANDOMIZE) == -1) Die("cannot fix the address layout");
    execv("/proc/self/exe", argv);
    Die("cannot restart with a fixed address layout");
  }
  struct sigaction on_fault{};
  on_fault.sa_sigaction = OnFault;
  on_fault.sa_flags = SA_SIGINFO;
  for (int sig : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGALRM}) sigaction(sig, &on_fault, nullptr);

  const std::string dir = argv[1];
  Map(dir, argv[2]);
  // Windows' page of shared data: PES takes the time out of it to scramble numbers (0x140A3B640). In a state without it the time is 0.
  constexpr uint64_t kSharedData = 0x7FFE0000, kSharedDataBytes = 0x1000;
  mmap(reinterpret_cast<void*>(kSharedData), kSharedDataBytes, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  // The library that works out a stadium's light looks at its start for GEO_DISABLE_FMA4 in the environment (0x140225CF0). Set: on a CPU
  // with AMD's FMA4 (its test: 0x142391570) PES would use instructions the layer does not hold; without it, as on most, nothing changes.
  constexpr uint64_t kNoFma4 = 0x143AB3170;
  *reinterpret_cast<uint8_t*>(kNoFma4) = 1;
  g_heap.Reserve();
  for (const Range& r : g_over)
    if (mmap(reinterpret_cast<void*>(r.va), r.size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED | MAP_NORESERVE, g_mem, r.at) == MAP_FAILED)
      Die("a saved arena cannot be laid down", r.va);
  if (FILE* heap = std::fopen((dir + "/heap.txt").c_str(), "r")) {
    g_heap.Read(heap);
    std::fclose(heap);
    g_listens = false;  // a state of this program's: with its sounds only if they ran
  }
  if (FILE* sounds = std::fopen((dir + "/sounds.txt").c_str(), "r")) {
    ReadSounds(sounds);
    std::fclose(sounds);
    g_listens = true;
  }
  if (teams_only) return ListTeams(), NoMatchStands() ? kNoMatch : 0;
  ReadRuntimeSlots(argv[2]);
  if (plain == 4) {  // a layer without the scenes' functions plays on without their files
    if (__real_lookup(kSceneCameraKey).fn) g_files.Mount(argv[3]);
    else std::fprintf(stderr, "pes_match: the layer holds no goal scenes; they are not played\n");
  }
  FILE* start = std::fopen((dir + "/start.txt").c_str(), "r");
  if (!start) Die("the state has no start.txt");
  struct Later { int frame; uint64_t va; uint32_t value; };
  std::vector<Later> later;
  std::vector<std::pair<int, uint32_t>> posts;  // frame, message
  struct Repeated { int first, last; Call call; };
  std::vector<Repeated> repeated;
  char what[8];
  unsigned long long at, value;
  int frame_number;
  while (std::fscanf(start, "%7s", what) == 1) {
    if (!std::strcmp(what, "at") && std::fscanf(start, "%d %llx %llx", &frame_number, &at, &value) == 3) {
      later.push_back({frame_number, at, uint32_t(value)});
      continue;
    }
    if (!std::strcmp(what, "post") && std::fscanf(start, "%d %llx", &frame_number, &value) == 2) {
      posts.emplace_back(frame_number, uint32_t(value));
      continue;
    }
    if (int last; !std::strcmp(what, "call") && std::fscanf(start, "%d %d %llx %llx", &frame_number, &last, &at, &value) == 4) {
      repeated.push_back({frame_number, last, {at, value, 0}});
      continue;
    }
    if (std::fscanf(start, "%llx", &at) != 1) Die("start.txt: a line has no address");
    if (!std::strcmp(what, "tick")) continue;  // older states name the fades; ScreenFades finds them
    if (!std::strcmp(what, "seed")) seed = seed.value_or(at);  // in hex like every value; without the line, or --seed, every match is another
    else if (!std::strcmp(what, "frame")) g_frame = int(at);  // of a saved state, in hex like every value: the frame it was saved after
    else if (!std::strcmp(what, "set") && std::fscanf(start, "%llx", &value) == 1) {
      const uint32_t word = uint32_t(value);
      std::memcpy(reinterpret_cast<void*>(at), &word, sizeof word);
    } else Die("start.txt: a line is none of the ones above", at);
  }
  std::fclose(start);
  if (!seed) {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    constexpr uint64_t kMsPerS = 1000, kNsPerMs = 1'000'000;
    seed = uint64_t(now.tv_sec) * kMsPerS + uint64_t(now.tv_nsec) / kNsPerMs;
  }
  g_seed = *seed;
  std::fprintf(stderr, "pes_match: a match loaded in this run has the seed %llu\n", static_cast<unsigned long long>(g_seed));

  g_state.gs_base = g_start.teb;
  g_state.mem.flat = reinterpret_cast<uint8_t*>(1);  // every address is itself
  g_state.mem.flat_base = 1;
  g_state.mem.flat_size = ~0ULL >> 1;
  if (for_menus) return ListForMenus(CallPes), NoMatchStands() ? kNoMatch : 0;
  if (g_start.entry != kGraphRun) Die("the state is not one of a frame about to run its graph", g_start.entry);
  const uint64_t graph = g_start.gpr[RCX];
  const Call whole_frame = {kKernelFrame, g_start.gpr[RBX], g_start.gpr[RDI]};  // its two arguments, which it held there when it called the graph
  Call frame = g_frame ? whole_frame : Call{kGraphRun, graph, g_start.gpr[RDX]};  // the capture was taken inside a frame, a saved state after one
  bool teams_wait = home != 0;
  bool leaving = false, skip = false, left = false;
  if (!light_file && (!teams_wait && NoMatchStands())) Die("no match runs in this state: name two teams with --home and --away");
  if (teams_wait) SeedProgram();
  if (teams_wait && !NoMatchStands()) g_answers.push_back(kLeaveMatch);
  for (++g_frame;; ++g_frame) {
    alarm(kFrameLimit_s);
    SetPopupFrame(g_frame);
    SetSoundFrame(g_frame);
    const auto began = std::chrono::steady_clock::now();
    for (const Later& l : later)
      if (l.frame == g_frame) std::memcpy(reinterpret_cast<void*>(l.va), &l.value, sizeof l.value);
    for (const auto& [when, message] : posts)
      if (when == g_frame) g_answers.push_back(message);
    for (const Repeated& r : repeated)
      if (r.first <= g_frame && g_frame <= r.last) Run(r.call);
    ReadCoach(g_frame);
    if (const auto next = AskedMatch()) home = next->home, away = next->away, Update(settings, next->settings), teams_wait = home != 0, leaving = true, left = !teams_wait;
    if (one_match && left && NoMatchStands()) {  // left at its end, or by the order "leave"; without the option the program waits for another match
      std::fprintf(stderr, "pes_match: frame %d: the match is taken down\n", g_frame);
      std::_Exit(0);
    }
    if (one_match && !left && WaitsAfterTheMatch()) leaving = left = true;  // its replays are over; nobody will come and leave
    skip |= AskedSkip();
    if (skip) skip = !SkipWalkIn();
    if (leaving) SkipWalkIn();  // PES leaves a match from its kick-off on
    if (leaving && MatchRuns()) g_answers.push_back(kLeaveMatch);
    leaving = leaving && !MatchRuns() && !NoMatchStands();
    if (teams_wait && NoMatchStands()) {
      if (!PutTeams(CallPes, home, away, settings)) Die("the install lacks a team, or both");
      StartMatch(CallPes);
      teams_wait = false;
    }
    AnswerLightPackages();
    StopMovies();
    ReadFiles();
    const uint32_t alone = 0;
    std::memcpy(reinterpret_cast<void*>(graph + kGraphWorkers), &alone, sizeof alone);  // one frame's setting: the graph takes it and leaves "all"
    if (light_file) {
      pes::PesVfs vfs;
      std::string error;
      const StadiumLightWish wish{int(settings.stadium.value_or(0)), int(settings.season.value_or(0)), settings.night.value_or(0) != 0, settings.weather.value_or(0) != 0};
      if (!vfs.Mount(argv[3], &error) || !SolveStadiumLight(g_state, vfs, wish, light_file, &error)) Die(error.c_str());
      return 0;
    }
    RunFrame(frame);
    frame = whole_frame;
    StepNets(g_state, kDrawStep_s);
    if (g_listens) TellMarks(CallPes), Run({kSoundLoad, 0, 0}), Run({kSoundTick, 0, 0});
    PressContinue();
    Save();
    g_frame_ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - began).count();
    alarm(0);  // waiting for the reader is not looping
#ifdef PES_EMULATE
    TraceOwner();
#endif
    Send(g_frame);
  }
}
