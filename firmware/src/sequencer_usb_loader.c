/* SPDX-License-Identifier: GPL-3.0-only
 * Read-only USB host at startup or as an exclusive main-loop modal.
 * Runtime host ownership persists independently of the audio/input lock.
 * Never write the USB stick. SMP replaces samples; MSB also restores kits/performance.
 */
/* Foreground only, between I/O operations with IRQs restored. Keep the
 * established peers' supervision and GATT probes alive during the modal.
 * Do not start the radio, scan/reconnect, or write settings here. */
static void usb_bank_ble_tick(void){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    static uint32_t last;
    if(!usb_bank_active||!mb.started||!mb.on)return;
    uint32_t now=fm1_ms;
    if(now-last<20u)return;
    last=now;
    mb_lock();mb_peer_poll(0);mb_peer_poll(1);mashina_proto_select(0);mb_unlock();
#endif
}
#include "sequencer_usb_host.h"
#include "sequencer_usb_bank.h"
_Static_assert(sizeof udw_data>=sizeof(sqfat_named_t),"USB catalog scratch");
static uint8_t usb_bank_mounted;
static int usb_bank_read(void *ctx,uint32_t lba){
    (void)ctx;
    int rc=us_read(lba);
    if(rc)usb_bank_mounted=0;
    usb_bank_ble_tick();
    return rc;
}
static uint32_t usb_bank_keys(void){
    /* TIMER5 already scans the panel during normal operation. */
    if(!usb_bank_active)fm1_input_scan();
    usb_bank_ble_tick();
    fm1_wdt_feed();fm1_delay_ms(10);return fm1_in.buttons;
}
static void usb_bank_release(void){while(usb_bank_keys()){}}
/* Runtime: release the modal/input lock on return, not host ownership.
 * Startup: detach before ordinary boot enables USB device mode. */
