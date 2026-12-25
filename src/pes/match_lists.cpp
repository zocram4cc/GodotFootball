#include "pes/match_lists.hpp"

#include <algorithm>
#include <cstring>

#include "pes/inflate.hpp"

namespace pes {

namespace {

// Ball.bin: number, place in the list, name.
constexpr size_t kBallBytes = 140, kBallPlace = 2, kBallName = 4;
// Stadium.bin: number, name in the menus; StadiumOrder.bin: stadium, place.
constexpr size_t kStadiumBytes = 392, kStadiumId = 4, kStadiumName = 8, kStadiumNameBytes = 181;
constexpr size_t kOrderBytes = 8, kOrderStadium = 2, kOrderPlace = 4;
// CompetitionEntry.bin: a team's place in a competition.
constexpr size_t kEntryBytes = 12, kEntryCompetition = 8, kEntryPlace = 9;
// CompetitionRegulation.bin: a competition or, with another number at kPhase, one of its phases; its name in 19 languages.
constexpr size_t kRegulationBytes = 2352, kCompetition = 8, kPhase = 10, kEnglishName = 480, kLanguageBytes = 115;
constexpr uint8_t kWhole = 0xFF;
// Competition.bin: number and a name such as SPAIN_D1_LEAGUE; Country.bin: the flag's number in bits 10 to 18, then the country's names, ended by zeros.
constexpr size_t kCompetitionBytes = 36, kCompetitionNumber = 5, kCompetitionName = 8, kCountryBytes = 1420, kCountryNames = 8;
constexpr uint32_t kFlagShift = 10, kFlagMask = 0x1FF;
// all.str: the count and place of its sections {place, bytes, place of the name}; a section: its count and number, then texts {number, u16 bytes,
// u16 letters, place}.
constexpr size_t kSectionBytes = 12, kSectionNumber = 4, kTextsStart = 8, kTextBytes = 12, kTextPlace = 8;

template <class T>
T At(std::span<const uint8_t> from, size_t at) {
  T v;
  std::memcpy(&v, from.data() + at, sizeof v);
  return v;
}

std::string TextAt(std::span<const uint8_t> from, size_t at, size_t most) {
  const char* const start = reinterpret_cast<const char*>(from.data() + at);
  return std::string(start, strnlen(start, std::min(most, from.size() - at)));
}

// INF: PES's own step from a competition to its country was not found; the names lead to the flags its pictures show.
int FlagOf(int competition, std::span<const uint8_t> competitions, std::span<const uint8_t> countries) {
  for (size_t at = 0; at < competitions.size(); at += kCompetitionBytes) {
    if (competitions[at + kCompetitionNumber] != competition) continue;
    const std::string name = TextAt(competitions, at + kCompetitionName, kCompetitionBytes - kCompetitionName);
    const std::string between = '\0' + name.substr(0, name.find('_')) + '\0';
    for (size_t country = 0; country < countries.size(); country += kCountryBytes) {
      const auto names = countries.subspan(country + kCountryNames - 1, kCountryBytes - kCountryNames + 1);
      if (std::search(names.begin(), names.end(), between.begin(), between.end()) != names.end())
        return int(At<uint32_t>(countries, country) >> kFlagShift & kFlagMask);
    }
  }
  return 0;
}

}  // namespace

std::vector<ListedBall> ParseBalls(std::span<const uint8_t> ball) {
  std::vector<std::pair<uint16_t, ListedBall>> placed;
  if (ball.size() % kBallBytes) return {};
  for (size_t at = 0; at < ball.size(); at += kBallBytes)
    placed.push_back({At<uint16_t>(ball, at + kBallPlace), {At<uint16_t>(ball, at), TextAt(ball, at + kBallName, kBallBytes - kBallName)}});
  std::stable_sort(placed.begin(), placed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  std::vector<ListedBall> out;
  for (auto& [place, b] : placed) out.push_back(std::move(b));
  return out;
}

std::vector<ListedStadium> ParseStadiums(std::span<const uint8_t> stadium, std::span<const uint8_t> order) {
  if (stadium.size() % kStadiumBytes || order.size() % kOrderBytes) return {};
  std::vector<std::pair<uint32_t, int>> places;
  for (size_t at = 0; at < order.size(); at += kOrderBytes) places.push_back({At<uint32_t>(order, at + kOrderPlace), At<uint16_t>(order, at + kOrderStadium)});
  std::stable_sort(places.begin(), places.end());
  std::vector<ListedStadium> out;
  for (const auto& [place, id] : places)
    for (size_t at = 0; at < stadium.size(); at += kStadiumBytes)
      if (At<uint16_t>(stadium, at + kStadiumId) == id) out.push_back({id, TextAt(stadium, at + kStadiumName, kStadiumNameBytes)});
  return out;
}

std::vector<ListedLeague> ParseLeagues(std::span<const uint8_t> entry, std::span<const uint8_t> regulation, std::span<const uint8_t> competition,
                                       std::span<const uint8_t> country) {
  if (entry.size() % kEntryBytes || regulation.size() % kRegulationBytes || competition.size() % kCompetitionBytes || country.size() % kCountryBytes) return {};
  std::map<int, std::vector<std::pair<uint8_t, uint32_t>>> teams;
  for (size_t at = 0; at < entry.size(); at += kEntryBytes) teams[entry[at + kEntryCompetition]].push_back({entry[at + kEntryPlace], At<uint32_t>(entry, at)});
  std::vector<ListedLeague> out;
  for (size_t at = 0; at < regulation.size(); at += kRegulationBytes) {
    const auto found = teams.find(regulation[at + kCompetition]);
    if (regulation[at + kPhase] != kWhole || found == teams.end()) continue;
    std::stable_sort(found->second.begin(), found->second.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    ListedLeague league{found->first, FlagOf(found->first, competition, country), TextAt(regulation, at + kEnglishName, kLanguageBytes), {}};
    for (const auto& [place, team] : found->second) league.teams.push_back(team);
    teams.erase(found);
    out.push_back(std::move(league));
  }
  return out;
}

std::optional<MatchLists> ReadMatchLists(const PesVfs& vfs, std::string* error) {
  const auto read = [&](const char* name) -> std::optional<Bytes> {
    const auto file = vfs.Read(std::string("common/etc/pesdb/") + name + ".bin", error);
    return file ? UnwrapWesys(*file, name, error) : std::nullopt;
  };
  const auto ball = read("Ball"), stadium = read("Stadium"), order = read("StadiumOrder"), entry = read("CompetitionEntry"), regulation = read("CompetitionRegulation"), competition = read("Competition"),
             country = read("Country");
  if (!ball || !stadium || !order || !entry || !regulation || !competition || !country) return std::nullopt;
  return MatchLists{ParseBalls(*ball), ParseStadiums(*stadium, *order), ParseLeagues(*entry, *regulation, *competition, *country)};
}

std::optional<MenuTexts> MenuTexts::Parse(std::span<const uint8_t> file) {
  const auto holds = [&](size_t at, size_t bytes) { return at <= file.size() && bytes <= file.size() - at; };
  if (!holds(0, 8)) return std::nullopt;
  MenuTexts out;
  const size_t sections = At<uint32_t>(file, 0), table = At<uint32_t>(file, 4);
  if (!holds(table, sections * kSectionBytes)) return std::nullopt;
  for (size_t i = 0; i < sections; ++i) {
    const size_t start = At<uint32_t>(file, table + kSectionBytes * i), bytes = At<uint32_t>(file, table + kSectionBytes * i + 4);
    if (!holds(start, std::max(bytes, kTextsStart))) return std::nullopt;
    const auto section = file.subspan(start, bytes);
    const size_t count = At<uint32_t>(section, 0);
    if (count > (bytes - kTextsStart) / kTextBytes) return std::nullopt;
    const uint32_t number = At<uint32_t>(section, kSectionNumber) << 16;
    for (size_t k = 0; k < count; ++k) {
      const size_t at = kTextsStart + kTextBytes * k, place = At<uint32_t>(section, at + kTextPlace);
      if (place >= bytes) return std::nullopt;
      out.texts_[number | At<uint32_t>(section, at)] = TextAt(section, place, bytes);
    }
  }
  return out;
}

std::string MenuTexts::Find(uint32_t number) const {
  const auto found = texts_.find(number);
  return found == texts_.end() ? "" : found->second;
}

}  // namespace pes
