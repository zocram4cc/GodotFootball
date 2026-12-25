#include "style.hpp"

#include "numbers.hpp"

namespace pes::computer_coach {
namespace {

using match_periods::Period;
constexpr const StyleNumbers& n = kStyle;

// What he does when he needs a goal, when he wants to keep what he has, and when neither. Two coaches are as they are.
Style ToScore(Occasion occasion) {
  return occasion == Occasion::kBornAttacker ? Style::kOnlyAttacks : occasion == Occasion::kBornDefender ? Style::kBalanced : Style::kAttacks;
}
Style ToKeepIt(Occasion occasion) {
  return occasion == Occasion::kBornAttacker ? Style::kAttacks : occasion == Occasion::kBornDefender ? Style::kOnlyDefends : Style::kDefends;
}
Style ToWait(Occasion occasion) {
  return occasion == Occasion::kBornAttacker ? Style::kAttacks : occasion == Occasion::kBornDefender ? Style::kDefends : Style::kBalanced;
}
bool IsByNature(Occasion occasion) { return occasion == Occasion::kBornAttacker || occasion == Occasion::kBornDefender; }

StyleNumbers::Mix MixFor(Occasion occasion, float advantage) {
  if (occasion == Occasion::kBornAttacker) return n.born_attacker;
  if (occasion == Occasion::kBornDefender) return n.born_defender;
  if (advantage > n.clearly_stronger) return n.stronger;
  return -advantage > n.clearly_stronger ? n.weaker : n.even;
}

// Before the match. PES asks again and again until the clock's first minute is over; the last answer holds.
void Begin(Plan& plan, const Situation& at, const Dice& dice) {
  const auto mix = MixFor(plan.occasion, at.advantage);
  const int drawn = dice.Below(mix.attacks + mix.defends + mix.balanced);
  uint32_t from = 0, to = 0;
  if (drawn <= mix.attacks) plan.style = Style::kAttacks, from = n.attacks_until_from, to = n.until_to;
  else if (drawn <= mix.attacks + mix.defends) plan.style = Style::kDefends, from = n.defends_until_from, to = n.until_to;
  else plan.style = Style::kBalanced;
  if (IsByNature(plan.occasion)) from = to = n.never;

  plan.first_half_until = from;
  if (from != to) {
    plan.first_half_until += uint32_t(dice.Below(int(to - from)));
    if (plan.first_half_until > n.last_minute) plan.first_half_until = n.never;
  }
  plan.second_half_until = IsByNature(plan.occasion) ? uint32_t(dice.Below(int(n.by_nature_over)))
                                                     : uint32_t(dice.Below(int(n.result_counts_over))) + n.result_counts_from;
}

// He keeps to it until his minute, or until the score says otherwise.
Style InFirstHalf(const Plan& plan, const Situation& at) {
  if (at.minute >= plan.first_half_until) return Style::kBalanced;
  switch (plan.style) {
    case Style::kOnlyDefends:
    case Style::kDefends:
      if (at.now.own >= at.now.others) return plan.style;
      return plan.occasion == Occasion::kBornDefender ? Style::kDefends : Style::kBalanced;
    case Style::kAttacks:
    case Style::kOnlyAttacks:
      if (at.now.own <= at.now.others) return plan.style;
      return plan.occasion == Occasion::kBornAttacker ? Style::kAttacks : Style::kBalanced;
    default: return Style::kBalanced;
  }
}

// Step by step: from attack to balance when he is ahead, to attack when he is behind.
Style InSecondHalf(const Plan& plan, int lead) {
  const Occasion occasion = plan.occasion;
  switch (plan.style) {
    case Style::kOnlyDefends:
      if (lead < 0) return occasion == Occasion::kBornAttacker ? Style::kOnlyAttacks : Style::kBalanced;
      return lead == 0 ? ToWait(occasion) : plan.style;
    case Style::kDefends: return lead <= 0 ? ToScore(occasion) : plan.style;
    case Style::kAttacks: return lead > 0 ? ToKeepIt(occasion) : plan.style;
    case Style::kOnlyAttacks:
      if (lead > 0) return occasion == Occasion::kBornDefender ? Style::kOnlyDefends : ToWait(occasion);
      return lead == 0 ? ToWait(occasion) : plan.style;
    default: break;
  }
  if (lead > 1) return ToKeepIt(occasion);  // from balance only two goals move him
  return lead < -1 ? ToScore(occasion) : Style::kBalanced;
}

Style Usually(Plan& plan, const Situation& at, const Dice& dice) {
  if (at.period < Period::kHalfTime) {
    if (at.minute == 0) Begin(plan, at, dice);
    else plan.style = InFirstHalf(plan, at);
    return plan.style;
  }
  const int lead = Lead(at);
  if (at.period < Period::kBreakBeforeExtraTime && at.minute < plan.second_half_until) return InSecondHalf(plan, lead);
  return lead > 0 ? ToKeepIt(plan.occasion) : ToScore(plan.occasion);
}

Style InFirstLeg(const Plan& plan, const Situation& at) {
  if (at.periods_begun == 0) return Style::kBalanced;
  const int ahead = at.now.own - at.now.others;
  const int is_content = at.is_at_home ? 1 : 0;  // away a draw will do
  switch (plan.style) {
    case Style::kDefends: return ahead >= is_content ? plan.style : Style::kAttacks;
    case Style::kBalanced:
      if (ahead < is_content) return Style::kAttacks;
      return ahead > is_content ? Style::kDefends : plan.style;
    case Style::kAttacks:
      if (ahead <= 0) return plan.style;
      return at.is_at_home ? Style::kBalanced : Style::kDefends;
    default: return Style::kBalanced;
  }
}

Style InSecondLeg(const Situation& at) {
  const int ahead = at.now.own + at.first_leg.own - at.now.others - at.first_leg.others;
  if (ahead >= (at.is_at_home ? 2 : 1)) return Style::kDefends;
  return at.is_at_home && ahead > 0 ? Style::kBalanced : Style::kAttacks;
}

Style ForTheTable(const Situation& at) {
  if (!at.another_match_counts) return Style::kAttacks;
  return at.now.own >= at.now.others ? Style::kDefends : Style::kBalanced;
}

Style ToWin(const Situation& at) { return at.periods_begun > 0 && at.now.own > at.now.others ? Style::kBalanced : Style::kAttacks; }

}  // namespace

int Lead(const Situation& at) {
  const int lead = at.now.own - at.now.others + at.first_leg.own - at.first_leg.others;
  if (!at.is_second_leg) return at.now.own - at.now.others;
  const bool is_extra_time = at.periods_begun == 2 || at.periods_begun == 3;
  if (!at.away_goals_count || (is_extra_time && !at.away_goals_count_in_extra_time)) return lead;
  // His goals away and theirs, if whoever is behind drew level.
  int own = at.is_at_home ? at.first_leg.own : at.now.own, others = at.is_at_home ? at.now.others : at.first_leg.others;
  if (lead > 0 && at.is_at_home) others += lead;
  if (lead < 0 && !at.is_at_home) own -= lead;
  if (lead >= 0 && own > others) return lead + 1;
  return lead <= 0 && own < others ? lead - 1 : lead;
}

void ChooseStyle(Plan& plan, const Situation& at, const Dice& dice) {
  switch (plan.occasion) {
    case Occasion::kTable: plan.style = ForTheTable(at); return;
    case Occasion::kMustWin: plan.style = ToWin(at); return;
    case Occasion::kFirstLeg: plan.style = InFirstLeg(plan, at); return;
    case Occasion::kSecondLeg: plan.style = InSecondLeg(at); return;
    default: break;
  }
  plan.style = Usually(plan, at, dice);
  if (plan.occasion == Occasion::kBornAttacker && plan.style == Style::kDefends) plan.style = Style::kBalanced;
  if (plan.occasion == Occasion::kBornDefender && plan.style == Style::kAttacks) plan.style = Style::kBalanced;
}

}  // namespace pes::computer_coach
