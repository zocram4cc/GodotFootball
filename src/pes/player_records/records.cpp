#include "records.hpp"

namespace pes::player_records {

const Record& Of(const Table& table, uint32_t number, const Numbers& n) {
  return number < n.records ? table.records[number] : *table.spare;
}

int Special(uint32_t number, const Numbers& n) {
  for (int i = 0; i < 4; ++i)
    if (number == n.special[i]) return i;
  return -1;
}

}  // namespace pes::player_records
