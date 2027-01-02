#!/usr/bin/env python3
"""batch.py kick NAME | batch.py matches LIST: the original through its menus, and its matches recorded. Run with sudo: reads PES's memory; keys and PES itself go as the user.
LIST: NAME LEVEL(0-6) MINUTES EXTRA(0/1) HOME AWAY(random picks) NIGHT WEATHER per line"""
import os, struct, subprocess, sys, time
H = os.environ['PES_REAL_WORK']; USER = os.stat(H).st_uid
import pwd; NAME = pwd.getpwuid(USER).pw_name
ROOT = os.environ['PES21_ROOT']; EXE = ROOT + '/PES2021.exe'
ENV = dict(HOME=pwd.getpwuid(USER).pw_dir, PATH='/usr/bin:/bin', XDG_RUNTIME_DIR='/run/user/%d' % USER, PULSE_SERVER='unix:/nonexistent', LANG='C.UTF-8', USER=NAME)
def user(cmd, **k): return subprocess.run(['setpriv', '--reuid', str(USER), '--regid', str(os.stat(H).st_gid), '--init-groups', '--'] + cmd, env=ENV, cwd=H, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL, **k)
def keys(text): user(['./key.sh'] + text.split())
def shot(name): user(['./shot.sh', name])
def log(*a): print(time.strftime('%H:%M:%S'), *a, flush=True)
def pid():
    p = subprocess.run(['pgrep', '-x', 'PES2021.exe'], capture_output=True, text=True).stdout.split()
    return int(p[0]) if p else 0
def owner():
    """(state, step) of the match's owner; (0, 0) in the menus."""
    try:
        with open('/proc/%d/mem' % pid(), 'rb', 0) as m:
            m.seek(0x1437F89E0); o = struct.unpack('<Q', m.read(8))[0]
            if not o: return 0, 0
            m.seek(o + 0x28); return tuple(m.read(2))
    except (OSError, ValueError): return -1, -1

def to_play(limit=200):
    """From the match page with Kick Off under the cursor to the first state of play."""
    keys('Return s1'); end = time.time() + limit
    while time.time() < end:
        s = owner()
        if s[0] == 0x10: return True
        if s[0] == 0xF or s[0] == 0xE and s[1] >= 5: keys('backslash s0.4')
        elif s[0] == 0xE: keys('Return s0.4')
        elif s[0] == -1: return False
        else: time.sleep(0.5)
    return False

def record(name, seconds=2400):
    """The recording runs in its own process; this one presses on at breaks and ends, as somebody at the pad would, and writes down when."""
    for p in ('states/' + name,): subprocess.run(['rm', '-rf', H + '/' + p])
    r = subprocess.Popen([sys.executable, H + '/record.py', H + '/states/' + name, EXE, H + '/rec/%s.zst' % name, str(seconds)], stdout=open(H + '/rec/%s.log' % name, 'w'), stderr=subprocess.STDOUT)
    last, since, told = None, time.time(), {}
    while r.poll() is None:
        s = owner()
        if s != last: log(name, 'owner %x %x' % (s[0] & 255, s[1] & 255)); last, since = s, time.time()
        if s[0] == 0x13 and time.time() - since > 3 or s[0] in (0x14,) and time.time() - since > 6:  # a menu waits
            log(name, 'presses Return'); keys('Return s1.5'); since = time.time() - 1
        time.sleep(0.1)
    log(name, open(H + '/rec/%s.log' % name).read().strip().replace('\n', ' | '))

