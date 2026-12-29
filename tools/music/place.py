#!/usr/bin/env python3
"""Puts your own music into StarNET.

  python3 tools/music/place.py [seconds]

lib/xtra/music/assignments.tsv says which file belongs to which track, one per line:
  track <tab> file (seen from lib/xtra/music) <tab> 'you', if you chose the place yourself
tools/music/tracks.tsv lists all tracks. This makes a copy of each file with the same
loudness, named after its track, in lib/xtra/music/starnet, then writes music.cfg and
listen.html (all tracks, to listen to in the browser). It needs ffmpeg.
Files that did not change are left alone. With a number it stops after that many seconds;
run it again to go on.
"""
import concurrent.futures as cf, json, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.environ.get('STARNET') or os.path.dirname(os.path.dirname(HERE))
MUSIC = os.path.join(ROOT, 'lib/xtra/music')
OUT = os.path.join(MUSIC, 'starnet')
YOURS = set()
LOUD = -15.0        # LUFS, about as loud as TomeNET's own music
END = time.time() + float(sys.argv[1]) if len(sys.argv) > 1 else None

def run(*a):
    return subprocess.run(a, capture_output=True, text=True, errors='replace')

def tracks():
    r, tab = [], ''
    for l in open(os.path.join(HERE, 'tracks.tsv'), encoding='utf-8'):
        l = l.rstrip('\n')
        if l.startswith('## '): tab = l[3:]
        elif l and l[0] != '#':
            e, t, a, w = l.split('\t')
            r.append(dict(event=e, track=t, area=a, when=w, tab=tab))
    return r

def assignments():
    r = {}
    for l in open(os.path.join(MUSIC, 'assignments.tsv'), encoding='utf-8'):
        l = l.rstrip('\n')
        if l and l[0] != '#':
            t, f, by = (l + '\t').split('\t')[:3]
            r[t] = f
            if by: YOURS.add(t)
    return r

def convert(track, src, info):
    a, b = os.path.join(MUSIC, src), os.path.join(OUT, track + '.ogg')
    key = [src, os.path.getsize(a), int(os.path.getmtime(a)), LOUD]
    if info.get(track, {}).get('key') == key and os.path.exists(b): return track, info[track]
    if END and time.time() > END: return track, None
    e = run('ffmpeg', '-hide_banner', '-nostats', '-i', a, '-map', '0:a:0', '-af', 'ebur128=framelog=verbose', '-f', 'null', '-').stderr
    loud = float(re.findall(r'I:\s+(-?[\d.]+) LUFS', e)[-1])
    gain = max(-12.0, min(9.0, LOUD - loud))
    tmp = b + '.part'
    # only the sound: a cover picture inside would confuse the game
    p = run('ffmpeg', '-hide_banner', '-v', 'error', '-y', '-i', a, '-map', '0:a:0', '-map_metadata', '-1', '-metadata', 'title=' + track,
            '-af', 'volume=%.2fdB,alimiter=limit=0.97:level=disabled' % gain, '-ar', '44100', '-ac', '2', '-c:a', 'libvorbis', '-q:a', '6', '-f', 'ogg', tmp)
    if p.returncode or p.stderr.strip(): sys.exit('%s: %s' % (src, p.stderr))
    d = run('ffprobe', '-v', 'error', '-show_entries', 'format=duration:format_tags=title:stream_tags=title', '-of', 'json', a).stdout
    d = json.loads(d)
    tags = {k.lower(): v for x in [d.get('format', {})] + d.get('streams', []) for k, v in x.get('tags', {}).items()}
    os.replace(tmp, b)
    return track, dict(key=key, loud=loud, gain=round(gain, 1), secs=round(float(d['format']['duration'])), title=tags.get('title', ''))

def main():
    os.makedirs(OUT, exist_ok=True)
    T, A = tracks(), assignments()
    names = {t['track'] for t in T}
    bad = [t for t in A if t not in names]
    if bad: sys.exit('No such track: ' + ', '.join(bad))
    twice = {f for f in A.values() if list(A.values()).count(f) > 1}
    if twice: sys.exit('Used for more than one track: ' + ', '.join(sorted(twice)))
    gone = [f for f in A.values() if not os.path.exists(os.path.join(MUSIC, f))]
    if gone: sys.exit('No such file: ' + ', '.join(gone))
    I = os.path.join(OUT, 'info.json')
    info = json.load(open(I)) if os.path.exists(I) else {}
    left = 0
    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as ex:
        for f in cf.as_completed([ex.submit(convert, t, s, dict(info)) for t, s in A.items()]):
            t, r = f.result()
            if r: info[t] = r
            else: left += 1
    info = {t: info[t] for t in A if t in info}
    json.dump(info, open(I, 'w'), indent=1)
    if left:
        print('%d of %d done, %d to go: run it again.' % (len(info), len(A), left)); return
    write_cfg(T, A)
    write_page(T, A, info)
    print('%d of %d tracks have music.' % (len(A), len(T)))

# TomeNET's own pieces that nothing has replaced yet
OLD = [('generic', 'dungeons/generic.ogg'), ('town_generic', 'cities/generic.ogg'), ('town_generic_night', 'cities/generic, night.ogg'),
       ('dungeon_generic', 'dungeons/generic.ogg'), ('tomb', 'misc/tomb.ogg'), ('place_SecretParty', 'misc/extra.ogg'), ('misc', 'misc/misc.ogg'),
       ('event_ArenaTournamentFight', 'events/death match.ogg'), ('event_ArenaChallenge', 'events/arena.ogg'), ('fight_GreatHubbaGourd', 'events/halloween.ogg')]

def write_cfg(T, A):
    o = ['# music.cfg: which music plays where. Written by tools/music/place.py.',
         '# <name of the moment> = "file"   Several files: one of them is picked. ; in front switches it off.', '',
         '[title]', '', 'packname = StarNET', 'author = Perry', 'description = Music for every place in StarNET.', '']
    area = None
    for t in T:
        if t['area'] != area:
            area = t['area']; o += ['', '# ' + area]
        o.append('%s = "starnet/%s.ogg"' % (t['event'], t['track']) if t['track'] in A else '#%s = ' % t['event'])
    have = {t['event'] for t in T if t['track'] in A}
    o += ['', "# TomeNET's own music, where there is nothing new yet"]
    o += ['%s = "%s"' % (e, f) for e, f in OLD if e not in have and os.path.exists(os.path.join(MUSIC, f))]
    c = os.path.join(MUSIC, 'music.cfg')
    if os.path.exists(c) and 'place.py' not in open(c, encoding='utf-8', errors='replace').read(200):
        b = os.path.join(MUSIC, 'music-before.cfg')
        if not os.path.exists(b): open(b, 'wb').write(open(c, 'rb').read())
    open(c, 'w', encoding='utf-8').write('\n'.join(o) + '\n')

def write_page(T, A, info):
    p = os.path.join(HERE, 'listen.html')
    if not os.path.exists(p): return
    D = [dict(tab=t['tab'], area=t['area'], track=t['track'], when=t['when'],
              file=A.get(t['track'], ''), secs=info.get(t['track'], {}).get('secs', 0), title=info.get(t['track'], {}).get('title', ''), by=int(t['track'] in YOURS)) for t in T]
    h = open(p, encoding='utf-8').read()
    h = h.replace('/*TRACKS*/[]', json.dumps(D, ensure_ascii=False).replace('</', '<\\/'))
    open(os.path.join(MUSIC, 'listen.html'), 'w', encoding='utf-8').write(h)

if __name__ == '__main__': main()
