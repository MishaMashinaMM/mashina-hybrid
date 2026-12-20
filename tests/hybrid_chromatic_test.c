/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the actual firmware sample renderer, not a parallel mock.
 * Host assertions establish routing/pitch correctness, not FM1 timing. */
#include <assert.h>
#include <stdint.h>
#define FELUCCA_UNIFIED_DRUMS 1
#define FELUCCA_NO_SEQUENCER 1
#define UD_CLASSIC 1
#define MASHINA_HYBRID 1
#define MASHINA_HOST_TEST 1
static void ud_cm_receive(uint32_t ch,uint32_t cc,uint32_t v){(void)ch;(void)cc;(void)v;}
#define main hostsim_main
#include "hostsim.c"
#undef main

static uint8_t pcm[SMP_BANK_BYTES],header[SMP_HEADER];
static const uint8_t *sectors[SMP_BANK_SECTORS];
static int32_t left[CTL],right[CTL];
static void bind_samples(void){
    const unsigned len=8192u;
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)sectors[i]=pcm+i*SMP_SECTOR;
    memcpy(header,SMP_MAGIC,4);smp_put32(header+4,SMP_VERSION);
    smp_put32(header+12,len*SMP_SLOTS);
    for(unsigned i=0;i<SMP_SLOTS;i++){
        uint8_t *p=header+SMP_DESC+i*SMP_DESC_BYTES;
        smp_put32(p,i*len);smp_put32(p+4,len);smp_put32(p+8,22050u);
        snprintf((char*)p+12,16,"SAMPLE %u",i+1);
        for(unsigned k=0;k<len;k++)pcm[SMP_HEADER+i*len+k]=(uint8_t)((k*7u+i*3u)%111u-55u);
    }
    assert(smp_metadata_valid(header));smp_play_bind(&ud_smp_bank,header,sectors);
}
static ud_voice_t *find(unsigned track,unsigned note,unsigned source){
    for(unsigned i=0;i<UD_VOICES;i++){
        ud_voice_t *v=&ud_device.voice[i];
        if(v->active&&v->pad==track&&v->note==note&&v->source==source)return v;
    }
    return 0;
}
/* Drive actual 60-voice data paths and both core masks with layered
 * chromatic notes. This is correctness testing, not FM1 timing. */
