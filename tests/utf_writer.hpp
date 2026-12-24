// Writes the @UTF tables of CRI's files (.acb, .acf) for tests.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

using Bytes = std::vector<uint8_t>;

inline void Be(Bytes* b, uint32_t v, int n) {
  for (int i = n; i-- > 0;) b->push_back(uint8_t(v >> (8 * i)));
}

struct Column { std::string name; uint8_t type; };  // 2 u16, 0 u8, 0xA string, 0xB data
struct Cell {
  uint32_t number = 0;
  std::string text;
  Bytes data;
};

// An @UTF table whose every column is stored per row.
inline Bytes Utf(const std::vector<Column>& columns, const std::vector<std::vector<Cell>>& rows) {
  const uint32_t sizes[] = {1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8};
  std::string strings;
  auto text = [&](const std::string& s) {
    const uint32_t at = uint32_t(strings.size());
    strings += s + '\0';
    return at;
  };
  Bytes schema, body, data;
  uint32_t row_size = 0;
  for (const Column& c : columns) {
    schema.push_back(uint8_t(0x50 | c.type));
    Be(&schema, text(c.name), 4);
    row_size += sizes[c.type];
  }
  for (const auto& row : rows)
    for (size_t i = 0; i < columns.size(); ++i) {
      if (columns[i].type == 0xB) {
        Be(&body, uint32_t(data.size()), 4);
        Be(&body, uint32_t(row[i].data.size()), 4);
        data.insert(data.end(), row[i].data.begin(), row[i].data.end());
      } else {
        Be(&body, columns[i].type == 0xA ? text(row[i].text) : row[i].number, int(sizes[columns[i].type]));
      }
    }
  // Offsets count from byte 8.
  const uint32_t rows_at = 24 + uint32_t(schema.size()), strings_at = rows_at + uint32_t(body.size()),
                 data_at = strings_at + uint32_t(strings.size());
  Bytes out = {'@', 'U', 'T', 'F'};
  Be(&out, data_at + uint32_t(data.size()), 4);
  Be(&out, 1, 2), Be(&out, rows_at, 2), Be(&out, strings_at, 4), Be(&out, data_at, 4), Be(&out, 0, 4);
  Be(&out, uint32_t(columns.size()), 2), Be(&out, row_size, 2), Be(&out, uint32_t(rows.size()), 4);
  out.insert(out.end(), schema.begin(), schema.end());
  out.insert(out.end(), body.begin(), body.end());
  out.insert(out.end(), strings.begin(), strings.end());
  out.insert(out.end(), data.begin(), data.end());
  return out;
}
