/* SPDX-License-Identifier: GPL-3.0-only
 * Independent transport and overlapping pitched grains. All state is voice
 * local, so playback and sample cross-synthesis can run on either audio core.
 */
#ifndef HYBRID_VOICE_H
#define HYBRID_VOICE_H
#include "hybrid_params.h"
enum { HY_ATTACK, HY_DECAY, HY_SUSTAIN, HY_RELEASE };
typedef struct {
    uint32_t transport, speed, grain[2], rng, jitter;
    uint16_t hop, phase, cross_step, env, sustain, attack_step, decay_step, release_step;
    int32_t low;
    uint8_t stage, loop;
} hy_voice_t;
static inline uint32_t hy_step(uint32_t rate,uint32_t ratio,uint32_t fs)
{
    uint64_t s=(uint64_t)rate*ratio*2u/fs;
    return s>(1u<<24)?1u<<24:s?(uint32_t)s:1u;
}
static inline uint16_t hy_ramp(uint32_t amount,uint32_t time,uint32_t fs)
{
    uint32_t n=time*fs/100u;
    return (uint16_t)(n?(amount+n-1)/n:amount);
}
static inline void hy_begin(hy_voice_t *h,smp_voice_t *v,const hy_params_t *p,uint32_t rate,uint32_t fs,uint32_t seed,int gate)
{
    memset(h,0,sizeof *h);
    uint32_t start=v->len*p->start/100u,end=(v->len*p->end+99u)/100u;
    v->begin+=start;v->len=end-start;v->pos=0;
    h->loop=gate&&p->play>=HY_LOOP;
    /* Q19.13 independent source transport, not the pitch-scaled step. */
    h->speed=(uint32_t)((uint64_t)rate*8192u*100u/((uint64_t)fs*hy_time_percent(p->time)));
    if(!h->speed)h->speed=1;
    h->hop=(uint16_t)(p->grain*fs/2000u);if(!h->hop)h->hop=1;
    /* Very short or high-pitched crops need shorter grains. Keeping two
     * hops inside the source avoids the old long silent high-note gaps. */
    uint32_t maxhop=(v->len<<13)/v->step/2u;
    if(maxhop<h->hop)h->hop=(uint16_t)(maxhop?maxhop:1u);
    h->cross_step=(32768u+h->hop-1)/h->hop;
    h->rng=seed?seed:1;h->jitter=((v->len<<13)/400u)*p->spray;
    h->sustain=(uint16_t)(p->sustain*32768u/127u);
    h->attack_step=hy_ramp(32768,p->attack,fs);
    h->decay_step=hy_ramp(32768u-h->sustain,p->decay,fs);
    h->env=p->attack?0:p->decay?32768:h->sustain;
    h->stage=p->attack?HY_ATTACK:p->decay?HY_DECAY:HY_SUSTAIN;
}
static inline void hy_release(hy_voice_t *h,const hy_params_t *p,uint32_t fs)
{
    if(h->stage==HY_RELEASE)return;
    h->stage=HY_RELEASE;h->release_step=hy_ramp(h->env,p->release,fs);
    if(!h->release_step)h->release_step=1;
}
static inline uint32_t hy_advance(uint32_t pos,uint32_t step,uint32_t end,int loop)
{
    if(pos>=end)return end;
    if(step<end-pos)return pos+step;
    return loop?(step-(end-pos))%end:end;
}
static inline int32_t hy_read(const smp_play_bank_t *b,const smp_voice_t *v,uint32_t pos,int reverse,int loop)
{
    if(pos>=v->len<<13)return 0;
    uint32_t j=pos>>13,frac=(pos>>5)&255u,next=j+1;
    int32_t a=smp_pcm(b,v->begin+(reverse?v->len-1-j:j)),z=0;
    if(next<v->len)z=smp_pcm(b,v->begin+(reverse?v->len-1-next:next));
    else if(loop)z=smp_pcm(b,v->begin+(reverse?v->len-1:0));
    return a+(z-a)*(int32_t)frac/256;
}
static inline int32_t hy_clip16(int32_t v)
{return v<-32768?-32768:v>32767?32767:v;}
/* Source samples often have much less than full-scale amplitude. Strong
 * symmetric drive makes all four modes immediately audible without scanning
 * a large flash bank at note-on. Amount zero is mathematically transparent. */
