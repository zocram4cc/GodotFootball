#!/usr/bin/env python3
"""play_log.py: keeps what matches were like, man by man, in one small database.

    play_log.py add DB VARIANT HOME AWAY SEED LEVEL NAME   NAME.report (report.cpp), NAME.kicks and NAME.men (src/pes/play_log.cpp)
    play_log.py show DB                                    the variants side by side, and where attacks end

The frames of a match are not kept. Its kicks are, packed, so that a new question needs no new match.
"""
import collections
import re
import sqlite3
import statistics
import sys
import zlib

COUNTS = "shots target fouls offsides corners freekicks passes passed crosses intercepts tackles saves".split()
# PES's 19 rows of a man (docs/re/pes-re-match-report.md, 3b); those with a second number have it as NAME_of.
ROWS = ("goals pens_scored freekicks_scored assists shots passes crosses fouls freekicks corners intercepts r_minutes touches r_dribbled r_speed tackles clearances "
        "shots_faced saves").split()
WITH_PART = ("shots", "passes", "fouls", "tackles", "shots_faced")  # on target, arrived, offsides, won, on target
STOOD = "role ticks_with ticks_without up_with across_with metres_with up_without across_without metres_without sprinted".split()
KINDS = ("shoot clear in_front into_space forward change_sides safe cross early_cross long one_two first_time k12 to_target k14 k15 dribble feint keeper_clears k19 "
         "keeper_short keeper_pass coached pattern k24 nothing").split()
KICK = "tick kind sub side man up across play restart period chose ago room near open stage plan".split()
# Of a side: PES's sliders and styles as the plan has them (build_up 0: long passes), its instructions that are on, the attack level late in the first half.
TACTICS = ("support slider2 line compactness slider5 attacking build_up area positioning defence containment pressure instruction1 instruction2 instruction3 instruction4 "
           "attack_level").split()
PASSES, CLEARANCE, SHOT = (1, 2, 3, 16), 4, 5  # of a kick; also 6 a touch on the run, 7 a ball taken (each man's sums were compared with PES's own)
HALVES = (1, 3)  # of the periods; behind them come extra time and the shoot-out
LENGTH, BOX_LINE = 105.0, 36.0  # metres; from halfway to the edge of the box

MAN = ["match", "side", "id", "minutes", "motm", "rating", "dribbled_m", "speed_kmh"] + ROWS + [w + "_of" for w in WITH_PART] + STOOD + ["think_" + k for k in KINDS]
SCHEMA = """
create table if not exists match (id integer primary key, variant text, home int, away int, seed int, level int, frames int, period int, goals0 int, goals1 int, %s, kicks blob,
  unique (variant, home, away, seed, level));
create table if not exists player (team int, id int, name text, shirt int, position int, own_position int, style int, skills int, abilities text, primary key (team, id));
create table if not exists man (%s, condition int, primary key (match, side, id)) without rowid;
create table if not exists tactics (match int, side int, %s, primary key (match, side)) without rowid;
create table if not exists lines (match int, side int, zone int, ticks int, back real, middle real, front real, primary key (match, side, zone)) without rowid;
""" % (", ".join("%s%d int" % (c, s) for s in (0, 1) for c in ["possession"] + COUNTS), ", ".join(MAN), ", ".join(TACTICS))


def plain(name):
    """A name without PES's colour tags."""
    return re.sub(r"<[^>]*>|\$[0-9a-fA-F]{6}", "", name).strip().lower()


def number(word):
    return float(word) if "." in word else int(word)


def insert(db, table, values):
    db.execute("insert or replace into %s (%s) values (%s)" % (table, ",".join(values), ",".join("?" * len(values))), list(values.values()))


def add(path, variant, home, away, seed, level, name):
    teams = (int(home), int(away))
    with open(name + ".report", encoding="utf-8", errors="replace") as f:
        report = [line.rstrip("\n").split("\t") for line in f]
    head = [int(v) for v in next(r for r in report if r[0] == "match")[1:]]
    if head[1] != 10:
        raise SystemExit("%s: the match is not over (period %d)" % (name, head[1]))
    db = sqlite3.connect(path, timeout=60)
    db.executescript(SCHEMA)
    with open(name + ".kicks", "rb") as f:
        kicks = f.read()
    values = dict(variant=variant, home=teams[0], away=teams[1], seed=int(seed), level=int(level), frames=head[0], period=head[1], goals0=head[2], goals1=head[3], kicks=zlib.compress(kicks, 9))
    each = 1 + len(COUNTS)
    for side in (0, 1):
        for column, count in zip(["possession"] + COUNTS, head[4 + side * each:]):
            values["%s%d" % (column, side)] = count
    db.execute("delete from match where variant=? and home=? and away=? and seed=? and level=?", (variant, *teams, int(seed), int(level)))
    insert(db, "match", values)
    match = db.execute("select last_insert_rowid()").fetchone()[0]

    for r in report:
        if r[0] == "tactics":
            insert(db, "tactics", dict(match=match, side=int(r[1]), **dict(zip(TACTICS, map(int, r[2:])))))
    men, by_shirt = {}, collections.defaultdict(list)
    for r in report:
        if r[0] != "squad":
            continue
        side, who, shirt, position, own, condition, style, skills = map(int, r[1:9])
        insert(db, "player", dict(team=teams[side], id=who, name=r[-1], shirt=shirt, position=position, own_position=own, style=style, skills=skills, abilities=" ".join(r[9:-1])))
        men[side, who] = dict(match=match, side=side, id=who, condition=condition)
        by_shirt[side, shirt].append((who, plain(r[-1])))
    for r in report:
        if r[0] != "record":
            continue
        side, shirt = int(r[1]), int(r[2])
        same = by_shirt[side, shirt]
        who = next((n for n, called in same if called == plain(r[-1])), same[0][0] if len(same) == 1 else None)
        if who is None:
            print("%s: no man for %s" % (name, r[-1]), file=sys.stderr)
            continue
        figures = [int(v) for v in r[9:9 + 2 * len(ROWS)]]
        men[side, who].update(motm=int(r[4]), minutes=int(r[5]), rating=float(r[6]), dribbled_m=float(r[7]), speed_kmh=float(r[8]), **dict(zip(ROWS, figures[::2])),
                                 **{w + "_of": figures[2 * ROWS.index(w) + 1] for w in WITH_PART})
    with open(name + ".men") as f:
        for line in f:
            words = line.split()
            if words[0] == "lines":
                insert(db, "lines", dict(zip(("match", "side", "zone", "ticks", "back", "middle", "front"), [match] + words[1:])))
                continue
            side, who = int(words[1]), int(words[2])
            men.setdefault((side, who), dict(match=match, side=side, id=who)).update(zip(STOOD + ["think_" + k for k in KINDS], map(number, words[4:])))
    for man in men.values():
        if len(man) > 4:  # he was on the pitch
            insert(db, "man", man)
    db.commit()
    print("%s %s-%s seed %s level %s: %d:%d" % (variant, *teams, seed, level, head[2], head[3]))


