/* SPDX-License-Identifier: GPL-3.0-only
 * DRUM SAMPLER MSB1 portable musical backup. No settings/identity/NOR
 * addresses in the file. Two sequential passes; reuse wire/kit scratch.
 * A full validation pass precedes all changes. Later I/O errors may leave
 * individual committed records or an empty sample bank: not globally atomic.
 */
#if MASHINA_HYBRID
#define MSB_MAGIC "HSB1"
#else
#define MSB_MAGIC "MSB1"
#endif
#define MSB_HEADER 72u
#define MSB_RECORDS (UDL_SLOTS*UDL_REC+UDS_BYTES)
#define MSB_SAMPLE_OFF (MSB_HEADER+MSB_RECORDS)
#define MSB_MAX (MSB_SAMPLE_OFF+SMP_BANK_BYTES)
_Static_assert(UDL_SLOTS==8u&&UDL_REC==1184u&&UDS_BYTES==2892u&&SMP_SLOTS==32u,"MSB1 geometry");
typedef int (*msb_read_t)(void *,uint32_t,uint8_t *,uint32_t);
typedef int (*msb_ready_t)(void *);
typedef void (*msb_progress_t)(void *,uint32_t);
enum {MSB_OK,MSB_INVALID,MSB_READ_ERROR,MSB_LOCKED,MSB_WRITE_ERROR};

/* Same streaming SMP4 writer as the browser protocol, never raw writes.
 * The caller has already consumed header bytes from its sequential reader.
 * ready waits for the audio owner's panic after PREPARE. */
static int ud_smp_load_stream(msb_read_t read,void *ctx,uint32_t base,uint32_t size,
                              const uint8_t *header,msb_ready_t ready)
{
    uint8_t chunk[UDW_CHUNK],req[UDW_REPLY],out[UDW_REPLY];int bank,rc=1;
    if(udw_smp_select(udw_data,&bank))return 1;
    req[0]=UDW_SMP_PREPARE;udw_p32(req+1,smp_get32(udw_data+SMP_HEADER_CRC));req[6]=0x59;
    if(udw_sample_reply(req,7,out,0,1)!=4||out[1]||!ready(ctx))goto done;
    uint32_t token=udw_u14(out+2);
    for(uint32_t off=0;off<size;){
        uint32_t n=(off<SMP_HEADER?SMP_HEADER:size)-off;if(n>sizeof chunk)n=sizeof chunk;
        if(off<SMP_HEADER)memcpy(chunk,header+off,n);
        else if(read(ctx,base+off,chunk,n))goto done;
        req[0]=UDW_SMP_PUT;udw_p14(req+1,token);udw_p32(req+3,off);req[8]=n;
        if(udw_sample_reply(req,9+udw_pack(chunk,n,req+9),out,0,1)!=9||out[1])goto done;
        off+=n;
    }
    req[0]=UDW_SMP_COMMIT;udw_p14(req+1,token);req[3]=0x59;
    rc=udw_sample_reply(req,4,out,0,1)!=7||out[1];
done:
    udw_close();return rc;
}

/* 72-byte header: magic, version, three geometry words, SMP4 length,
 * current CRC, eight kit CRCs, SMP4 file CRC, reserved, header CRC.
 * All words little endian. Record order: current, kits 1..8, SMP4. */
static int msb_header_valid(const uint8_t *h,uint32_t size){
    uint32_t n=smp_get32(h+20);
    return !memcmp(h,MSB_MAGIC,4)&&smp_get32(h+4)==1u&&smp_get32(h+8)==UDS_BYTES&&
        smp_get32(h+12)==UDL_REC&&smp_get32(h+16)==UDL_SLOTS&&
        n>=SMP_HEADER&&n<=SMP_BANK_BYTES&&size==MSB_SAMPLE_OFF+n&&
        !smp_get32(h+64)&&ud_crc(h,68)==smp_get32(h+68);
}
static int msb_sample_header_valid(const uint8_t *h,uint32_t n){
    return !memcmp(h,SMP_MAGIC,4)&&smp_get32(h+4)==SMP_VERSION&&!smp_get32(h+8)&&
        n==SMP_HEADER+smp_get32(h+12)&&smp_metadata_valid(h)&&
        ud_crc(h,SMP_HEADER_CRC)==smp_get32(h+SMP_HEADER_CRC);
}
static int msb_preflight(msb_read_t read,void *ctx,uint32_t size,uint8_t *h,uint32_t *sample_header_crc){
    if(size<MSB_SAMPLE_OFF+SMP_HEADER||size>MSB_MAX)return MSB_INVALID;
    if(read(ctx,0,h,MSB_HEADER))return MSB_READ_ERROR;
    if(!msb_header_valid(h,size))return MSB_INVALID;
    uint32_t pos=MSB_HEADER;
    if(read(ctx,pos,ud_store_wire,UDS_BYTES))return MSB_READ_ERROR;
    if(ud_crc(ud_store_wire,UDS_BYTES)!=smp_get32(h+24)||!uds_validate())return MSB_INVALID;
    uint32_t ref=ud_store_wire[UD_GROUP_WIRE+26],used=0;
    pos+=UDS_BYTES;
    for(uint32_t slot=0;slot<UDL_SLOTS;slot++,pos+=UDL_REC){
        if(read(ctx,pos,udw_data,UDL_REC))return MSB_READ_ERROR;
        if(ud_crc(udw_data,UDL_REC)!=smp_get32(h+28+slot*4)||!udl_record_valid(udw_data))return MSB_INVALID;
        if(udw_data[0])used|=1u<<slot;
    }
    if(ref&&!(used&(1u<<(ref-1u))))return MSB_INVALID;
    if(read(ctx,pos,udw_verify,SMP_HEADER))return MSB_READ_ERROR;
    if(!msb_sample_header_valid(udw_verify,smp_get32(h+20)))return MSB_INVALID;
    *sample_header_crc=smp_get32(udw_verify+SMP_HEADER_CRC);
    uint32_t whole=smp_crc_add(~0u,udw_verify,SMP_HEADER),payload=~0u;
    uint32_t want=smp_get32(udw_verify+16);pos+=SMP_HEADER;
    while(pos<size){
        uint32_t n=size-pos;if(n>SMP_PAGE)n=SMP_PAGE;
        if(read(ctx,pos,udw_data,n))return MSB_READ_ERROR;
        whole=smp_crc_add(whole,udw_data,n);payload=smp_crc_add(payload,udw_data,n);pos+=n;
        fm1_wdt_feed();
    }
    if(~whole!=smp_get32(h+60)||~payload!=want)return MSB_INVALID;
    return MSB_OK;
}