static void usb_bank_finish(const char *msg){
    udw_close();
    if(usb_bank_active){
        if(!usb_bank_mounted)fm1_usb_host_off();
        str_cpy(sampler_notice,msg,sizeof sampler_notice);
        usb_bank_release();
        return;
    }
    panic_all_req=0;
    usb_bank_mounted=0;fm1_usb_host_off();
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB STORAGE",T_VALUE);us_line(3,msg,T_TEXT);
    us_line(7,"UNPLUG USB ADAPTER",T_TEXT);
    us_line(9,"OCT- CONTINUE",T_TEXT);
    uint32_t down=1u<<panel.btn[B_OCTDN];
    usb_bank_release();
    while(usb_bank_keys()!=down){}
    usb_bank_release();
    bootguard.pending=1;
    draw_splash();
}
/* Sequential FAT source for both portable file types. */
static int usb_bank_file(void *ctx,uint32_t off,uint8_t *dst,uint32_t n){
    return sf_file((sqfat_file_t *)ctx,off,dst,n);
}
static int usb_bank_ready(void *ctx){
    (void)ctx;
    if(!usb_bank_active){panic_all_req=0;return udl_write_enabled();}
    uint32_t at=fm1_ticks();
    while(panic_all_req||!udl_write_enabled()){
        if(fm1_ticks()-at>1000u*1000u*FM1_TICKS_PER_US)return 0;
        usb_bank_ble_tick();fm1_wdt_feed();fm1_delay_ms(2);
    }
    return 1;
}
static void usb_msb_progress(void *ctx,uint32_t stage){
    (void)ctx;
    lcd_fill(0,0,240,240,T_BG);us_line(0,"RESTORING BACKUP",T_VALUE);
    us_line(3,stage==1?"KITS":stage==2?"SAMPLES":"SAVE PERFORMANCE",T_TEXT);
    us_line(6,"DO NOT UNPLUG",T_TEXT);
}
static void usb_bank_browse(void){
    uint32_t up=1u<<panel.btn[B_OCTUP],down=1u<<panel.btn[B_OCTDN];
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB STORAGE",T_VALUE);
    if(!flash_ok||!ud_layout_ready){usb_bank_finish("STORAGE LOCKED");return;}
    usb_bank_release();
    /* Retry only enumeration, never a destructive bank write. */
    int mounted=-1;
    if(usb_bank_mounted){
        static const uint8_t tur[6]={0};
        /* Verify the still-enumerated device before reusing it; never retain
         * cached sectors across browser sessions or an unplug/replug. */
        us_lba=~0u;
        if((sie_rd(US_DEVCTL)&0x40u)&&!us_scsi(tur,6,0,0))mounted=0;
        else usb_bank_mounted=0;
    }
    for(unsigned attempt=0;mounted&&attempt<3;attempt++){
        mounted=us_mount();
        if(!mounted)break;
        fm1_usb_host_off();us_wait_ms(250);
    }
    if(mounted){usb_bank_finish(us_err);return;}
    usb_bank_mounted=1;
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,usb_bank_read,0};
    if(sf_mount(&fat)){usb_bank_finish("FAT32 REQUIRED");return;}
    uint32_t count=0,sel=0,old=~0u,prior=0,folder=0;
    sqfat_named_t *named=(sqfat_named_t *)udw_data;
    int rc=sf_named_folder(&fat,&folder);
    if(rc){usb_bank_finish("DIRECTORY ERROR");return;}
    if(!folder){usb_bank_finish("NO BANK FOLDER");return;}
    rc=sf_named_dir(&fat,folder,named,sizeof udw_data/sizeof *named,&count);
    if(rc||!count){usb_bank_finish(rc==-3?"TOO MANY COLLECTIONS":rc?"DIRECTORY ERROR":"NO COLLECTIONS");return;}
    for(;;){
        if(old!=sel){
            char b[28];lcd_fill(0,0,240,240,T_BG);us_line(0,"USB STORAGE",T_VALUE);
            fmt_int(b,(int32_t)count);us_line(1,b,T_TEXT);
            uint32_t first=(sel/7)*7;
            for(uint32_t i=first;i<count&&i<first+7;i++){
                str_cpy(b,named[i].kind==SF_MSB?"MSB ":"SMP ",sizeof b);
                str_cpy(b+4,named[i].name,sizeof b-4);
                us_line(2+i-first,b,i==sel?T_VALUE:T_TEXT);
            }
            us_line(9,"PRESET / OCT+ LOAD",T_TEXT);us_line(10,"OCT- EXIT",T_TEXT);old=sel;
        }
        uint32_t k=usb_bank_keys(),press=k&~prior;prior=k;
        int32_t d=panel_enc(EN_PRESET);if(d)sel=clamp((int32_t)sel+d,0,(int32_t)count-1);
        if(press&down){usb_bank_finish("CANCELLED");return;}
        if(press&up)break;
    }
    uint32_t file=named[sel].cluster,size=named[sel].size,kind=named[sel].kind;
    sqfat_file_t v={&fat,file,file,0,size};
    usb_bank_release();
    if(kind==SF_MSB){
        lcd_fill(0,0,240,240,T_BG);us_line(0,"RESTORE FULL BACKUP",T_VALUE);
        us_line(2,"REPLACE ALL 8 KITS",T_TEXT);
        us_line(3,"ALL SAMPLES + MACROS",T_TEXT);
        us_line(4,"CURRENT PERFORMANCE",T_TEXT);
        us_line(6,"OCT+ CONFIRM",T_VALUE);us_line(8,"OCT- CANCEL",T_TEXT);
        uint32_t k;
        do{k=usb_bank_keys();}while(k!=up&&k!=down);
        usb_bank_release();
        if(k==down){usb_bank_finish("CANCELLED");return;}
        lcd_fill(0,0,240,240,T_BG);us_line(0,"CHECKING BACKUP",T_VALUE);us_line(4,"DO NOT UNPLUG",T_TEXT);
        rc=msb_restore(usb_bank_file,&v,size,usb_bank_ready,usb_msb_progress);
        usb_bank_finish(rc==MSB_OK?"BACKUP VERIFIED":rc==MSB_INVALID?"INVALID BACKUP":
            rc==MSB_READ_ERROR?"READ ERROR / NO WRITE":rc==MSB_LOCKED?"STORAGE LOCKED":"RESTORE FAILED / RETRY");
        return;
    }
    uint8_t header[SMP_HEADER];
    if(sq_usb_header(&v,header)){usb_bank_finish("INVALID BANK.SMP");return;}
    lcd_fill(0,0,240,240,T_BG);us_line(0,"LOADING BANK",T_VALUE);us_line(4,"DO NOT UNPLUG",T_TEXT);
    rc=ud_smp_load_stream(usb_bank_file,&v,0,size,header,usb_bank_ready);
    usb_bank_finish(rc?"LOAD FAILED / RETRY":"BANK VERIFIED");
}

