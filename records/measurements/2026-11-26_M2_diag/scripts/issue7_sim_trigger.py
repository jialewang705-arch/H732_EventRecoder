import sys,time,serial
from pyocd.core.helpers import ConnectHelper
out=sys.argv[1]
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target; t.reset_and_halt()
    ser=serial.Serial('COM5',115200,timeout=0.02); time.sleep(0.1); ser.reset_input_buffer()
    t.resume()
    data=bytearray(); t0=time.time(); ready=False; ready_at=None; sentB=False; sentT=False
    while True:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        el=time.time()-t0
        if (not ready) and (b'NET init' in data):
            ready=True; ready_at=el; print('ready %.3f'%el)
        if ready and (not sentB) and el-ready_at>1.0:
            ser.write(b'B'); ser.flush(); sentB=True; print('sent B %.3f'%el)
        if ready and (not sentT) and el-ready_at>10.0:
            ser.write(b'T'); ser.flush(); sentT=True; print('sent T %.3f'%el)
        if el>18.0: break
        time.sleep(0.01)
    ser.close()
open(out,'wb').write(data)
print('raw',len(data))