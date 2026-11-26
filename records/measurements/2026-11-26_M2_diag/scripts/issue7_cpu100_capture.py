import sys,time,serial,re
out=sys.argv[1]
ser=serial.Serial('COM5',115200,timeout=0.02); time.sleep(0.1); ser.reset_input_buffer()
data=bytearray(); t0=time.time(); btn_seen=False; last_save=0
while time.time()-t0 < 300.0:
    n=ser.in_waiting
    if n:
        chunk=ser.read(n); data+=chunk
        txt=data.decode('ascii',errors='replace')
        if ('btn=1' in txt) or ('btn=2' in txt) or ('btn=3' in txt):
            if not btn_seen:
                btn_seen=True; print('BTN DETECTED at %.1fs'%(time.time()-t0), flush=True)
    if time.time()-last_save>1.0:
        open(out,'wb').write(data); last_save=time.time()
    time.sleep(0.01)
ser.close(); open(out,'wb').write(data)
print('saved',len(data),'btn_seen',btn_seen, flush=True)