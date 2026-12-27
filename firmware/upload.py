"""Run with Python. Keep the board off until the ISP prompt, then leave it on."""
from pathlib import Path
import sys
import subprocess
import os
import re
import binascii
import time

folder=Path(__file__).resolve().parent
packages=os.environ.get('PIANO_TOOLS', '')
sys.path.insert(0,packages)
import serial
from serial.tools.list_ports import comports

def marker(port,timeout=10):
    deadline=time.monotonic()+timeout
    window=b''
    while time.monotonic()<deadline:
        window=(window+port.read(1))[-3:]
        if window in (b'V2?',b'V2!'):
            return window
    raise TimeoutError('No V2 boot response. Cycle power and run upload.py --assets.')

def sync(port,assets):
    if marker(port)==b'V2!':
        print('Resource CRC already matches')
        return
    port.write(b'\xa5')
    for offset in range(0,4096,64):
        if not port.read_until(b'>',size=40).endswith(b'>'):
            raise TimeoutError('EEPROM block not ready')
        block=assets[offset:offset+64]
        port.write(block)
        response=port.read(64)
        if response!=block:
            raise IOError('Readback mismatch at '+hex(0x2600+offset))
        if offset%512==448:
            print('Verified',offset+64,'of 4096',flush=True)
    if marker(port)!=b'V2!':
        raise IOError('Firmware CRC mismatch')
    print('EEPROM byte comparison and board CRC OK')

def deploy():
    ports=[p.device for p in comports() if (p.vid,p.pid)==(0x1a86,0x7523)]
    if len(ports)!=1:
        raise RuntimeError('Expected one CH340: '+str(ports))
    device=ports[0]
    assets=(folder/'assets.bin').read_bytes()
    expected=int(re.search(r'ASSET_CRC (0x\w+)',(folder/'tables.h').read_text())[1],16)
    if len(assets)!=4096 or binascii.crc_hqx(assets,65535)!=expected:
        raise ValueError('Asset file inconsistent with tables.h')
    print(device,'V2',hex(expected),flush=True)
    if '--assets' not in sys.argv:
        subprocess.run([sys.executable,'-u','-m','stcgal','-P','auto','-p',device,
                        '-b','9600','piano2.hex'],check=True,cwd=folder,
                       env=dict(os.environ,PYTHONPATH=packages))
    with serial.Serial(device,9600,timeout=1,write_timeout=2) as port:
        sync(port,assets)

if __name__=='__main__':
    deploy()
