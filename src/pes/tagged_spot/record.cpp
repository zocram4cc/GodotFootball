#include "record.hpp"

#include <cstring>

namespace pes::tagged_spot {

void Empty(Record& record, const Numbers& n) {
  record.kind = n.kind_empty;
  std::memset(record.spot, 0, sizeof(Record) - sizeof(record.kind));
}

uint64_t SpotOf(const Record& record, uint64_t address, uint64_t none, const Numbers& n) {
  return record.kind == n.kind_paced ? address + sizeof(record.kind) : none;
}

void SetFull(Record& record, float first, float second, float third, float fourth) {
  record.first = first;
  record.second = second;
  record.third = third;
  record.fourth = fourth;
}

void SetPaced(Record& record, float first, float second) {
  record.first = first;
  record.second = second;
}

}  // namespace pes::tagged_spot