static ud_machine_t single, split;
static int32_t whole[5][CTL], c0[5][CTL], c1[5][CTL];
static void polyphony(void){
    for(unsigned fx=0;fx<3;fx++){
        ud_init(&ud_device);ud_enable_tracks(&ud_device);
        for(unsigned t=0;t<HYBRID_TRACKS;t++){
            ud_pad_t *p=&ud_device.kit[0].pad[t];
            p->channel=1;p->layer[0].kind=t;p->layer[0].level=35;
            if(fx)p->layer[0].fx[3]=25;
            if(fx==2)p->layer[0].fx[0]=20,p->layer[0].fx[1]=30,p->layer[0].fx[2]=40;
        }
        ud_weighted_budget(&ud_device,UD_VOICES,UD_VOICES,0);
        for(unsigned n=48;n<58;n++)ud_hit_from(&ud_device,n,100,1,0);
        unsigned expected=UD_VOICES*UD_COST_REF/(UD_COST_REF+fx);
        assert(ud_busy(&ud_device)==expected);
        assert(ud_work(&ud_device)<=UD_VOICES*UD_COST_REF);
        single=ud_device;split=ud_device;
        ud_voice_mask_t mask=ud_split_mask(&split,0);
        assert(mask&&mask!=UD_ALL_MASK);
        assert(ud_render_fx(&single,whole[0],whole[1],whole[2],whole[3],whole[4])==expected);
        unsigned a=ud_render_range(&split,c0[0],c0[1],c0[2],c0[3],c0[4],UD_ALL_MASK&~mask);
        unsigned b=ud_render_range(&split,c1[0],c1[1],c1[2],c1[3],c1[4],mask);
        assert(a&&b&&a+b==expected);
        for(unsigned i=0;i<5;i++)for(unsigned k=0;k<CTL;k++)assert(whole[i][k]==c0[i][k]+c1[i][k]);
        ud_weighted_budget(&ud_device,12u,UD_VOICES,1);
        assert(ud_work(&ud_device)<=12u*UD_COST_REF);
        printf("HYBRID host DSP: fx=%u active=%u weighted budget reduced to 12 reference voices\n",fx,expected);
    }
}
static void local_keyboard_modes(void){
    ud_init(&ud_device);ud_enable_tracks(&ud_device);
    ud_weighted_budget(&ud_device,UD_VOICES,UD_VOICES,0);
    ud_device.hybrid_selected=2;
    assert(ud_device.hybrid_keys==HY_KEYS_SELECTED);
    assert(ud_hybrid_local_mask(&ud_device)==4u);
    assert(ud_hit_pad(&ud_device,26,100)==1);
    assert(find(2,74,HYBRID_LOCAL_SOURCE)->channel==26u);
    assert(!ud_hybrid_hit(&ud_device,0,74,100,1,26));
    ud_panic(&ud_device);
    ud_device.hybrid_keys=HY_KEYS_ALL;
    assert(ud_hybrid_local_mask(&ud_device)==63u);
    assert(ud_hit_pad(&ud_device,0,100)==6);
    assert(ud_hit_pad(&ud_device,3,100)==6);
    assert(ud_hit_from(&ud_device,48,100,1,0)==1);
    assert(ud_render(&ud_device,left,right)==13);
    /* Changing selection, mode, RX and octave must not orphan held notes. */
    ud_device.hybrid_selected=5;ud_device.hybrid_keys=HY_KEYS_SELECTED;ud_device.hybrid_octave=1;
    ud_device.kit[0].pad[0].channel=16;
    ud_device.kit[0].pad[1].enabled=0;
    ud_hybrid_release(&ud_device,48,HYBRID_LOCAL_SOURCE,0);
    for(unsigned t=0;t<6;t++){
        assert(find(t,48,HYBRID_LOCAL_SOURCE)->fade==UD_FADE_BLOCKS);
        assert(!find(t,51,HYBRID_LOCAL_SOURCE)->fade);
    }
    assert(!find(0,48,1)->fade);
    for(unsigned i=0;i<UD_FADE_BLOCKS;i++)ud_render(&ud_device,left,right);
    assert(ud_busy(&ud_device)==7);
    ud_hybrid_release(&ud_device,51,HYBRID_LOCAL_SOURCE,3);
    for(unsigned i=0;i<UD_FADE_BLOCKS;i++)ud_render(&ud_device,left,right);
    assert(ud_busy(&ud_device)==1);
    ud_panic(&ud_device);
    ud_device.hybrid_keys=HY_KEYS_LINKED;
    ud_device.hybrid_octave=0;
    ud_device.kit[0].pad[0].channel=6;
    ud_device.kit[0].pad[1].channel=6; /* disabled */
    ud_device.kit[0].pad[2].channel=6;
    ud_device.kit[0].pad[3].channel=0; /* ANY: no implicit link */
    ud_device.kit[0].pad[4].channel=6;
    ud_device.kit[0].pad[4].layer[0].enabled=0;
    ud_device.kit[0].pad[5].retrigger=0; /* one shot */
    assert(ud_hybrid_local_mask(&ud_device)==37u);
    assert(ud_hit_pad(&ud_device,17,100)==3);
    assert(ud_render(&ud_device,left,right)==3);
    ud_hybrid_release(&ud_device,65,HYBRID_LOCAL_SOURCE,17);
    assert(find(0,65,HYBRID_LOCAL_SOURCE)->fade);
    assert(find(2,65,HYBRID_LOCAL_SOURCE)->fade);
    assert(!find(5,65,HYBRID_LOCAL_SOURCE)->fade);
    ud_panic(&ud_device);
    ud_device.hybrid_selected=3;
    assert(ud_hybrid_local_mask(&ud_device)==8u);
    ud_device.hybrid_keys=HY_KEYS_ALL;
    assert(ud_hybrid_local_mask(&ud_device)==45u);
    assert(ud_hit_from(&ud_device,48,100,1,5)==4); /* external ANY + linked CH6 */
    ud_panic(&ud_device);
    puts("PASS: SELECTED/ALL/LINKED, disabled tracks, local chord releases after edits, one-shot and independent MIDI RX");
}
/* Compare actual post-gain rendered audio, not just the parameter bytes.
 * The modulator is on another channel and is never separately triggered. */
