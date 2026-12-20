/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define SMP_COMPACT_DRUMS 1
#define MASHINA_HYBRID 1
#include "drum_smp_play.h"
#include "hybrid_voice.h"
#define RATE 11025u
#define LEN 11025u
static uint8_t pcm[SMP_BANK_BYTES];
static smp_play_bank_t bank;
static void start(smp_voice_t *v,hy_voice_t *h,hy_params_t *p,uint32_t ratio,int gate){
    assert(smp_voice_start(&bank,v,0,ratio,RATE));
    hy_begin(h,v,p,RATE,RATE,42,gate);
}
static unsigned duration(hy_params_t p,uint32_t ratio){
    smp_voice_t v;hy_voice_t h;start(&v,&h,&p,ratio,0);
    int32_t y;unsigned n=0;
    do{++n;assert(n<=LEN*4+2);}while(hy_render(&bank,&v,&h,&p,&y,1));
    return n;
}
int main(void){
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)bank.sector[i]=pcm+i*SMP_SECTOR;
    bank.slot[0]=(smp_slot_t){.offset=SMP_HEADER,.len=LEN,.rate=RATE};
    for(unsigned i=0;i<LEN;i++)pcm[SMP_HEADER+i]=(uint8_t)(i%127-63);
    hy_params_t p=hy_defaults();assert(hy_valid(&p));
    assert(duration(p,4096)==LEN);
    assert(duration(p,8192)==(LEN+1)/2);
    smp_voice_t v,w;hy_voice_t h;int32_t a[128],b[128];
    start(&v,&h,&p,4096,1);w=v;
    assert(hy_render(&bank,&v,&h,&p,a,128));assert(smp_voice_render(&bank,&w,b,128));assert(!memcmp(a,b,sizeof a));
    p.play=HY_REVERSE;p.start=10;p.end=80;start(&v,&h,&p,4096,1);
    assert(hy_render(&bank,&v,&h,&p,a,128));
    assert(a[0]==smp_pcm(&bank,v.begin+v.len-1));assert(a[1]==smp_pcm(&bank,v.begin+v.len-2));
    p=hy_defaults();p.engine=HY_STRETCH;
    assert(duration(p,2048)==LEN);assert(duration(p,4096)==LEN);assert(duration(p,8192)==LEN);
    p.time=200;assert(duration(p,8192)==LEN*2);
    p.time=50;assert(duration(p,2048)==(LEN+1)/2);
    p.time=hy_time_code(400);assert(hy_time_percent(p.time)==400);assert(duration(p,8192)==LEN*4);
    p.engine=HY_CLASSIC;assert(duration(p,8192)==LEN*4); /* legacy classic + edited time */
    p.engine=HY_STRETCH;
    p.time=100;p.engine=HY_GRAIN;p.spray=90;p.grain=20;
    assert(duration(p,8192)==LEN);
    p.play=HY_LOOP;p.attack=5;p.decay=10;p.sustain=60;p.release=20;p.filter=HY_LP;p.cutoff=35;
    start(&v,&h,&p,8192,1);
    assert(h.env==0);assert(hy_render(&bank,&v,&h,&p,a,128));assert(h.env>0&&h.env<32768);
    for(unsigned i=0;i<120;i++)assert(hy_render(&bank,&v,&h,&p,a,128));
    assert(h.stage==HY_SUSTAIN&&h.env==h.sustain);
    hy_release(&h,&p,RATE);
    unsigned elapsed=0;while(hy_render(&bank,&v,&h,&p,a,1))assert(++elapsed<RATE);
    assert(elapsed>RATE/10&&elapsed<=RATE/5);
    p=hy_defaults();p.play=HY_REV_LOOP;bank.slot[0].len=1;
    start(&v,&h,&p,UINT32_MAX,1);
    for(unsigned i=0;i<100;i++)assert(hy_render(&bank,&v,&h,&p,a,128));
    assert(v.pos<8192);
    start(&v,&h,&p,4096,0);assert(!hy_render(&bank,&v,&h,&p,a,128));
    bank.slot[0].len=LEN;
    /* Periodic test tone: count upward zero crossings in the steady
     * portion. Independent duration must preserve the requested octave
     * relationship, not just the voice's active flag. */
    bank.slot[0].len=LEN;
    for(unsigned i=0;i<LEN;i++){int q=i%64;pcm[SMP_HEADER+i]=(uint8_t)(q<32?q*4-62:190-q*4);}
    p=hy_defaults();p.engine=HY_STRETCH;p.time=200;p.grain=40;
    unsigned crossings[3]={0,0,0};
    for(unsigned k=0;k<3;k++){
        start(&v,&h,&p,2048u<<k,0);
        int32_t prev=0,y=0;
        for(unsigned i=0;i<LEN;i++){
            assert(hy_render(&bank,&v,&h,&p,&y,1));
            if(i>RATE/10&&prev<0&&y>=0)crossings[k]++;
            prev=y;
        }
    }
    printf("Stretch zero crossings at octave down/root/up: %u/%u/%u\n",crossings[0],crossings[1],crossings[2]);
    assert(crossings[0]>60&&crossings[0]<100);
    assert(crossings[1]>125&&crossings[1]<190);
    assert(crossings[2]>270&&crossings[2]<350);
    memset(pcm+SMP_HEADER,60,LEN);
    p=hy_defaults();p.engine=HY_STRETCH;p.start=30;p.end=32;p.time=hy_time_code(400);p.grain=100;
    start(&v,&h,&p,65536,0);
    unsigned expected=(v.len<<13)/h.speed,frames=0;
    int32_t y;
    do{int active=hy_render(&bank,&v,&h,&p,&y,1);assert(y>10000);++frames;
        if(!active)break;
        assert(frames<LEN*4);
    }while(1);
    assert(frames==expected);
    assert(hy_modulate(20000,-32768,1,63)==-20000);
    assert(hy_modulate(20000,-32768,0,63)==0);
    assert(hy_modulate(20000,-32768,1,0)==20000);
    assert(hy_modulate(18000,15000,HY_FOLD,63)!=18000);
    assert(hy_displace(10,-20,100,1)==90);
    assert(hy_displace(90,20,100,1)==10);
    assert(hy_displace(10,-20,100,0)==0);
    assert(hy_displace(90,20,100,0)==99);
    puts("PASS: classic parity, reverse/crop, 25–400% independent pitch/time, sustained high-note grain energy, granular transport, ADSR, filter, gated loops and phase displacement bounds");
}
