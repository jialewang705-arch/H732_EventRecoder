import sys,time,serial
from pyocd.core.helpers import ConnectHelper
DWT_CTRL=0xE0001000
DWT_CYCCNT=0xE0001004
DWT_LAR=0xE0001FB0
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target
    t.halt()
    print('before: CTRL=0x%08X CYCCNT=0x%08X LAR=0x%08X' % (t.read32(DWT_CTRL),t.read32(DWT_CYCCNT),t.read32(DWT_LAR)))
    t.resume()
    ser=serial.Serial('COM5',115200,timeout=0.02); ser.reset_input_buffer()
    data=b''; t0=time.time()
    while time.time()-t0<3.0:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        else: time.sleep(0.01)
    ser.close()
    for line in data.decode('ascii',errors='replace').splitlines():
        if line.startswith('HEALTH'):
            print(line)