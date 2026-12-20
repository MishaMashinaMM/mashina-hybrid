/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef HYBRID_PARAMS_H
#define HYBRID_PARAMS_H
enum { HY_CLASSIC, HY_STRETCH, HY_GRAIN };
enum { HY_FORWARD, HY_REVERSE, HY_LOOP, HY_REV_LOOP };
enum { HY_FILTER_OFF, HY_LP, HY_HP };
enum { HY_AM, HY_RM, HY_PM, HY_FOLD };
#define HY_TIME_MAX 400
#define HY_MOD_DEFAULT 63
typedef struct {
    uint8_t engine,play,start,end,time,grain,spray,attack,decay,sustain,release,filter,cutoff;
    int8_t filter_env;
    uint8_t mod_source,mod_mode,mod_amount; /* off or T1..T6; AM/RM/PM/FOLD; 0..63 */
    int8_t mod_tune; /* independent source interval, semitones */
} hy_params_t;
/* Retain the original wire codes 25..200; extended codes 201..240
 * represent 205..400% in 5% steps. Old portable backups decode exactly. */
static inline unsigned hy_time_percent(unsigned code)
{return code<=200?code:200+(code-200)*5;}
static inline uint8_t hy_time_code(int percent)
{
    if(percent<25)percent=25;
    if(percent>HY_TIME_MAX)percent=HY_TIME_MAX;
    return (uint8_t)(percent<=200?percent:200+(percent-200+2)/5);
}
static inline unsigned hy_engine(const hy_params_t *p)
{return p->engine==HY_CLASSIC&&p->time!=100?HY_STRETCH:p->engine;}
static inline hy_params_t hy_defaults(void)
{
    return (hy_params_t){.end=100,.time=100,.grain=40,.sustain=127,.cutoff=127,.mod_mode=HY_RM};
}
static inline int hy_valid(const hy_params_t *p)
{
    return p->engine<=HY_GRAIN&&p->play<=HY_REV_LOOP&&p->start<p->end&&p->end<=100&&
        p->time>=25&&p->time<=240&&p->grain>=10&&p->grain<=100&&p->spray<=100&&
        p->attack<=127&&p->decay<=127&&p->sustain<=127&&p->release<=127&&
        p->filter<=HY_HP&&p->cutoff<=127&&p->filter_env>=-63&&p->filter_env<=63&&
        p->mod_source<=6&&p->mod_mode<=HY_FOLD&&p->mod_amount<=63&&p->mod_tune>=-24&&p->mod_tune<=24;
}
#endif
