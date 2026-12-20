#define MASHINA_HYBRID 1
/* Exercise the exact loader, including repeat installs, no hardware required. */
#define main legacy_loader_test_main
#include "ldr_test.c"
#undef main
static uint8_t original[sizeof nor],expected[sizeof nor];
static void seed(void){
    for(uint32_t off=0x93000;off<sizeof nor;off++)nor[off]=(uint8_t)(off*13u^(off>>9));
    /* Deliberately valid-looking records embedded in owned sample sectors. */
    uint8_t r[80]={0};r[6]=0x41;r[7]=0x54;ota_wr16(r,ota_crc16(r+2,78,0));
    for(uint32_t off=0x97000;off<0xE0000;off+=4096)memcpy(nor+off+0xF00,r,80);
    for(uint32_t off=0xE5000;off<0xE8000;off+=4096)memcpy(nor+off+0xF00,r,80);
    memcpy(nor+0xE4F00,r,80);memcpy(nor+0xE8F00,r,80);
}
static void target(uint32_t fo){
    memcpy(expected,nor,sizeof nor);
    memcpy(expected+0x4000,logical+fo+0x4000,0x93000-0x4000);
    for(uint32_t off=0x93000;off<sizeof nor;off+=4096)
        if(sampler_reset_sector(off)||off==0xE4000||off==0xE8000)memset(expected+off,255,4096);
}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    logical=load_logical(argv[1],&logical_len);
    uint32_t fo=flash_off(logical);if(!fo)return 2;
    allow_sampler_reset=1;
    memset(nor,255,sizeof nor);memcpy(nor,logical+fo,0x93000);seed();
    /* Reinstall the identical build over old kits and settings, and stale audio. */
    for(uint32_t i=0x59000;i<0x93000;i++)nor[i]=(uint8_t)(17*i+11);
    memcpy(original,nor,sizeof nor);target(fo);
    int bad=0,rc;
    /* A valid package for the old SAMPLER has a different clean tag.
       The HYBRID loader must reject it after full CRC, before any erase. */
    uint8_t *hybrid=logical;size_t hybrid_len=logical_len;
    logical=load_logical(argv[2],&logical_len);erases=0;
    rc=ldr_session();
    bad+=check("valid SAMPLER package rejected before erase",rc==-14&&!erases&&!memcmp(nor,original,sizeof nor));
    free(logical);logical=hybrid;logical_len=hybrid_len;
    logical[fo+0x50123]^=1;erases=0;rc=ldr_session();
    bad+=check("corrupted package never erases any sector",rc==-12&&!erases&&!memcmp(nor,original,sizeof nor));
    logical[fo+0x50123]^=1;
    /* A prechecked install interrupted during app programming invalidates both
       ownership markers before first app page, then completes safely on resume. */
    nor[0x30000]^=1;fail_prog_once_at=0x30400;rc=ldr_session();
    bad+=check("interruption invalidates both markers first",rc==-10 && !memcmp(nor+0xD6000,expected+0xD6000,8192));
    rc=ldr_session();
    bad+=check("resumed install exactly matches package and reset policy",rc==0&&!memcmp(nor,expected,sizeof nor));
    bad+=app_area(0x54a90,1);
    bad+=check("factory SMP4 header installed",!memcmp(nor+0x71000,"SMP4",4));
    seed();target(fo);erases=0;rc=ldr_session();
    bad+=check("same firmware reinstall invalidates fresh markers/settings",rc==0 && erases==6 && !memcmp(nor,expected,sizeof nor));
    bad+=check("all erase/program addresses within allowlist",!bad_range);
    free(logical);return bad?1:0;
}
