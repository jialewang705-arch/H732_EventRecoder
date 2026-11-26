import sys,time,serial
from pyocd.core.helpers import ConnectHelper
out=sys.argv[1]
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target; t.reset_and_halt()
    ser=serial.Serial('COM5',115200,timeout=0.05); time.sleep(0.2); ser.reset_input_buffer()
    t.resume()
    data=b''; t0=time.time()
    while time.time()-t0<5.0:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        else: time.sleep(0.01)
    ser.close()
open(out,'wb').write(data)
for line in data.decode('ascii',errors='replace').splitlines():
    print(line)