/* Exclusive caller: no notes, MIDI edits, saves or competing wire sessions.
 * Verify destination ownership and input fully before touching flash.
 * Each subsequent record is checked again against the preflight header.
 * Current performance stays in ud_store_wire until the sample bank commits;
 * udl_slot_write uses independent st_buf storage. */
static int msb_restore(msb_read_t read,void *ctx,uint32_t size,msb_ready_t ready,msb_progress_t progress){
    uint8_t h[MSB_HEADER],again[MSB_HEADER],smp[SMP_HEADER];uint32_t header_crc;
    if(!udl_write_enabled()||udw.mode||ud_store_req||ud_save_quiet||udl_io||panic_all_req)return MSB_LOCKED;
    int rc=msb_preflight(read,ctx,size,h,&header_crc);if(rc)return rc;
    for(uint32_t slot=0;slot<UDL_SLOTS;slot++){
        rc=udl_slot_read(slot,udw_verify);if(rc!=UDL_OK&&rc!=UDL_EMPTY)return MSB_LOCKED;
    }
    if(!udl_write_enabled())return MSB_LOCKED;
    /* Rewind. No writes if the file header or current record changed. */
    if(read(ctx,0,again,MSB_HEADER)||read(ctx,MSB_HEADER,ud_store_wire,UDS_BYTES))return MSB_READ_ERROR;
    if(memcmp(h,again,MSB_HEADER)||ud_crc(ud_store_wire,UDS_BYTES)!=smp_get32(h+24)||!uds_validate())return MSB_INVALID;
    if(progress)progress(ctx,1);
    uint32_t pos=MSB_HEADER+UDS_BYTES;
    for(uint32_t slot=0;slot<UDL_SLOTS;slot++,pos+=UDL_REC){
        if(read(ctx,pos,udw_data,UDL_REC)||ud_crc(udw_data,UDL_REC)!=smp_get32(h+28+slot*4)||
           !udl_record_valid(udw_data)||udl_slot_write(slot,udw_data,1))return MSB_WRITE_ERROR;
        rc=udl_slot_read(slot,udw_verify);
        if((rc!=UDL_OK&&rc!=UDL_EMPTY)||memcmp(udw_data,udw_verify,UDL_REC))return MSB_WRITE_ERROR;
        /* Do not leave a cleared slot referenced by the old running kit
         * if the user unplugs the stick during a later write. */
        if(!udw_data[0]){
            uint32_t f=ud_store_audio_guard();
            for(uint32_t t=0;t<UD_TRACKS;t++)if(ud_device.kit_ref[t]==slot+1u)ud_device.kit_ref[t]=0;
            irq_restore(f);
        }
        fm1_wdt_feed();
    }
    uint32_t n=smp_get32(h+20);
    if(read(ctx,pos,smp,SMP_HEADER)||!msb_sample_header_valid(smp,n)||
       smp_get32(smp+SMP_HEADER_CRC)!=header_crc)return MSB_WRITE_ERROR;
    if(progress)progress(ctx,2);
    if(ud_smp_load_stream(read,ctx,pos,n,smp,ready))return MSB_WRITE_ERROR;
    if(!udl_write_enabled()||!uds_validate()||!uds_apply())return MSB_WRITE_ERROR;
    if(progress)progress(ctx,3);
    /* SAVE ALL persists runtime controls, including the CC macro table.
     * ud_store_save reads back the complete bank; verify portable CRC too. */
    ud_store_save();
    if(ud_store_status!=UDS_SAVED||ud_crc(ud_store_wire,UDS_BYTES)!=smp_get32(h+24))return MSB_WRITE_ERROR;
    ud_ui_meta_invalidate();ud_ui_dirty=1;ui.force=1;ud_auto_hold();
    return MSB_OK;
}