static inline int32_t hy_drive(int32_t mod){return hy_clip16(mod*3);}
static inline int32_t hy_modulate(int32_t x,int32_t mod,unsigned mode,unsigned amount)
{
    int32_t wet=x;mod=hy_drive(mod);
    if(mode==HY_AM)wet=hy_clip16(x+x*mod/32768); /* gain-compensated AM */
    else if(mode==HY_RM)wet=x*mod/32768;
    else if(mode==HY_FOLD){
        /* Fold the sum of the driven carrier and modulator into signed PCM.
         * x*2+mod lies within +/-98304, so one reflection suffices. */
        wet=x*2+mod;
        if(wet>32767)wet=65534-wet;
        if(wet<-32768)wet=-65536-wet;
        wet=hy_clip16(wet);
    }
    return x+(wet-x)*(int32_t)amount/63;
}
/* PM displaces the sample read head; it does not advance the transport.
 * No unsigned overflow at either edge of the maximum-sized sample bank. */
static inline uint32_t hy_displace(uint32_t pos,int32_t offset,uint32_t end,int loop)
{
    if(pos>=end)pos=end-1;
    if(offset>=0){
        uint32_t d=(uint32_t)offset;
        return d<end-pos?pos+d:loop?(d-(end-pos))%end:end-1;
    }
    uint32_t d=(uint32_t)-offset;
    if(d<=pos)return pos-d;
    if(!loop)return 0;
    uint32_t r=(d-pos)%end;return r?end-r:0;
}
static inline uint32_t hy_anchor(hy_voice_t *h,uint32_t end,uint32_t step,int scatter)
{
    uint32_t a=h->transport;
    if(scatter&&h->jitter){
        h->rng^=h->rng<<13;h->rng^=h->rng>>17;h->rng^=h->rng<<5;
        uint32_t delta=(h->rng>>1)%(h->jitter+1);
        if(h->rng&1)a=delta>a?0:a-delta;
        else a=delta>=end-a?end-1:a+delta;
    }
    if(h->loop)return a;
    /* At a natural end, keep the whole two-hop grain in range. For a very
     * short crop or an extreme pitch, the grain itself wraps, while the
     * independent transport still stops at the correct end. */
    uint32_t frames=2u*h->hop;
    uint32_t span=step>end/frames?end:step*frames;
    return a>end-span?end-span:a;
}
static inline void hy_envelope(hy_voice_t *h)
{
    if(h->stage==HY_ATTACK){
        uint32_t e=h->env+h->attack_step;
        if(e>=32768){h->env=32768;h->stage=HY_DECAY;}else h->env=(uint16_t)e;
    }else if(h->stage==HY_DECAY){
        if(h->env<=h->sustain+h->decay_step){h->env=h->sustain;h->stage=HY_SUSTAIN;}
        else h->env-=h->decay_step;
    }else if(h->stage==HY_RELEASE)h->env=h->env>h->release_step?h->env-h->release_step:0;
}
static inline int hy_render_ex(const smp_play_bank_t *b,smp_voice_t *v,hy_voice_t *h,const hy_params_t *p,
                               smp_voice_t *source,int source_reverse,unsigned pm_frames,int32_t *out,unsigned n)
{
    uint32_t end=v->len<<13;
    if(!end){memset(out,0,n*sizeof *out);return 0;}
    unsigned engine=hy_engine(p);
    int reverse=p->play&1,alive=1,mod_on=source&&source->len&&p->mod_amount;
    int pm=mod_on&&p->mod_mode==HY_PM;
    unsigned direct=engine==HY_CLASSIC;
    /* Transparent 100% root playback (also avoids near-end repetition
     * where no pitch/time conversion is required). v->pos is not used
     * for STRETCH transport, so switching LFO pitch cannot jump backward. */
    if(direct&&!mod_on&&!reverse&&!h->loop&&!p->attack&&!p->decay&&p->sustain==127&&
       h->stage!=HY_RELEASE&&!p->filter)return smp_voice_render(b,v,out,n);
    uint32_t mod_end=mod_on?source->len<<13:0;
    unsigned i=0;
    for(;i<n;i++){
        if((direct?v->pos:h->transport)>=end||(h->stage==HY_RELEASE&&!h->env)){alive=0;break;}
        int32_t x,mod=0,offset=0;
        if(mod_on){
            mod=hy_read(b,source,source->pos,source_reverse,1);
            source->pos=hy_advance(source->pos,source->step,mod_end,1);
            if(pm)offset=(hy_drive(mod)*(int32_t)p->mod_amount/63)*(int32_t)pm_frames/4;
        }
        if(direct){
            uint32_t pos=pm?hy_displace(v->pos,offset,end,h->loop):v->pos;
            x=hy_read(b,v,pos,reverse,h->loop);
            v->pos=hy_advance(v->pos,v->step,end,h->loop);
        }else{
            uint32_t g=(uint32_t)h->phase*h->cross_step;if(g>32768)g=32768;
            /* Internal grain wrap cannot lengthen a one-shot: only the
             * transport controls the note's end. This avoids zeros between
             * grains even for short sounds, high notes and extreme LFO. */
            uint32_t a0=pm?hy_displace(h->grain[0],offset,end,1):h->grain[0];
            uint32_t a1=pm?hy_displace(h->grain[1],offset,end,1):h->grain[1];
            int32_t a=hy_read(b,v,a0,reverse,1),z=hy_read(b,v,a1,reverse,1);
            x=(a*(int32_t)(32768-g)+z*(int32_t)g)>>15;
            /* For transparent unshifted/unstretched playback, use the
             * actual transport, even as grains stay advanced for LFO. */
            if(engine==HY_STRETCH&&v->step==h->speed){
                uint32_t pos=pm?hy_displace(h->transport,offset,end,h->loop):h->transport;
                x=hy_read(b,v,pos,reverse,h->loop);
            }
            h->grain[0]=hy_advance(h->grain[0],v->step,end,1);
            h->grain[1]=hy_advance(h->grain[1],v->step,end,1);
            h->transport=hy_advance(h->transport,h->speed,end,h->loop);
            if(++h->phase>=h->hop){h->phase=0;h->grain[0]=h->grain[1];
                h->grain[1]=h->transport<end?hy_anchor(h,end,v->step,engine==HY_GRAIN):0;}
        }
        if(mod_on&&!pm)x=hy_modulate(hy_clip16(x),mod,p->mod_mode,p->mod_amount);
        hy_envelope(h);
        if(p->filter){
            int32_t c=p->cutoff+(int32_t)h->env*p->filter_env/32768;
            if(c<0)c=0;
            if(c>127)c=127;
            int32_t alpha=64+c*c*2;
            h->low+=(x-h->low)*alpha/32768;
            x=p->filter==HY_LP?h->low:x-h->low;
        }
        out[i]=x*(int32_t)h->env/32768;
    }
    for(;i<n;i++)out[i]=0;
    return alive&&(direct?v->pos:h->transport)<end&&!(h->stage==HY_RELEASE&&!h->env);
}
static inline int hy_render(const smp_play_bank_t *b,smp_voice_t *v,hy_voice_t *h,const hy_params_t *p,int32_t *out,unsigned n)
{return hy_render_ex(b,v,h,p,0,0,0,out,n);}
#endif
