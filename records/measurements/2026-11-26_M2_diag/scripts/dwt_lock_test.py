import sys,time,serial
from pyocd.core.helpers import ConnectHelper
out=sys.argv[1]
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target; t.reset_and_halt()
    # simulate a boot where DWT starts locked / CYCCNT disabled
    t.write32(0xE0001FB0, 0x00000000)        # LAR = 0 (lock)
    t.write32(0xE0001000, 0x40000000)        # CTRL: clear CYCCNTENA
    t.write32(0xE0001004, 0x00000000)        # CYCCNT = 0
    print('locked DWT: CTRL=0x%08X' % t.read32(0xE0001000))
    ser=serial.Serial('COM5',115200,timeout=0.02); time.sleep(0.1); ser.reset_input_buffer()
    t.resume()
    data=b''; t0=time.time()
    while time.time()-t0<4.0:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        else: time.sleep(0.01)
    ser.close()
open(out,'wb').write(data)
print('bytes',len(data))