static void usb_bank_start(void){
    uint32_t up=1u<<panel.btn[B_OCTUP];
    for(unsigned i=0;i<8;i++)usb_bank_keys();
    if(fm1_in.buttons!=up||bootguard.failed)return;
    bootguard.pending=0;usb_bank_browse();
}
/* Main-loop exclusive modal. Keep the audio interrupt and core machinery
 * running so existing flash guards/panic work. Never touch device-mode
 * SIE while TIMER5 USB polling is enabled. */
static void usb_bank_service(void){
    uint32_t request=usb_bank_request;
    if(!request)return;
    usb_bank_request=0;
    if(request==2){
        if(!usb_bank_host)return;
        usb_bank_mounted=0;fm1_usb_host_off();
        lcd_fill(0,0,240,240,T_BG);
        us_line(0,"USB STORAGE",T_VALUE);
        us_line(3,"UNPLUG USB ADAPTER",T_TEXT);
        us_line(7,"OCT- CONTINUE",T_TEXT);
        usb_bank_active=1; /* use TIMER5 panel scan, block triggers */
        usb_bank_release();
        while(usb_bank_keys()!=(1u<<panel.btn[B_OCTDN])){}
        usb_bank_release();fm1_input_edges(0);enc_drop();
        uint32_t f=irq_save();
        usb_bank_host=0;usb.detached=0;usb.replug=1;usb_bank_active=0;
        irq_restore(f);
        sampler_msg("USB DEVICE MODE");ui.force=1;return;
    }
    if(!flash_ok||!ud_layout_ready||ud_store_req||ud_save_quiet||udw.mode||udl_io){
        sampler_msg("STORAGE BUSY");return;
    }
    if(usb.config&&!usb.suspended){sampler_msg("DISCONNECT USB COMPUTER");return;}
    uint32_t f=irq_save();
    usb_bank_active=1;panic_all_req=1;
    irq_restore(f);
    uint32_t at=fm1_ticks();
    while(panic_all_req||ud_awake(&ud_device)||mi_r!=mi_w){
        if(fm1_ticks()-at>1000u*1000u*FM1_TICKS_PER_US){
            usb_bank_active=0;sampler_msg("AUDIO NOT QUIET");return;
        }
        usb_bank_ble_tick();fm1_wdt_feed();fm1_delay_ms(2);
    }
    if(!usb_bank_host){
    f=irq_save();
    usb_bank_host=1;
    usb_detach();usb.config=0;usb.replug=0;
    mo_r=mo_w;usb.sx_on=usb.rx_pend=0;
#if FELUCCA_OTA
    so_r=so_w;sx_collect=sx_ready=0;
#endif
#if FELUCCA_UAC
    uac_stream(0);
#if defined(UAC_UIN)
    uin_stream(0);
#endif
#endif
    irq_restore(f);
    }
    usb_bank_browse();
    /* Keep the SIE in host mode between bank changes. Audio, TRS and BLE
     * are independent of host ownership; the modal input lock ends here. */
    fm1_input_edges(0);enc_drop();
    f=irq_save();
    usb_bank_active=0;
    irq_restore(f);
    ud_auto_hold();ud_ui_dirty=1;ui.force=1;
}