def zone(up):
    return "own third" if up < -LENGTH / 6 else "middle" if up < LENGTH / 6 else "last third" if up < BOX_LINE else "at the box"


def attacks(packed):
    """[(side, kicks, how it ended, the last kick)] of a match."""
    kicks = [dict(zip(KICK, map(float, line.split()))) for line in zlib.decompress(packed).decode().splitlines()]
    out, now = [], []
    for kick in kicks:
        if kick["side"] not in (0, 1) or kick["period"] not in HALVES:
            continue
        if now and (kick["side"] != now[-1]["side"] or kick["period"] != now[-1]["period"]):
            last = now[-1]
            how = "shot" if last["kind"] == SHOT else "cleared" if last["kind"] == CLEARANCE else "pass lost" if last["kind"] in PASSES else "ball lost"
            out.append((int(last["side"]), now, how, last))
            now = []
        now.append(kick)
        if kick["kind"] == SHOT:
            out.append((int(kick["side"]), now, "shot", kick))
            now = []
    return out


def show(path):
    db = sqlite3.connect(path)
    db.row_factory = sqlite3.Row
    variants = [r[0] for r in db.execute("select variant from match group by variant order by min(id)")]
    print("| variant | matches | goals | 0-0 | 9+ | shots | on target | goals a shot | passes | interceptions | tackles | clearances | attacks | reach the box |")
    print("|" + "---|" * 14)
    for variant in variants:
        rows = db.execute("select * from match where variant=?", (variant,)).fetchall()
        goals = [r["goals0"] + r["goals1"] for r in rows]
        both = lambda c: sum(r[c + "0"] + r[c + "1"] for r in rows)
        spread = statistics.stdev(goals) / len(goals) ** 0.5 if len(goals) > 1 else 0
        clear = db.execute("select sum(clearances) from man join match on match.id=man.match where variant=?", (variant,)).fetchone()[0] or 0
        ends = [a for r in rows for a in attacks(r["kicks"])]
        box = sum(any(k["up"] > BOX_LINE for k in a[1]) for a in ends)
        n = len(rows)
        print("| %s | %d | %.2f +- %.2f | %d | %d | %.1f | %.1f | %.0f%% | %.0f | %.1f | %.1f | %.1f | %.0f | %.0f%% |" % (
            variant, n, statistics.mean(goals), spread, goals.count(0), sum(g >= 9 for g in goals), both("shots") / n, both("target") / n, 100 * sum(goals) / max(both("shots"), 1), both("passes") / n,
            both("intercepts") / n, both("tackles") / n, clear / n, len(ends) / n, 100 * box / max(len(ends), 1)))
    for variant in variants:
        rows = db.execute("select * from match where variant=?", (variant,)).fetchall()
        ends = collections.Counter((zone(a[3]["up"]), a[2]) for r in rows for a in attacks(r["kicks"]))
        hows = ["shot", "cleared", "pass lost", "ball lost"]
        print()
        print("Where attacks end in a match of %s" % variant)
        print()
        print("| | %s |" % " | ".join(hows))
        print("|" + "---|" * (len(hows) + 1))
        for where in ("own third", "middle", "last third", "at the box"):
            print("| %s | %s |" % (where, " | ".join("%.1f" % (ends[where, how] / len(rows)) for how in hows)))
        print("\n| ball without it, own end first | share | back line | midfield | gap |\n|---|---|---|---|---|")
        zones = db.execute("select zone, sum(ticks) t, sum(back*ticks)/max(sum(ticks),1) b, sum(middle*ticks)/max(sum(ticks),1) m from lines join match on match.id=lines.match where variant=? group by zone",
                           (variant,)).fetchall()
        for z in zones:
            print("| %d | %.0f%% | %.1f | %.1f | %.1f |" % (z["zone"] + 1, 100 * z["t"] / max(sum(o["t"] for o in zones), 1), z["b"], z["m"], z["m"] - z["b"]))


if __name__ == "__main__":
    if len(sys.argv) == 9 and sys.argv[1] == "add":
        add(*sys.argv[2:])
    elif len(sys.argv) == 3 and sys.argv[1] == "show":
        show(sys.argv[2])
    else:
        raise SystemExit(__doc__)
