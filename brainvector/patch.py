from pathlib import Path
import sys
lilo=Path(sys.argv[1])
uboot=Path(sys.argv[2])
def edit(p, fn):
    s=p.read_text()
    p.write_text(fn(s))
def replace(s,a,b):
    assert a in s, a
    return s.replace(a,b,1)
def driver(s):
    s=s.replace('LIN_', 'BBV_').replace('IOCTL_BBV_DO_LINUX','IOCTL_LIN_DO_LINUX')
    s=replace(s,'std::wstring fn(L"\\\\Storage Card\\\\loader\\\\");','std::wstring fn(L"\\\\Storage Card\\\\\\u30a2\\u30d7\\u30ea\\\\BrainBeatVector\\\\vector-boot.bin");')
    s=replace(s,'auto iter = models.find(model);','if (model != L"ED-SH2") { ShowMessage(L"This demo is for PW-SH2 only.", L"BrainBeatVector", MB_ICONWARNING); return false; }\n    auto iter = models.find(model);')
    s=replace(s,'fn += model;','/* use only the fixed BrainBeatVector payload */')
    s=replace(s,'fileSize = GetFileSize(hUBoot, NULL);','fileSize = GetFileSize(hUBoot, NULL);\n    if (fileSize == 0 || fileSize > 0x180000) { CloseHandle(hUBoot); ShowMessage(L"Invalid BrainBeatVector payload size", L"BrainBeatVector", MB_ICONWARNING); return false; }')
    s=replace(s,'fileSize, &wReadSize, NULL))','fileSize, &wReadSize, NULL) || wReadSize != fileSize)')
    s=replace(s,'ShowMessage(L"Could not read the bootloader", L"BrainLILO", MB_ICONWARNING);','CloseHandle(hUBoot);\n        ShowMessage(L"Could not read the bootloader", L"BrainBeatVector", MB_ICONWARNING);')
    return s
edit(lilo/'BrainLILODrv.cpp',driver)
def wrapper(s):
    return s.replace('LIN0:', 'BBV0:').replace('L"LIN"', 'L"BBV"').replace('BrainLILODrv.dll','BrainBeatVectorDrv.dll')
edit(lilo/'BrainLILO.cpp',wrapper)
def launcher(s):
    s=replace(s,'HINSTANCE lib = LoadLibrary(L"BrainLILO");','if (MessageBox(NULL, L"Start BrainBeatVector? Windows CE will stop. Reset to return.", L"BrainBeatVector", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;\n    HINSTANCE lib = LoadLibrary(L"\\\\Storage Card\\\\\\u30a2\\u30d7\\u30ea\\\\BrainBeatVector\\\\BrainBeatVectorLoader.dll");')
    s=replace(s,'if (!lib)\n    {\n        return 1;','if (!lib)\n    {\n        MessageBox(NULL, L"Could not load BrainBeatVectorLoader.dll", L"BrainBeatVector", MB_ICONWARNING);\n        return 1;')
    return s
edit(lilo/'bootloader.cpp',launcher)
# Invoke the demo before the usual preboot environment import / autoboot.
edit(uboot/'common/main.c',lambda s:replace('#include <linux/delay.h>\n'+s,'\tcli_init();','\tcli_init();\n\t{ extern void brainbeat_demo(void); brainbeat_demo(); }\n\tputs("\\nBrainBeatVector ended. Reset the device to return to Windows CE.\\n");\n\tfor (;;) mdelay(100);'))
edit(uboot/'common/Makefile',lambda s:replace(s,'obj-y += main.o','obj-y += main.o brainbeat.o'))
