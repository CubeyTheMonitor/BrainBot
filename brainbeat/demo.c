/* BrainBeat: original procedural monochrome graphics. GPL-2.0+ */
#include <common.h>
#include <cpu_func.h>
#include <asm/cache.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <time.h>
#define W 800
#define H 480
#define BEAT 500u
#define FRAME 50u
static u16 *pixels;
static int ab(int x){return x<0?-x:x;}
static int tri(unsigned p){p&=255;return p<128?(int)p*2-127:383-(int)p*2;}
static void span(int y,int a,int b,u16 c){if(y<0||y>=H||a>=W||b<0||a>b)return;if(a<0)a=0;if(b>=W)b=W-1;u16 *p=pixels+y*W+a;while(a<=b){*p++=c;a++;}}
static void rect(int x,int y,int w,int h,u16 c){if(y<0){h+=y;y=0;}if(y+h>H)h=H-y;for(int j=0;j<h;j++)span(y+j,x,x+w-1,c);}
static void circle(int x,int y,int r,u16 c){int a=r;for(int b=0;b<=r;b++){while(a>0&&a*a+b*b>r*r+b)--a;span(y+b,x-a,x+a,c);if(b)span(y-b,x-a,x+a,c);}}
static void diamond(int x,int y,int r,u16 c){for(int j=-r;j<=r;j++){int a=r-ab(j);span(y+j,x-a,x+a,c);}}
static const s8 sin64[64]={0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,126,127,126,125,122,117,112,106,98,90,81,71,60,49,37,25,12,0,-12,-25,-37,-49,-60,-71,-81,-90,-98,-106,-112,-117,-122,-125,-126,-127,-126,-125,-122,-117,-112,-106,-98,-90,-81,-71,-60,-49,-37,-25,-12};
static int sn(unsigned x){return sin64[x&63];}
static void line(int x,int y,int xx,int yy,int thick,u16 c){int dx=ab(xx-x),dy=-ab(yy-y),sx=x<xx?1:-1,sy=y<yy?1:-1,e=dx+dy;for(;;){rect(x-thick/2,y-thick/2,thick,thick,c);if(x==xx&&y==yy)break;int e2=e*2;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}}
static void render(u16 *fb,unsigned ms){pixels=fb;unsigned beat=ms/BEAT,phase=(ms%BEAT)/4,t=ms/FRAME,scene=beat/8;u16 fg=0xffff,bg=0;int swell=phase<32?(int)phase:(124-(int)phase)/3;if(swell<0)swell=0;
 rect(0,0,W,H,bg);
 switch(scene){
 case 0:
 for(int i=0;i<48;i++)circle((i*173+31)%W,(i*97+57)%H,1+i%3,fg);
 circle(400,240,100+swell,fg);circle(445+tri(t*2)/3,205,86+swell/2,bg);
 for(unsigned i=0;i<3;i++){unsigned a=t+i*21;circle(400+sn(a+16)*2,240+sn(a)*3/2,9+i*4,fg);}break;
 case 1:{
 int x=400+tri(t*3),y=195+tri(t*5)/12,a=tri(t*8)/2;
 rect(0,395,W,4,fg);rect(x-54,y-60,108,76,fg);rect(x-44,y-50,88,56,bg);
 circle(x-22,y-24,9,fg);circle(x+22,y-24,9,fg);rect(x-9,y+16,18,14,fg);
 rect(x-45,y+30,90,98,fg);diamond(x,y+76,20+swell/3,bg);
 line(x-44,y+47,x-110,y+30+a,17,fg);line(x+44,y+47,x+110,y+30-a,17,fg);
 line(x-23,y+125,x-55-a/3,394,23,fg);line(x+23,y+125,x+55+a/3,394,23,fg);
 line(x,y-60,x,y-82,5,fg);circle(x,y-85,8,fg);}break;
 case 2:
 for(int j=0;j<6;j++)for(int i=0;i<10;i++){int r=12+(tri(t*7+i*15+j*27)+127)/9+swell/4;diamond(40+i*80,40+j*80,r,fg);diamond(40+i*80,40+j*80,r/3,bg);}break;
 case 3:
 for(unsigned i=0;i<8;i++){unsigned a=t/2+i*8;int x=400+sn(a+16)*(105+swell)/127,y=240+sn(a)*(105+swell)/127;circle(x,y,57,fg);circle(x,y,30,bg);}circle(400,240,44+swell/2,fg);circle(400,240,19,bg);break;
 case 4:
 for(unsigned i=0;i<100;i++){int x=(int)((i*109+t*(2+i%5))%850)-25,y=(int)((i*71+t*(1+i%3))%530)-25;diamond(x,y,4+i%13,fg);}circle(400,240,80+swell,fg);circle(400,240,65+swell,bg);break;
 default:
 for(int i=5;i>=0;i--){int r=25+i*36+swell/2;circle(400,240,r,fg);circle(400,240,r-7,bg);}diamond(400,240,18+swell/3,fg);break;}
 for(unsigned i=0;i<8;i++)rect(344+i*15,457,10,(i==(beat&7))?13:4,fg);
}
#define LCD 0x80030000u
static u32 reg(unsigned off){return readl((void *)(LCD+off));}
void brainbeat_demo(void){
 u32 ctrl=reg(0),sz=reg(0x30),fb=reg(0x40),next=reg(0x50);
 if((ctrl&((3u<<30)|(3u<<8)))||!(ctrl&(1u<<5))||sz!=((H<<16)|W)||fb!=next||fb<0x44000000u||fb>0x48000000u-W*H*2||(fb&31)){puts("BrainBeat: incompatible framebuffer\n");return;}
 ulong start=get_timer(0);unsigned last=~0u;
 while(get_timer(start)<24000){
 unsigned frame=get_timer(start)/FRAME;
 if(frame!=last){if(reg(0x40)!=fb||reg(0x50)!=fb)return;render((u16 *)(ulong)fb,frame*FRAME);flush_dcache_range(fb,fb+W*H*2);last=frame;}
 else mdelay(1);
 }
 rect(0,0,W,H,0);flush_dcache_range(fb,fb+W*H*2);
}
