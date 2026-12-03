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

#include <fs.h>
#include <command.h>
#include <malloc.h>
#define BV_PATH "BBV.BIN"
#define BV_CHUNK 65536u
static unsigned char bv_cache[BV_CHUNK] __attribute__((aligned(64)));
static unsigned char bv_shapes[30720];
static unsigned bv_pos,bv_size,bv_base,bv_valid;
static int bv_take(void *out,unsigned n){
 unsigned char *dst=out;
 if(n>bv_size-bv_pos)return -1;
 while(n){
  if(bv_pos<bv_base||bv_pos-bv_base>=bv_valid){
   loff_t got=0;unsigned want;
   bv_base=bv_pos&~(BV_CHUNK-1);want=bv_size-bv_base;if(want>BV_CHUNK)want=BV_CHUNK;
   if(fs_set_blk_dev("mmc","1:1",FS_TYPE_FAT)||fs_read(BV_PATH,(ulong)bv_cache,bv_base,want,&got)||got!=want)return -1;
   bv_valid=want;
  }
  unsigned at=bv_pos-bv_base,k=bv_valid-at;if(k>n)k=n;
  memcpy(dst,bv_cache+at,k);dst+=k;bv_pos+=k;n-=k;
 }
 return 0;
}
static unsigned bv_u16(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static unsigned bv_u32(const unsigned char *p){return bv_u16(p)|(bv_u16(p+2)<<16);}
static int bv_play(u16 *fb){
 unsigned char h[16],fh[4];loff_t size=0;
 if(run_command("mmc dev 1",0)||fs_set_blk_dev("mmc","1:1",FS_TYPE_FAT)||fs_size(BV_PATH,&size))return 0;
 if(size<16||size>64*1024*1024){puts("Invalid BBV file size\n");return -1;}
 bv_size=(unsigned)size;bv_pos=bv_base=bv_valid=0;
 if(bv_take(h,16)||memcmp(h,"BBV1",4)||bv_u16(h+4)!=160||bv_u16(h+6)!=96||bv_u16(h+8)<5||bv_u16(h+8)>20||bv_u16(h+10)!=0){puts("Invalid BBV header\n");return -1;}
 unsigned fps=bv_u16(h+8),frames=bv_u32(h+12);
 if(!frames||frames>12000){puts("Invalid frame count\n");return -1;}
 ulong start=get_timer(0);
 for(unsigned frame=0;frame<frames;frame++){
  if(bv_take(fh,4))return -1;
  unsigned n=bv_u16(fh+2);
  if(fh[0]>1||fh[1]||n>7680||bv_take(bv_shapes,n*4))return -1;
  for(unsigned i=0;i<n;i++){
   unsigned char *r=bv_shapes+i*4;
   if(!r[2]||!r[3]||(unsigned)r[0]+r[2]>160||(unsigned)r[1]+r[3]>96)return -1;
  }
  unsigned target=frame*1000/fps;
  while(get_timer(start)<target)mdelay(1);
  if(get_timer(start)>target+1000/fps&&frame+1<frames)continue;
  if(reg(0x40)!=(ulong)fb||reg(0x50)!=(ulong)fb)return -1;
  pixels=fb;rect(0,0,W,H,fh[0]?0xffff:0);
  for(unsigned i=0;i<n;i++){
   unsigned char *r=bv_shapes+i*4;
   rect(r[0]*5,r[1]*5,r[2]*5,r[3]*5,fh[0]?0:0xffff);
  }
  flush_dcache_range((ulong)fb,(ulong)fb+W*H*2);
 }
 return 1;
}

void brainbeat_demo(void){
 u32 ctrl=reg(0),sz=reg(0x30),fb=reg(0x40),next=reg(0x50);
 if((ctrl&((3u<<30)|(3u<<8)))||!(ctrl&(1u<<5))||sz!=((H<<16)|W)||fb!=next||fb<0x44000000u||fb>0x48000000u-W*H*2||(fb&31)){puts("BrainBeat: incompatible framebuffer\n");return;}
 int playback=bv_play((u16 *)(ulong)fb);
 if(playback){if(playback<0)puts("Invalid or incomplete BBV stream\n");return;}
 puts("No BBV.BIN found; playing original demo\n");
 ulong start=get_timer(0);unsigned last=~0u;
 while(get_timer(start)<24000){
 unsigned frame=get_timer(start)/FRAME;
 if(frame!=last){if(reg(0x40)!=fb||reg(0x50)!=fb)return;render((u16 *)(ulong)fb,frame*FRAME);flush_dcache_range(fb,fb+W*H*2);last=frame;}
 else mdelay(1);
 }
 rect(0,0,W,H,0);flush_dcache_range(fb,fb+W*H*2);
}