def start():
    for i in range(25):
        if not pid(): break
        if i == 0 and os.path.exists(H + '/go.pid'): subprocess.run(['kill', '-TERM', '-' + open(H + '/go.pid').read().strip()], stderr=subprocess.DEVNULL)
        if i == 8: subprocess.run(['setpriv', '--reuid', str(USER), '--regid', str(os.stat(H).st_gid), '--init-groups', '--', 'wineserver', '-k'], env=dict(ENV, WINEPREFIX=H + '/pfx'))
        if i == 18: subprocess.run(['pkill', '-9', '-x', 'PES2021.exe'])
        time.sleep(1)
    subprocess.run(['rsync', '-a', '--delete', H + '/saves/', H + '/KONAMI/'])
    time.sleep(2)
    p = subprocess.Popen(['setpriv', '--reuid', str(USER), '--regid', str(os.stat(H).st_gid), '--init-groups', '--', './go.sh', 'PES2021.exe'], env=ENV, cwd=H, start_new_session=True,
                         stdin=subprocess.DEVNULL, stdout=open(H + '/pes.log', 'w'), stderr=subprocess.STDOUT)
    open(H + '/go.pid', 'w').write(str(p.pid))
    for _ in range(60):
        if pid(): break
        time.sleep(1)
    time.sleep(20)

sys.path.insert(0, H)
from page import Menu
SIDES, TEAMS = 'Exhibition/ExhibiSideSetting', 'Exhibition/ExhibiTeamSel'
def to_match_page(level, minutes, extra, random_home, random_away, tag):
    """From the title to the match page, the match set up, Kick Off under the cursor. PES starts from the same saves every time: Legend, ten minutes, no extra time,
    penalties. Each step waits for its page."""
    menu = Menu(pid())
    def page(): return [(n, s, t) for n, s, t in menu.pages() if n != 'BgManager']
    def on(name): return [t for n, s, t in page() if n == name and s == 10]
    def until(name, key, tries, wait):
        for _ in range(tries):
            if on(name): return True
            keys(key); end = time.time() + wait
            while time.time() < end and not on(name): time.sleep(0.1)
        return bool(on(name))
    if not until(SIDES, 'Return', 14, 3.5): log(tag, 'no side selection', [(n, s) for n, s, t in page()]); return False
    time.sleep(0.5)
    for _ in range(5):
        if menu.pad(on(SIDES)[0])['coach']: break
        keys('v s0.8')
    if not menu.pad(on(SIDES)[0])['coach'] or not until(TEAMS, 'Return', 3, 3): log(tag, 'no coach, or no team selection'); return False
    time.sleep(0.8)
    if random_home: keys('v s1.8')
    else: keys('Return s1.5')
    keys('Return s2')
    if random_away: keys('v s1.8')
    for _ in range(6):
        if not on(TEAMS): break
        keys('Return s2.2')
    time.sleep(1); shot(tag + '_page'); log(tag, 'pages', [(n, s) for n, s, t in page()])
    if on(TEAMS): return False
    keys('Right s0.6 Right s0.6 Return s1.8'); log(tag, 'pages', [(n, s) for n, s, t in page()])
    keys('Left s0.3 ' * (6 - level) + 'Down s0.3 ' + 'Left s0.3 ' * (10 - minutes) + ('Down s0.3 Right s0.3 ' if extra else '') + 's0.5'); shot(tag + '_set')
    keys('Escape s1.8 Left s0.6 Left s0.8'); shot(tag + '_kick'); return True

def matches(path):
    for line in open(path):
        w = line.split('#')[0].split()
        if not w: continue
        name, (level, minutes, extra, rh, ra) = w[0], map(int, w[1:6])
        if os.path.exists(H + '/rec/%s.ok' % name): continue
        for go in range(3):
            if os.path.exists(H + '/stop'): return log('stopped')
            log(name, 'level %d, %d minutes, extra time %d, try %d' % (level, minutes, extra, go + 1)); start()
            if not to_match_page(level, minutes, extra, rh, ra, name) or not to_play(): log(name, 'no play', owner()); shot(name + '_lost'); continue
            shot(name + '_play'); record(name)
            text = open(H + '/rec/%s.log' % name).read()
            if 'frames in' in text: open(H + '/rec/%s.ok' % name, 'w').write(line); break

def main():
    if sys.argv[1] == 'matches': return matches(sys.argv[2])
    if sys.argv[1] == 'kick':
        ok = to_play(); log('play', ok); shot('kick')
        if ok: record(sys.argv[2])
main()
