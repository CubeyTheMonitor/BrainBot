// BrainVM: small Xlib front end for real QEMU system emulation.
// No privileged operations, shell command construction, or physical disk access.
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <ctime>

using S=std::string;
struct VM { S id,name="New PC",iso,floppy; int ram=32,mb=512,cpu=0,boot=0; };
static const int RAM[]={8,16,24,32,48,64};
static const int DISK[]={64,128,256,512,1024,2048};
static const char* CPUS[]={"486","pentium","pentium2"};
static const char* BOOTS[]={"Disk","CD","Floppy"};
static bool in(const int* a,int n,int v){return std::find(a,a+n,v)!=a+n;}
static bool regular(const S& p){struct stat st{};return stat(p.c_str(),&st)==0&&S_ISREG(st.st_mode);}
static bool exists(const S& p){struct stat st{};return lstat(p.c_str(),&st)==0;}
static bool safePath(const S& p){return p.empty()|| (p.front()=='/'&&p.find_first_of(",\r\n")==S::npos);}
static bool validId(const S& p){return !p.empty()&&p.size()<50&&p.find_first_not_of("0123456789-")==S::npos;}
static bool valid(const VM& v){return validId(v.id)&&!v.name.empty()&&v.name.size()<=60&&v.name.find_first_of("\r\n")==S::npos&&in(RAM,6,v.ram)&&in(DISK,6,v.mb)&&v.cpu>=0&&v.cpu<3&&v.boot>=0&&v.boot<3&&safePath(v.iso)&&safePath(v.floppy);}
static S disk(const S& home,const VM& v){return home+"/"+v.id+".qcow2";}
static std::vector<S> args(const S& home,const VM& v){
    std::vector<S> a={"qemu-system-i386","-machine","pc","-accel","tcg,thread=single","-cpu",CPUS[v.cpu],"-smp","1","-m",std::to_string(v.ram),"-name",v.name,"-display","sdl,gl=off","-nic","none","-monitor","none","-serial","none","-parallel","none","-drive","file="+disk(home,v)+",format=qcow2,if=ide","-boot",v.boot==1?"order=dc":v.boot==2?"order=ac":"order=c"};
    if(!v.iso.empty()){a.push_back("-cdrom");a.push_back(v.iso);}
    if(!v.floppy.empty()){a.push_back("-drive");a.push_back("file="+v.floppy+",if=floppy,format=raw,readonly=on");}
    return a;
}
static pid_t spawn(const std::vector<S>& a,const S& log){
    std::vector<char*> argv;for(auto& x:a)argv.push_back(const_cast<char*>(x.c_str()));argv.push_back(nullptr);
    int fd=open(log.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);if(fd<0)return -1;
    pid_t p=fork();
    if(p==0){dup2(fd,STDOUT_FILENO);dup2(fd,STDERR_FILENO);close(fd);execvp(argv[0],argv.data());perror(argv[0]);_exit(127);}
    close(fd);return p;
}
static S tail(const S& path){std::ifstream f(path);S line,last;while(std::getline(f,line))if(!line.empty())last=line;return last;}
static bool save(const S& root,const std::vector<VM>& vs){
    S tmp=root+"/machines.tmp", dest=root+"/machines.txt";
    std::ofstream f(tmp);if(!f)return false;
    for(auto& v:vs)f<<std::quoted(v.id)<<' '<<std::quoted(v.name)<<' '<<v.ram<<' '<<v.mb<<' '<<v.cpu<<' '<<v.boot<<' '<<std::quoted(v.iso)<<' '<<std::quoted(v.floppy)<<'\n';
    f.close();return !!f&&rename(tmp.c_str(),dest.c_str())==0;
}
static std::vector<VM> load(const S& root){
    std::vector<VM> vs;std::ifstream f(root+"/machines.txt");VM v;
    while(f>>std::quoted(v.id)>>std::quoted(v.name)>>v.ram>>v.mb>>v.cpu>>v.boot>>std::quoted(v.iso)>>std::quoted(v.floppy)){
        if(valid(v)&&std::none_of(vs.begin(),vs.end(),[&](const VM& x){return x.id==v.id;}))vs.push_back(v);
    }
    return vs;
}
static S makeId(const S& root,const std::vector<VM>& vs){
    S base=std::to_string((long long)time(nullptr))+"-"+std::to_string((long long)getpid());
    for(int i=0;;i++){S id=base+"-"+std::to_string(i);VM t;t.id=id;if(!exists(disk(root,t))&&std::none_of(vs.begin(),vs.end(),[&](const VM& v){return v.id==id;}))return id;}
}
struct Hit{int x,y,w,h,action;};
class UI {
    Display* d;int scr;Window win;GC gc;XFontStruct* font;Atom wmClose;Pixmap pix=0;int W=480,H=272;
    unsigned long bg,bar,panel,white,ink,muted,blue,green,line;
    std::vector<Hit> hits;std::vector<VM> vs;S root,status="Ready",log;
    VM draft;int sel=-1,first=0,editing=0,field=0;pid_t child=-1;bool running=true,confirm=false;
    int X(int n){return n*W/480;}int Y(int n){return n*H/272;}
    unsigned long color(const char* s){XColor a,b;return XAllocNamedColor(d,DefaultColormap(d,scr),s,&a,&b)?a.pixel:BlackPixel(d,scr);}
    void rect(int x,int y,int w,int h,unsigned long c){XSetForeground(d,gc,c);XFillRectangle(d,pix,gc,X(x),Y(y),std::max(1,X(w)),std::max(1,Y(h)));}
    void text(int x,int y,S s,unsigned long c,int maxw=460){int width=std::max(6,X(maxw));while(!s.empty()&&XTextWidth(font,s.c_str(),s.size())>width)s.pop_back();XSetForeground(d,gc,c);XDrawString(d,pix,gc,X(x),Y(y),s.c_str(),s.size());}
    void button(int x,int y,int w,int h,const S& t,int a,bool enabled=true,bool active=false){rect(x,y,w,h,line);rect(x+1,y+1,w-2,h-2,active?blue:panel);text(x+5,y+h/2+4,t,enabled?(active?white:ink):muted,w-8);if(enabled)hits.push_back({x,y,w,h,a});}
    void labelField(int y,const S& label,const S& val,int a){text(15,y+13,label,ink,80);button(96,y,369,22,val.empty()?"(none)":val,a,true,field==a);}
    void cycle(int& n,const int* a,int count){int i=0;while(i<count&&a[i]!=n)i++;n=a[(i+1)%count];}
    bool selected(){return sel>=0&&sel<(int)vs.size();}
    bool mediaOK(const VM& v){if(!v.iso.empty()&&!regular(v.iso)){status="ISO file not found";return false;}if(!v.floppy.empty()&&!regular(v.floppy)){status="Floppy file not found";return false;}return true;}
    void start(){
        if(!selected()||child>0)return;
        VM v=vs[sel];if(!valid(v)||!mediaOK(v)){if(!valid(v))status="Invalid machine settings";return;}
        if(v.boot==1&&v.iso.empty()){status="Mount an ISO first";return;}if(v.boot==2&&v.floppy.empty()){status="Mount a floppy first";return;}
        S p=disk(root,v);
        if(!exists(p)){
            // O_EXCL prevents overwriting existing disk images.
            int fd=open(p.c_str(),O_CREAT|O_EXCL|O_WRONLY,0600);if(fd<0){status="Disk creation failed";return;}close(fd);
            pid_t q=spawn({"qemu-img","create","-f","qcow2",p,std::to_string(v.mb)+"M"},log);int rc=0;
            if(q<0||waitpid(q,&rc,0)!=q||!WIFEXITED(rc)||WEXITSTATUS(rc)!=0){unlink(p.c_str());status="Disk error: "+tail(log);return;}
        }
        if(!regular(p)){status="Disk is not a regular file";return;}
        child=spawn(args(root,v),log);
        if(child<0){status="Could not launch QEMU";return;}status="Running - close guest window to stop";
    }
    void action(int a){
        if(editing){
            if(a==20||a==23||a==24){field=a;return;}
            if(a==21)cycle(draft.ram,RAM,6);
            if(a==22&&!exists(disk(root,draft)))cycle(draft.mb,DISK,6);
            if(a==25)draft.cpu=(draft.cpu+1)%3;
            if(a==26)draft.boot=(draft.boot+1)%3;
            if(a==27){if(!valid(draft)){status="Use a name and absolute paths (no commas)";return;}auto next=vs;if(editing==1)next.push_back(draft);else next[sel]=draft;if(!save(root,next)){status="Could not save settings";return;}vs.swap(next);if(editing==1)sel=(int)vs.size()-1;first=std::max(0,sel-5);editing=field=0;status="Machine saved";}
            if(a==28){editing=field=0;status="Cancelled";}
            if(a==29){draft.iso.clear();field=0;}
            if(a==30){draft.floppy.clear();field=0;}
            return;
        }
        if(a!=4)confirm=false;
        if(a>=100){sel=a-100;return;}
        if(a==1&&child<=0){draft=VM{};draft.id=makeId(root,vs);editing=1;field=20;status="New virtual machine";}
        if(a==2&&selected()&&child<=0){draft=vs[sel];editing=2;field=0;status="Machine settings";}
        if(a==3)start();
        if(a==4&&selected()&&child<=0){if(!confirm){confirm=true;status="Tap Remove again (keeps virtual disk)";}else{auto next=vs;next.erase(next.begin()+sel);if(save(root,next)){vs.swap(next);sel=vs.empty()?-1:std::min(sel,(int)vs.size()-1);first=std::max(0,sel-5);status="Removed from list; disk kept";}else status="Could not save";confirm=false;}}
        if(a==5){if(child>0)status="Close the QEMU guest window first";else running=false;}
        if(a==6)first=std::max(0,first-1);
        if(a==7)first=std::min(std::max(0,(int)vs.size()-6),first+1);
    }
    void draw(){
        hits.clear();rect(0,0,480,272,bg);rect(0,0,480,23,bar);text(8,16,"BrainVM Manager",white,360);button(437,3,40,17,"Exit",5);
        if(editing){
            text(10,39,editing==1?"Create virtual machine":"Virtual machine settings",ink);
            labelField(43,"Name",draft.name,20);
            text(15,80,"RAM",ink);button(96,67,111,22,std::to_string(draft.ram)+" MB",21);
            text(221,80,"Disk",ink);button(270,67,195,22,std::to_string(draft.mb)+" MB"+(exists(disk(root,draft))?" (fixed)":""),22,!exists(disk(root,draft)));
            text(15,104,"CPU",ink);button(96,91,111,22,CPUS[draft.cpu],25);text(221,104,"Boot",ink);button(270,91,195,22,BOOTS[draft.boot],26);
            text(15,128,"ISO",ink);button(96,115,319,22,draft.iso.empty()?"(none)":draft.iso,23,true,field==23);button(419,115,46,22,"Clear",29);
            text(15,152,"Floppy",ink);button(96,139,319,22,draft.floppy.empty()?"(none)":draft.floppy,24,true,field==24);button(419,139,46,22,"Clear",30);
            text(15,178,"Tap fields to type a full file path.",muted);
            text(15,194,"RAM: 16-32 MB recommended; disk created on Start.",muted);
            text(15,210,"Floppy is read-only. Network disabled.",muted);
            button(290,220,85,23,"Save",27);button(380,220,85,23,"Cancel",28);
        }else{
            button(6,28,79,29,"+ New",1,child<=0);button(90,28,91,29,"Settings",2,selected()&&child<=0);button(186,28,81,29,"> Start",3,selected()&&child<=0);button(272,28,91,29,"Remove",4,selected()&&child<=0);button(368,28,50,29,"Up",6,first>0);button(422,28,52,29,"Down",7,first+6<(int)vs.size());
            rect(6,62,213,176,line);rect(7,63,211,174,white);
            for(int i=0;i<6&&i+first<(int)vs.size();i++){int k=i+first,y=64+i*28;rect(8,y,209,27,k==sel?blue:white);text(14,y+11,vs[k].name,k==sel?white:ink,195);text(14,y+23,child>0&&k==sel?"Running":std::to_string(vs[k].ram)+" MB | Powered off",k==sel?white:muted,195);hits.push_back({8,y,209,27,100+k});}
            if(vs.empty())text(15,82,"No machines. Tap New.",muted,195);
            rect(225,62,249,176,panel);rect(235,70,229,57,bar);
            text(248,92,child>0?"QEMU running":"BrainVM",white,200);text(248,110,child>0?"Guest in separate window":"x86 / TCG emulation",white,200);
            if(selected()){VM& v=vs[sel];text(236,145,v.name,ink,225);text(236,162,S("CPU: ")+CPUS[v.cpu]+"   RAM: "+std::to_string(v.ram)+" MB",ink,225);text(236,179,"Disk: "+std::to_string(v.mb)+" MB qcow2",ink,225);text(236,196,S("Boot: ")+BOOTS[v.boot],ink,225);text(236,213,"ISO: "+(v.iso.empty()?S("none"):v.iso),muted,225);text(236,230,"Floppy: "+(v.floppy.empty()?S("none"):v.floppy),muted,225);}
        }
        rect(0,249,480,23,bar);text(8,264,status,white,464);
        XCopyArea(d,pix,win,gc,0,0,W,H,0,0);XFlush(d);
    }
public:
    UI(Display* display,S home):d(display),scr(DefaultScreen(d)),root(home){
        log=root+"/qemu.log";vs=load(root);if(!vs.empty())sel=0;
        win=XCreateSimpleWindow(d,RootWindow(d,scr),0,0,480,272,0,BlackPixel(d,scr),WhitePixel(d,scr));
        XStoreName(d,win,"BrainVM Manager");gc=XCreateGC(d,win,0,nullptr);font=XLoadQueryFont(d,"6x13");if(!font)font=XLoadQueryFont(d,"fixed");if(!font)throw 1;XSetFont(d,gc,font->fid);
        bg=color("#d9dee5");bar=color("#254878");panel=color("#f0f2f5");white=color("#ffffff");ink=color("#20252d");muted=color("#586676");blue=color("#316ac5");green=color("#28863a");line=color("#8997a8");
        wmClose=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,win,&wmClose,1);
        XSizeHints hint{};hint.flags=PMinSize;hint.min_width=400;hint.min_height=240;XSetWMNormalHints(d,win,&hint);
        XSelectInput(d,win,ExposureMask|StructureNotifyMask|ButtonPressMask|KeyPressMask);XMapWindow(d,win);
        pix=XCreatePixmap(d,win,W,H,DefaultDepth(d,scr));
    }
    ~UI(){if(pix)XFreePixmap(d,pix);XFreeFont(d,font);XFreeGC(d,gc);XDestroyWindow(d,win);}
    void loop(){
        draw();while(running){bool repaint=false;
            while(XPending(d)){
                XEvent e;XNextEvent(d,&e);
                if(e.type==Expose)repaint=true;
                if(e.type==ConfigureNotify&&(e.xconfigure.width!=W||e.xconfigure.height!=H)){W=e.xconfigure.width;H=e.xconfigure.height;XFreePixmap(d,pix);pix=XCreatePixmap(d,win,W,H,DefaultDepth(d,scr));repaint=true;}
                if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wmClose){if(editing){editing=field=0;}else action(5);repaint=true;}
                if(e.type==ButtonPress){int x=e.xbutton.x*480/W,y=e.xbutton.y*272/H;for(auto h:hits)if(x>=h.x&&x<h.x+h.w&&y>=h.y&&y<h.y+h.h){action(h.action);break;}repaint=true;}
                if(e.type==KeyPress){char b[32];KeySym key;int n=XLookupString(&e.xkey,b,sizeof(b),&key,nullptr);
                    if(key==XK_Escape){if(editing){editing=field=0;status="Cancelled";}else action(5);}
                    else if(editing&&key==XK_Return)action(27);
                    else if(editing&&key==XK_Tab)field=field==20?23:field==23?24:20;
                    else if(editing&&field){S& t=field==20?draft.name:field==23?draft.iso:draft.floppy;if(key==XK_BackSpace){if(!t.empty())t.pop_back();}else for(int i=0;i<n;i++)if((unsigned char)b[i]>=32&&(unsigned char)b[i]<127&&t.size()<(field==20?60u:400u))t+=b[i];}
                    repaint=true;
                }
            }
            if(child>0){int rc=0;pid_t p=waitpid(child,&rc,WNOHANG);if(p==child){child=-1;status=WIFEXITED(rc)&&WEXITSTATUS(rc)==0?"Guest powered off":"QEMU: "+tail(log);if(status=="QEMU: ")status="QEMU ended unexpectedly";repaint=true;}}
            if(repaint&&running)draw();usleep(30000);
        }
    }
};
int main(int argc,char** argv){
    if(argc==2&&S(argv[1])=="--self-test"){
        VM v;v.id="123-4";v.name="Test PC";v.iso="/tmp/a b.iso";v.boot=1;
        if(!valid(v))return 2;auto a=args("/tmp/test",v);if(std::find(a.begin(),a.end(),v.iso)==a.end())return 3;
        v.iso="relative";if(valid(v))return 4;v.iso="/tmp/a,b";if(valid(v))return 5;
        puts("BrainVM configuration/argv self-test passed");return 0;
    }
    const char* h=getenv("HOME");if(!h){fprintf(stderr,"HOME is not set\n");return 1;}
    S root=S(h)+"/.brainvm";if(!safePath(root)){fprintf(stderr,"Unsupported home path\n");return 1;}
    if(mkdir(root.c_str(),0700)<0&&errno!=EEXIST){perror("mkdir");return 1;}
    int lock=open((root+"/manager.lock").c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0600);if(lock<0||flock(lock,LOCK_EX|LOCK_NB)<0){fprintf(stderr,"BrainVM is already open or storage is unavailable\n");return 1;}
    Display* d=XOpenDisplay(nullptr);if(!d){fprintf(stderr,"Start BrainVM inside X11\n");return 1;}
    try{UI ui(d,root);ui.loop();}catch(...){XCloseDisplay(d);close(lock);return 1;}XCloseDisplay(d);close(lock);return 0;
}
