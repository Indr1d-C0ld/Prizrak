import ssl,socket,struct,zlib,hashlib,subprocess,sys
sha=hashlib.sha256(ssl.PEM_cert_to_DER_cert(open('crt.pem').read())).hexdigest().upper()
ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain('crt.pem','key.pem')
def quadro(stato,ack):
 d=struct.pack('>4I',4294967295,3000000000,ack,stato)+bytes([1,2,3,4,5,6])+bytes(762)+bytes(26880)+bytes([1])*26880
 b=zlib.compress(d)
 return struct.pack('>I',len(b))+b
with socket.create_server(('127.0.0.1',18512)) as server:
 server.settimeout(10)
 p=subprocess.Popen(['java','-cp',sys.argv[1],'Prova',sha])
 for i in range(5):
  with server.accept()[0] as raw:
   raw.settimeout(5)
   try: s=ctx.wrap_socket(raw,server_side=True)
   except ssl.SSLError:
    assert i<2
    continue
   with s,s.makefile('rb') as f:
    assert i>=2
    assert f.readline()==b'PRZMFD1 012345\n'
    if i==2:
     s.sendall(b'NO\n')
     continue
    s.sendall(b'OK\n'+quadro(0,0)+quadro(1,0)+quadro(2,0))
    assert f.readline()==b'T 1 4294967295 3000000000 1 9\n'
    s.sendall(quadro(2,1))
    assert not f.read(1)
 assert p.wait()==0
