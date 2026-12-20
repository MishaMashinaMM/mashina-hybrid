/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef HYBRID_PARAMS_H
#define HYBRID_PARAMS_H
enum { HY_CLASSIC, HY_STRETCH, HY_GRAIN };
enum { HY_FORWARD, HY_REVERSE, HY_LOOP, HY_REV_LOOP };
enum { HY_FILTER_OFF, HY_LP, HY_HP };
typedef struct {
    uint8_t engine,play,start,end,time,grain,spray,attack,decay,sustain,release,filter,cutoff;
    int8_t filter_env;
    uint8_t mod_source,mod_mode,mod_amount; /* off or T1..T6; AM/RM; 0..63 */
} hy_params_t;
static inline hy_params_t hy_defaults(void)
{
    return (hy_params_t){.end=100,.time=100,.grain=40,.sustain=127,.cutoff=127};
}
static inline int hy_valid(const hy_params_t *p)
{
    return p->engine<=HY_GRAIN&&p->play<=HY_REV_LOOP&&p->start<p->end&&p->end<=100&&
        p->time>=25&&p->time<=200&&p->grain>=10&&p->grain<=100&&p->spray<=100&&
        p->attack<=127&&p->decay<=127&&p->sustain<=127&&p->release<=127&&
        p->filter<=HY_HP&&p->cutoff<=127&&p->filter_env>=-63&&p->filter_env<=63&&
        p->mod_source<=6&&p->mod_mode<=1&&p->mod_amount<=63;
}
#endif
