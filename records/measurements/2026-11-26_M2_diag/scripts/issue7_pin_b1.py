import sys,time,serial
from pyocd.core.helpers import ConnectHelper
out=sys.argv[1]
GPIOC_MODER=0x58020800
GPIOC_BSRR=0x58020818
s=ConnectHelper.session_with_chosen_probe(target_override='stm32h723xx')
with s:
    t=s.target; t.reset_and_halt()
    ser=serial.Serial('COM5',115200,timeout=0.02); time.sleep(0.1); ser.reset_input_buffer()
    t.resume()
    data=bytearray(); t0=time.time(); ready=False; ready_at=None; done=False
    while True:
        n=ser.in_waiting
        if n: data+=ser.read(n)
        el=time.time()-t0
        if (not ready) and (b'NET init' in data):
            ready=True; ready_at=el; print('ready %.3f'%el)
        if ready and (not done) and (el-ready_at>2.0):
            mod=t.read32(GPIOC_MODER)
            t.write32(GPIOC_MODER, (mod & ~(3<<26)) | (1<<26))  # PC13 output
            t.write32(GPIOC_BSRR, 1<<13)                        # PC13 high -> EXTI rising
            print('driving PC13 high at %.3f'%el)
            time.sleep(0.2)
            t.write32(GPIOC_BSRR, 1<<(13+16))                   # low
            t.write32(GPIOC_MODER, mod)                         # restore input
            print('restored PC13 at %.3f'%(time.time()-t0))
            done=True
        if el>16.0: break
        time.sleep(0.01)
    ser.close()
open(out,'wb').write(data)
print('raw',len(data))