/* Host renderer bounds and deterministic output tests. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "brainshow.h"
int main(void){
    enum {W=800,H=480,S=808,G=64};
    bs_pixel *buf=malloc((S*H+2*G)*sizeof(*buf));
    if(!buf)return 1;
    struct bs_canvas c={buf+G,W,H,S};
    unsigned t; int i,y;uint32_t sum=0,prior=0;
    for(i=0;i<S*H+2*G;i++)buf[i]=0x1234;
    for(t=0;t<BS_DURATION;t+=50){
        uint32_t hash=2166136261u;
        bs_render(&c,t);
        for(y=0;y<H;y++){
            for(i=0;i<W;i++){bs_pixel p=c.pixels[y*S+i];if(p!=0&&p!=0xffff)return 2;hash=(hash^p)*16777619u;}
            for(i=W;i<S;i++)if(c.pixels[y*S+i]!=0x1234)return 3;
        }
        for(i=0;i<G;i++)if(buf[i]!=0x1234||buf[G+S*H+i]!=0x1234)return 4;
        if(t==8000||t==16000||t==24000)if(hash==prior)return 5;
        prior=hash;sum^=hash;
    }
    printf("640 frames checked, framebuffer guard regions intact; checksum %08x\n",sum);
    free(buf);return 0;
}
