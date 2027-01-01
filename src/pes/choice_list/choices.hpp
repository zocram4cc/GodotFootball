// 0x1421112C0: which choices (by id; what each id is, OPEN) are offered, by the kind of the situation.
#pragma once

namespace pes::choice_list {

// Facts: Offer(id), Offered(id), and the questions asked below, in PES's order.
template <class Facts>
void AlwaysOffered(Facts& f) {
  for (int id : {23, 22, 0, 1, 17, 14, 11, 12}) f.Offer(id);
}

template <class Facts>
void ForTheFirstKind(Facts& f) {
  if (f.Busy() && f.Flag699820()) return;
  f.Offer(2);
  if (f.Held()) return;
  if (!(f.Busy() && f.Flag6997A0()) && !f.Flag699820()) f.Offer(3);
  if (f.StageIsThree()) f.Offer(7);
  f.Offer(4);
  f.Offer(10);
}

template <class Facts>
void ForTheSecondKind(Facts& f) {
  const bool answer = f.AskTen();
  f.Offer(3);
  f.Offer(2);
  if (answer && f.Held()) return;
  f.Offer(4);
  f.Offer(10);
}

template <class Facts>
void ForTheThirdKind(Facts& f) {
  if (f.ShortOfTheLine()) f.Offer(3);
  f.Offer(7);
  f.Offer(8);
}

template <class Facts>
void ForTheOtherKinds(Facts& f) {
  if (f.Barred() || f.Flag699820()) return;
  f.Offer(2);
  f.Offer(3);
  f.Offer(10);
  if (f.CountIsNotFour()) f.Offer(4);
}

template <class Facts>
void AddedAfterwards(Facts& f) {
  if (f.RestartIsThreeAndMarked() && !f.Offered(9)) f.Offer(9);
  if (f.SevenAndSixWanted()) {
    if (!f.Offered(7)) f.Offer(7);
    if (!f.Offered(6)) f.Offer(6);
  }
}

}  // namespace pes::choice_list
