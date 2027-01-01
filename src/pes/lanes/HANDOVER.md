# lanes: state

UNPROVEN: not built, not compared. Only `g++ -fsyntax-only` of pes_adapter.cpp passed.

## Written (pes_adapter.cpp)
14063CD90 14069CD40 140A79640 140A75740 140A72E70 140A4F230 1405A73C0 1405997F0 140602F20 14058E700 14060CFF0 14052A350 140616490
1406705D0 1406855F0 140529490 140676010 140670CB0 1405BC7F0 140A3F130 1405B02F0 14062F2B0 1409F4580 1421066D0 14063B5D0 140A54770
140600BE0 140431710 14063C5C0 14063EA30 140640C80 1406788B0 140678950 140698320

## Not written
140A58550 (handed out by the pool): it rebuilds two scrambled integers from the object, checks each against a hash, aborts on a
mismatch and returns first * 100 / second. An integrity check of a protected value: left for the owner / Main to decide.

## Where to look first when comparing
- Arguments whose width the short text does not show: 140A6D400 (1405...E700), 1406B8E40, 1405B94F0, 1409F2990, 1406B9270.
- 1409F4580 and 1421066D0 are written in the adapter, without a rules header of their own.
- 14062F2B0: which tuning record each number comes from (asked twice), and the branch that takes the quiet turn for the ball's place across.
- 140616490: the order of the calls in the checks before the opponents' list.
- The Written lists of the PES_REPLACE lines are first guesses.

## Next
`piece.sh CrossLane build`, then `check` with all the addresses above.
