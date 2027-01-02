#include "gauge.hpp"

namespace pes::gauge_light {

void Update(Questions& q, const Numbers& n) {
  if (unsigned(q.Shown()) >= unsigned(n.entries)) return;
  const float value = q.Value();
  q.Hand(value);
  q.Flag(!(value >= n.full));  // PES: below, which a value that is no number is too
  q.Rest();
}

}  // namespace pes::gauge_light
