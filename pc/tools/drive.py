#!/usr/bin/env python3
"""Development: start the PC port, drive it with scripted pad input and take screenshots.

Usage: pc/tools/drive.py <exe> <disc.cue> <outdir> <script>

The script is a ';'-separated list of steps:
  wait:<seconds>             let the game run
  press:<buttons>:<frames>   queue buttons (comma-separated PsyZ names: start, cross, up...)
  shot:<name>                save <outdir>/<name>.png (the game window only, PsyZ /screenshot)
  get:<endpoint>             print a PsyZ debug server endpoint (config, metrics)
  vram:<name>                save the whole VRAM as <outdir>/<name>.png (PsyZ /vram)
Example: "wait:40;shot:title;press:start:4;wait:3;press:down:4;wait:1;press:cross:4;wait:20;shot:game"

The game runs with BIO2_DEBUG_PORT (screenshots) and BIO2_PAD_CMD (input, pc/src/autopad.c); its
log goes to <outdir>/game.log.
"""
import os, subprocess, sys, time, urllib.request

exe, disc, outdir, script = sys.argv[1:5]
os.makedirs(outdir, exist_ok=True)
port = 18000 + os.getpid() % 1000
padcmd = os.path.join(outdir, 'pad.cmd')
env = dict(os.environ, BIO2_DEBUG_PORT=str(port), BIO2_PAD_CMD=padcmd)
log = open(os.path.join(outdir, 'game.log'), 'w')
proc = subprocess.Popen([exe, disc], env=env, stdout=log, stderr=subprocess.STDOUT)
base = 'http://127.0.0.1:%d' % port

def request(path, method='GET'):
    req = urllib.request.Request(base + path, method=method)
    with urllib.request.urlopen(req, timeout=10) as r:
        return r.read()

try:
    for step in script.split(';'):
        if proc.poll() is not None:
            print('game exited with', proc.returncode)
            break
        kind, _, arg = step.partition(':')
        if kind == 'wait':
            time.sleep(float(arg))
        elif kind == 'press':
            buttons, _, frames = arg.partition(':')
            open(padcmd + '.tmp', 'w').write('%s %s\n' % (buttons, frames or '6'))
            os.replace(padcmd + '.tmp', padcmd)    # read by the game (pc/src/autopad.c)
            time.sleep(0.25)
        elif kind == 'get':
            print(request('/' + arg).decode(errors='replace')[:3000])
        elif kind == 'vram':
            open(os.path.join(outdir, arg + '.png'), 'wb').write(request('/vram'))
            print('vram', arg)
        elif kind == 'shot':
            data = request('/screenshot')
            open(os.path.join(outdir, arg + '.png'), 'wb').write(data)
            print('shot', arg)
finally:
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(5)
        except subprocess.TimeoutExpired:
            proc.kill()
