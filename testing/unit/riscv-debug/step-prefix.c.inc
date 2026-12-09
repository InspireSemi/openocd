/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#define ERROR_OK 0
#define ERROR_FAIL (-1)
#define ERROR_TARGET_NOT_HALTED (-304)
#define TARGET_HALTED 1
#define TARGET_RUNNING 2
#define TARGET_UNAVAILABLE 3
#define DBG_REASON_NOTHALTED 0
#define DM_DMCONTROL_DMACTIVE 1u
#define DM_DMCONTROL_RESUMEREQ (1u<<30)
#define DM_DMCONTROL 0x10u
#define DM_DMSTATUS_ALLRUNNING (1u<<11)
#define DM_DMSTATUS_ALLHALTED (1u<<9)
#define DM_DMSTATUS_ALLRESUMEACK (1u<<17)
#define DM_DMSTATUS_ALLUNAVAIL (1u<<13)
#define set_field(v,m,f) (((v)&~(m))|(((f)*((m)&~((m)-1)))&(m)))
#define get_field(v,m) (((v)&(m))/((m)&~((m)-1)))
#define LOG_TARGET_DEBUG(t,...) do {(void)(t);}while(0)
#define LOG_TARGET_ERROR(t,...) do {(void)(t);printf("LOG ");printf(__VA_ARGS__);putchar('\n');}while(0)
struct target {int state;int debug_reason;};
typedef struct {int current_hartid;} dm013_info_t;
struct riscv_info {int (*on_step)(struct target *);int (*step_current_hart)(struct target *);};
static struct riscv_info driver;
#define RISCV_INFO(x) struct riscv_info *x=&driver
static dm013_info_t dm={1};
static int mode,prep_failure,flush_failure,idle_failure,recovery_failure,recovery_calls,recovery_saw_running,backend_calls,status_reads,writes;
static int step_wrapper(struct target *t);
static int prep(struct target *t){(void)t;return prep_failure?ERROR_FAIL:ERROR_OK;}
static dm013_info_t *get_dm(struct target *t){(void)t;return &dm;}
static int riscv_reg_flush_all(struct target *t){(void)t;return flush_failure?ERROR_FAIL:ERROR_OK;}
static void riscv_reg_cache_invalidate_all(struct target *t){(void)t;}
static uint32_t set_dmcontrol_hartsel(uint32_t initial,int hart){return initial|((uint32_t)hart<<16);}
static int wait_for_idle_if_needed(struct target *t){(void)t;return idle_failure?ERROR_FAIL:ERROR_OK;}
static int dm_write(struct target *t,uint32_t a,uint32_t v){(void)t;(void)a;(void)v;writes++;return ERROR_OK;}
static int dmstatus_read(struct target *t,uint32_t *v,bool auth){(void)t;(void)auth;status_reads++;*v=DM_DMSTATUS_ALLRESUMEACK|(mode?DM_DMSTATUS_ALLRUNNING:DM_DMSTATUS_ALLHALTED);return ERROR_OK;}
static void unit_usleep(unsigned n){(void)n;}
#define usleep unit_usleep
static int riscv_halt(struct target *t){recovery_calls++;recovery_saw_running=(t->state==TARGET_RUNNING);if(!recovery_saw_running || recovery_failure)return ERROR_FAIL;t->state=TARGET_HALTED;return ERROR_OK;}
