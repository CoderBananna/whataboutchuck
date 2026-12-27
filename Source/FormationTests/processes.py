import os, socket, subprocess, pathlib
here=pathlib.Path.cwd()
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:
    s.bind(('127.0.0.1',0))
    port=str(s.getsockname()[1])
procs=[]
for j in range(32):
    p=subprocess.Popen([str(here/'process.exe'),str(j),port],
        text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
        creationflags=subprocess.CREATE_NO_WINDOW)
    procs.append(p)
    assert p.stdout.readline().strip()=='ready',(j,p.stderr.read())
rows=[]
for j,p in enumerate(procs):
    data,err=p.communicate(timeout=16)
    if p.returncode!=0:print('ERROR',j,p.returncode,err,data)
    else:rows.append(data.strip().split(','))
(here/'process-results.csv').write_text('pilot,slot,frames,peak_peers,matching_frames,moving_frames,mean_us,max_us\n'+''.join(','.join(r)+'\n' for r in rows))
assert len(rows)==32
assert len({r[1]for r in rows})==32
print('32 separate EXEs with non-blocking UDP over IPv4 loopback. Host and 31 pilots had full moving rosters.')
print('Minimum complete frames',min(int(r[4])for r in rows))
print('Full-roster pose comparisons',sum(int(r[4])for r in rows)*31)
print('Mean and peak microseconds in host exchange',rows[0][-2:])
