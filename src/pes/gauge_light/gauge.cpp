#include "gauge.hpp"

namespace pes::gauge_light {

void Update(Questions& q, const Numbers& n) {
  if (unsigned(q.Shown()) >= unsigned(n.entries)) return;
  const float value = q.Value();
  q.Hand(value);
  q.Flag(n.full > value);
  q.Rest();
}

}  // namespace pes::gauge_light
