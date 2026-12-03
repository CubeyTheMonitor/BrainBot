"""Boot an original tiny x86 test sector in host QEMU, no proprietary OS."""
import pathlib, subprocess, tempfile
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    # mov dx,0xe9; mov al, 'B'; out dx,al; ...; hlt; loop
    code=bytearray(b"\xba\xe9\x00")
    for c in b"BRAINVM BOOT OK\n":
        code.extend((0xb0,c,0xee))
    code.extend(b"\xfa\xf4\xeb\xfd")
    sector=code.ljust(510,b"\0")+b"\x55\xaa"
    floppy=p/"boot.img"
    floppy.write_bytes(sector.ljust(1474560,b"\0"))
    subprocess.run(["qemu-img","create","-f","qcow2",str(p/"disk.qcow2"),"64M"],check=True)
    cmd=["qemu-system-i386","-machine","pc","-accel","tcg,thread=single","-cpu","486","-m","16","-display","none","-nic","none","-monitor","none","-serial","none","-drive",f"file={p/'disk.qcow2'},format=qcow2,if=ide","-drive",f"file={floppy},format=raw,if=floppy,readonly=on","-boot","order=ac","-debugcon",f"file:{p/'debug.txt'}"]
    try:
        subprocess.run(cmd,timeout=8,check=False)
    except subprocess.TimeoutExpired:
        pass
    assert b"BRAINVM BOOT OK" in (p/"debug.txt").read_bytes()
    print("Real x86 guest boot passed on CI host")
