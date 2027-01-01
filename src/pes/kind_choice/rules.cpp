#include "rules.hpp"

namespace pes::kind_choice {

Handler Of(unsigned kind) {
  switch (kind) {
    case 1: return Handler::k927360;
    case 5:
    case 7:
    case 9: return Handler::k926E40;
    case 10: return Handler::k926EF0;
    case 12:
    case 15: return Handler::k926690;
    case 13:
    case 16: return Handler::k926C90;
    case 17: return Handler::k9266E0;
    case 20:
    case 21:
    case 22: return Handler::k9270F0;
    default: return Handler::kNone;
  }
}

}  // namespace pes::kind_choice
