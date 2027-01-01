// Which of three searches PES's 0x140600440 makes for each kind of asking (a switch), and the team's number that lets it ask.
#pragma once
#include <cstdint>

namespace pes::mate_by_kind {

enum Search : uint8_t { kNone, kFirst, kSecond, kThird, kFirstOrSecond };

inline constexpr int kKinds = 29;
// By kind, 0 to 28. kFirst is 0x1405FF850, kSecond 0x1405FF320, kThird 0x1405FFD60; what each looks for is OPEN.
inline constexpr Search kSearchOfKind[kKinds] = {
    kNone, kFirstOrSecond, kNone, kFirst, kNone, kFirstOrSecond, kFirstOrSecond, kNone, kSecond, kFirstOrSecond, kFirstOrSecond, kNone,
    kFirstOrSecond, kNone, kFirst, kFirstOrSecond, kNone, kFirst, kFirst, kSecond, kFirstOrSecond, kSecond, kThird, kFirstOrSecond, kFirst,
    kFirst, kNone, kSecond, kSecond};
inline constexpr int32_t kNobody = 255;
inline constexpr uint32_t kFlagFrom = 3, kFlagSpan = 1;

}  // namespace pes::mate_by_kind
