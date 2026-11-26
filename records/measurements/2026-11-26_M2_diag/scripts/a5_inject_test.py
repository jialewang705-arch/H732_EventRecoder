import sys,time,serial
from pyocd.core.helpers import ConnectHelper
out=sys.argv[1]
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target; t.reset_and_halt()
    ser=serial.Serial('COM5',115200,timeout=0.02); time.sleep(0.1); ser.reset_input_buffer()
    t.resume()
    data=bytearray(); t0=time.time(); ready=False; sent=False; sent2=False; sent3=False
    while True:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        el=time.time()-t0
        if (not ready) and (b'NET init' in data):
            ready=True; ready_at=el; print('boot ready at %.3f'%el)
        if ready and (not sent) and (el-ready_at>1.0):
            ser.write(b'T'); ser.flush(); time.sleep(0.2); ser.write(b'X'); ser.flush()
            sent=True; print('sent T+X at %.3f'%el)
        if el>13.5 and not sent2:
            ser.write(b'T'); ser.flush(); sent2=True; print('sent T#2 at %.3f'%el)
        if el>22.0 and not sent3:
            ser.write(b'T'); ser.flush(); sent3=True; print('sent T#3 at %.3f'%el)
        if el>30.0: break
        time.sleep(0.01)
    ser.close()
open(out,'wb').write(data)
print('raw bytes',len(data))