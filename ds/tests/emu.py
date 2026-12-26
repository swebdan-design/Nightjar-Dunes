# Runs the test build in the DeSmuME emulator with no window. pip install py-desmume pillow
import os, re, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
HERE = os.path.dirname(os.path.abspath(__file__))
ADDR = int(re.search(r'\.bss\.dbg\s+(0x[0-9a-f]+)', open(HERE + '/../build/arm9.map').read()).group(1), 16)
KEYS = dict(a='A', b='B', x='X', y='Y', l='L', r='R', up='UP', down='DOWN', left='LEFT', right='RIGHT', start='START', select='SELECT')
THINGS = 'nubian nacunda courser pallid sphinx whale tower luna devil devil2 devil3 jump'.split()
class DS:
    def __init__(s, rom=HERE + '/../nightjar-dunes-test.nds'): s.e = DeSmuME(); s.e.set_savetype(0); s.e.open(rom); s.held = []; s.run(1.2)
    def d(s, i): return s.e.memory.signed.read_long(ADDR + i * 4)
    def poke(s, i, v): s.e.memory.write_long(ADDR + i * 4, v)
    def run(s, sec, each=None):
        for i in range(max(1, int(sec * 60))):
            s.e.cycle(False)
            if each and i % 2 == 0: each(s)
    def hold(s, keys, sec, each=None):
        for k in s.held: s.e.input.keypad_rm_key(keymask(getattr(Keys, 'KEY_' + KEYS[k])))
        s.held = keys.split(); [s.e.input.keypad_add_key(keymask(getattr(Keys, 'KEY_' + KEYS[k]))) for k in s.held]; s.run(sec, each)
    def tap(s, k, sec=.1): s.hold(k, .1); s.hold('', sec)
    def touch(s, x, y): s.e.input.touch_set_pos(x, y); s.run(.12); s.e.input.touch_release(); s.run(.12)
    def go(s, thing, ride=None, auto=0): s.poke(41, auto); s.poke(40, (0 if ride is None else (ride + 1) * 100) + (17 if thing == 'send' else THINGS.index(thing) + 1)); s.run(.12)
    def shot(s): return s.e.screenshot()
    def state(s): return dict(mode='drive foot board sail'.split()[s.d(10)], state='ground air glide'.split()[s.d(11)], x=s.d(12) / 10, y=s.d(13) / 10, z=s.d(14) / 10, v=s.d(15) / 10, h=s.d(16) / 10, found=s.d(17), lap=s.d(18), best=s.d(19) / 10, air=s.d(20) / 10, ride=s.d(21), mark=s.d(22), score=s.d(23), grind=s.d(24), sink=s.d(27) / 100, auto=s.d(28))
def sheet(shots, path, cols=4):
    from PIL import Image
    w, h = shots[0].size; im = Image.new('RGB', (cols * (w + 6), -(-len(shots) // cols) * (h + 6)), (90, 0, 0)); [im.paste(q, ((i % cols) * (w + 6), i // cols * (h + 6))) for i, q in enumerate(shots)]; im.save(path)