static void cross_synthesis(void){
    enum { BLOCKS=24 };
    static int32_t dry[BLOCKS][CTL];
    for(unsigned pass=0;pass<6;pass++){
        ud_init(&ud_device);ud_enable_tracks(&ud_device);
        assert(!ud_set_track(&ud_device,0,0,0,20,350));
        assert(ud_get_track(&ud_device,0,0,0,16)==HY_STRETCH);
        assert(ud_get_track(&ud_device,0,0,0,20)==350);
        assert(!ud_set_track(&ud_device,0,0,0,16,HY_CLASSIC));
        assert(ud_get_track(&ud_device,0,0,0,20)==100);
        if(pass){
            assert(!ud_set_track(&ud_device,0,0,0,31,2));
            assert(ud_get_track(&ud_device,0,0,0,33)==63);
            assert(!ud_set_track(&ud_device,0,0,0,32,pass==5?HY_RM:pass-1));
            assert(!ud_set_track(&ud_device,0,0,0,34,7));
            if(pass==5)assert(!ud_set_track(&ud_device,0,0,0,33,0));
        }
        assert(ud_hit_from(&ud_device,48,100,1,0)==1);
        ud_voice_t *v=find(0,48,1);assert(v);
        if(pass&&pass!=5)assert(v->mod_sample.len&&v->mod_sample.step>v->state.smp.step);
        uint64_t diff=0,energy=0,wet=0;
        for(unsigned b=0;b<BLOCKS;b++){
            assert(ud_render(&ud_device,left,right)==1);
            for(unsigned i=0;i<CTL;i++){
                if(!pass)dry[b][i]=left[i];
                int64_t a=dry[b][i],x=left[i],d=x-a;
                diff+=d<0?-d:d;energy+=a<0?-a:a;wet+=x<0?-x:x;
            }
        }
        assert(energy&&wet);
        if(pass==5)assert(!diff);
        else if(pass){printf("HYBRID cross mode %u: dry difference %llu%%\n",pass-1,(unsigned long long)(100*diff/energy));assert(diff>energy/5);}
    }
    /* v0.2's original 16-byte extension must still decode and encode exactly. */
    const uint8_t prior[16]={0x96,12,86,180,35,80,8,12,99,17,166,71,31,50,16,55};
    ud_layer_t layer;ud_layer_init(&layer,UD_SMP_MODEL,0);
    assert(hy_unpack(&layer,prior));assert(layer.hy.mod_tune==0&&layer.hy.mod_mode==1);
    uint8_t encoded[16];hy_pack(&layer,encoded);assert(!memcmp(prior,encoded,16));
    puts("PASS: audible AM/RM/PM/FOLD, source interval, depth bypass, time auto-switch, v0.2 wire compatibility");
}
int main(void){
    bind_samples();ud_init(&ud_device);ud_enable_tracks(&ud_device);
    assert(HYBRID_TRACKS==6u);
    for(unsigned i=0;i<HYBRID_TRACKS;i++){
        ud_pad_t *p=&ud_device.kit[0].pad[i];
        assert(p->enabled&&p->note==48&&p->channel==i+1&&p->layer[0].kind==i);
        assert(ud_hit_from(&ud_device,48,100,1,i)==1u);
        assert(find(i,48,1));
    }
    for(unsigned i=6;i<16;i++)assert(!ud_device.kit[0].pad[i].enabled);
    for(unsigned i=0;i<16;i++)assert(!ud_device.kit[1].pad[i].enabled);
    assert(ud_hit_from(&ud_device,48,100,1,6)==0);
    ud_panic(&ud_device);
    assert(ud_hit_from(&ud_device,36,100,1,0)==1u);
    assert(ud_hit_from(&ud_device,48,100,1,0)==1u);
    assert(ud_hit_from(&ud_device,60,100,1,0)==1u);
    const uint32_t root_step=find(0,48,1)->state.smp.step;
    assert(root_step==4096u);
    assert(find(0,36,1)->state.smp.step==root_step/2u);
    assert(find(0,60,1)->state.smp.step==root_step*2u);
    assert(ud_hit_from(&ud_device,48,100,2,0)==1u);
    assert(ud_render(&ud_device,left,right)==4u);
    ud_hybrid_release(&ud_device,48,1,0);
    assert(find(0,48,1)->fade==UD_FADE_BLOCKS);
    assert(!find(0,48,2)->fade&&!find(0,36,1)->fade&&!find(0,60,1)->fade);
    for(unsigned n=0;n<UD_FADE_BLOCKS;n++)ud_render(&ud_device,left,right);
    assert(!find(0,48,1)&&find(0,48,2)&&find(0,36,1)&&find(0,60,1));
    ud_release_source(&ud_device,2,16);assert(!find(0,48,2));
    ud_panic(&ud_device);
    /* Shared-channel layering and a shared sample without duplicate data. */
    for(unsigned i=0;i<HYBRID_TRACKS;i++){
        assert(!ud_set_track(&ud_device,0,i,0,45,1));
        assert(!ud_set_track(&ud_device,0,i,0,3,31));
    }
    assert(ud_hit_from(&ud_device,55,110,1,0)==6u);
    assert(ud_busy(&ud_device)==6u);
    for(unsigned i=0;i<HYBRID_TRACKS;i++)assert(find(i,55,1)->cfg.kind==31u);
    ud_panic(&ud_device);
    /* Reassign sixth track to channel 16, root 60 and one-shot mode. */
    assert(!ud_set_track(&ud_device,0,5,0,45,16));
    assert(!ud_set_track(&ud_device,0,5,0,0,60));
    assert(!ud_set_track(&ud_device,0,5,0,47,0));
    assert(ud_hit_from(&ud_device,60,110,1,15)==1u);
    assert(find(5,60,1)->state.smp.step==root_step);
    ud_hybrid_release(&ud_device,60,1,15);
    assert(find(5,60,1)&&!find(5,60,1)->fade);
    ud_panic(&ud_device);
    /* The physical keyboard selects six logical tracks, all 27 keys. */
    ud_device.hybrid_selected=4;ud_device.hybrid_octave=1;
    assert(ud_hit_pad(&ud_device,26,100)==1u);
    assert(find(4,86,HYBRID_LOCAL_SOURCE));
    assert(ud_hit_pad(&ud_device,27,100)==0);
    ud_panic(&ud_device);
    /* Distinct portable kit identity and exact restoration. */
    const int fields[][2]={{16,2},{17,3},{18,12},{19,86},{20,350},{21,35},{22,80},{24,8},{25,12},{26,99},{27,17},{28,2},{29,71},{30,-32},{31,3},{32,3},{33,41},{34,-17},{49,2},{50,6},{51,16},{52,55}};
    for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)assert(!ud_set_track(&ud_device,0,5,0,fields[i][0],fields[i][1]));
    uint8_t wire[UD_KIT_WIRE];
    ud_kit_save(&ud_device,wire);
    assert(!memcmp(wire,"HYK2",4)&&!memcmp(wire+12,"HYG2",4));
    ud_init(&ud_device);ud_enable_tracks(&ud_device);
    assert(!ud_kit_load(&ud_device,wire,sizeof wire));
    assert(ud_device.kit[0].pad[5].note==60&&ud_device.kit[0].pad[5].channel==16);
    assert(ud_device.kit[0].pad[5].layer[0].kind==31&&!ud_device.kit[0].pad[5].retrigger);
    for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)assert(ud_get_track(&ud_device,0,5,0,fields[i][0])==fields[i][1]);
    memcpy(wire,"UDK8",4);
    assert(ud_kit_load(&ud_device,wire,sizeof wire)!=0);
    assert(ud_device.kit[0].pad[5].channel==16);
    local_keyboard_modes();
    polyphony();
    cross_synthesis();
    puts("PASS: six chromatic tracks, pitch octaves, shared sample and MIDI routing, isolated gate release, full keyboard, HYBRID kit validation");
    return 0;
}
