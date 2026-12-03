/* SPDX-License-Identifier: GPL-2.0+ */
/* BrainShow: original monochrome, integer-only procedural renderer.
 * No assets, audio, framebuffer addresses or OS APIs in this renderer.
 */
#ifndef BRAINSHOW_H
#define BRAINSHOW_H
typedef unsigned short bs_pixel;
struct bs_canvas { bs_pixel *pixels; int w,h,stride; };
static int bs_min(int a,int b){return a<b?a:b;}
static int bs_max(int a,int b){return a>b?a:b;}
static int bs_abs(int a){return a<0?-a:a;}
/* Logical 400x240; exact integer 2x scale on the PW-SH2. */
static void bs_span(struct bs_canvas *c,int y,int x0,int x1,bs_pixel col)
{
    int xx,yy,xa,xb,ya,yb;
    if(y<0||y>=240||x1<=0||x0>=400||x0>=x1)return;
    xa=bs_max(0,x0)*c->w/400;xb=bs_min(400,x1)*c->w/400;
    ya=y*c->h/240;yb=(y+1)*c->h/240;
    for(yy=ya;yy<yb;yy++){
        bs_pixel *p=c->pixels+yy*c->stride;
        for(xx=xa;xx<xb;xx++)p[xx]=col;
    }
}
static void bs_rect(struct bs_canvas *c,int x,int y,int w,int h,bs_pixel col)
{
    int yy;for(yy=bs_max(y,0);yy<bs_min(y+h,240);yy++)bs_span(c,yy,x,x+w,col);
}
static void bs_clear(struct bs_canvas *c,bs_pixel col)
{
    int x,y;for(y=0;y<c->h;y++){bs_pixel *p=c->pixels+y*c->stride;for(x=0;x<c->w;x++)p[x]=col;}
}
static void bs_disc(struct bs_canvas *c,int x,int y,int r,bs_pixel col)
{
    int dy,dx=r;if(r<=0)return;
    for(dy=0;dy<=r;dy++){while(dx>0&&dx*dx+dy*dy>r*r)dx--;
        bs_span(c,y+dy,x-dx,x+dx+1,col);
        if(dy)bs_span(c,y-dy,x-dx,x+dx+1,col);
    }
}
static void bs_diamond(struct bs_canvas *c,int x,int y,int r,bs_pixel col)
{
    int dy;for(dy=-r;dy<=r;dy++){int d=r-bs_abs(dy);bs_span(c,y+dy,x-d,x+d+1,col);}
}
/* Triangle-wave motion, not audio playback. */
static int bs_tri(unsigned t,unsigned period,int amp)
{
    unsigned half=period/2,u=t%period;
    if(u>half)u=period-u;
    return (int)(u*(unsigned)(2*amp)/half)-amp;
}
/* 32 seconds, 120 BPM visual grid, four original scenes, 20 FPS target. */
#define BS_DURATION 32000u
static void bs_render(struct bs_canvas *c,unsigned ms)
{
    unsigned t=ms%BS_DURATION,local=t%8000u,beat=local%500u;
    int scene=t/8000u,i,x,y,r,accent=(500-(int)beat)*12/500;
    bs_pixel bg=scene==2?0xffff:0,fg=scene==2?0:0xffff;
    bs_clear(c,bg);
    switch(scene){
    case 0: /* concentric pulse and orbit */
        /* Draw outer-to-inner rings correctly with independent outlines. */
        for(i=3;i>=0;i--){
            r=12+((int)(local/30)+i*33)%132;
            if(r>8){ /* outline spans only: do not erase other rings */
                int dy,dx=r,ix=r-4;
                for(dy=0;dy<=r;dy++){
                    while(dx>0&&dx*dx+dy*dy>r*r)dx--;
                    while(ix>0&&ix*ix+dy*dy>(r-4)*(r-4))ix--;
                    if(dy>r-4){bs_span(c,120+dy,200-dx,201+dx,fg);if(dy)bs_span(c,120-dy,200-dx,201+dx,fg);}
                    else {bs_span(c,120+dy,200-dx,200-ix,fg);bs_span(c,120+dy,201+ix,201+dx,fg);if(dy){bs_span(c,120-dy,200-dx,200-ix,fg);bs_span(c,120-dy,201+ix,201+dx,fg);}}
                }
            }
        }
        bs_disc(c,200,120,7+accent,fg);
        x=200+bs_tri(local,4000,112);y=120+bs_tri(local+1000,4000,80);bs_diamond(c,x,y,13,fg);
        break;
    case 1: /* moving geometric skyline */
        for(i=0;i<13;i++){
            x=i*34-(int)(local/35)%34;
            y=54+bs_tri(local+(unsigned)i*170,2000,30);
            r=26+(i*37)%92;
            bs_rect(c,x,240-r-y/3,27,r+y/3,fg);
            bs_rect(c,x+6,240-r-y/3+8,5,8,bg);
            bs_rect(c,x+16,240-r-y/3+8,5,8,bg);
        }
        bs_disc(c,200+bs_tri(local,8000,140),60,23+accent,fg);
        break;
    case 2: /* negative-space moving diamonds */
        for(i=0;i<9;i++){
            x=i*50-25+bs_tri(local,4000,25);
            y=120+bs_tri(local+(unsigned)i*250,2000,55);
            bs_diamond(c,x,y,26+accent,fg);
            bs_diamond(c,x,y,12,bg);
        }
        bs_rect(c,0,16,400,3,fg);bs_rect(c,0,221,400,3,fg);
        break;
    default: /* a small original robot surrounded by particles */
        x=200+bs_tri(local,4000,65);y=107+bs_tri(local,1000,10);
        bs_rect(c,x-51,y-32,102,65,fg);
        bs_rect(c,x-45,y-26,90,53,bg);
        bs_rect(c,x-29,y-10,17,14+accent/4,fg);
        bs_rect(c,x+12,y-10,17,14+accent/4,fg);
        bs_rect(c,x-12,y-45,24,13,fg);
        bs_rect(c,x-32,y+39,64,35,fg);
        bs_rect(c,x-48,y+43,12,23,fg);bs_rect(c,x+36,y+43,12,23,fg);
        bs_rect(c,x-25,y+77,15,12,fg);bs_rect(c,x+10,y+77,15,12,fg);
        for(i=0;i<12;i++){
            int px=(i*79+(int)(local/16))%400,py=18+(i*31)%47;
            bs_diamond(c,px,py,2+(i+accent)%5,fg);
        }
        break;
    }
    /* Thin progress marker shows actual timeline; no rapid full-screen flashes. */
    bs_rect(c,0,237,(int)(t*400u/BS_DURATION),3,fg);
}
#endif
