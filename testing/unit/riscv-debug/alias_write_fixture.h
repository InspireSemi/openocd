
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#define ERROR_OK 0
#define ERROR_FAIL -1
#define TARGET_HALTED 1
#define DTM_DTMCS_VERSION_0_11 0
#define CSR_DCSR_PRV 3
#define CSR_DCSR_V 0x20
#define VIRT_PRIV_PRV 3
#define VIRT_PRIV_V 4
#define DIV_ROUND_UP(a,b) (((a)+(b)-1)/(b))
#define LOG_TARGET_DEBUG(...) ((void)0)
#define get_field(value,mask) (((value)&(mask))/((mask)&-(mask)))
#define set_field(value,mask,field) (((value)&~(uint64_t)(mask))|(((uint64_t)(field)*((mask)&-(mask)))&(mask)))
typedef uint64_t riscv_reg_t;
enum gdb_regno {GDB_REGNO_XPR15=15,GDB_REGNO_XPR31=31,GDB_REGNO_PC=32,
 GDB_REGNO_PRIV=33,GDB_REGNO_DPC=1000,GDB_REGNO_DCSR=1001,GDB_REGNO_V0=2000,GDB_REGNO_V31=2031};
struct reg {unsigned number,size;bool exist,valid,dirty;const char *name;uint8_t bytes[16];uint8_t *value;};
struct riscv_info {int dtm_version;};
struct target {int state;struct riscv_info info;struct reg regs[2048];};
static struct target t;
static bool backend_failure;
static unsigned writes;
static unsigned last_reg;
static uint64_t last_value;
#define RISCV_INFO(name) struct riscv_info *name=&target->info
static void keep_alive(void) {}
static struct target *riscv_reg_impl_get_target(struct reg *reg) {(void)reg;return &t;}
static bool riscv_supports_extension(struct target *target,char extension) {(void)target;(void)extension;return false;}
static struct reg *riscv_reg_impl_cache_entry(struct target *target,enum gdb_regno id) {return &target->regs[id];}
static bool riscv_reg_impl_is_initialized(struct reg *reg) {return reg->value!=NULL;}
static bool riscv_reg_impl_gdb_regno_cacheable(enum gdb_regno id,bool writing) {(void)id;(void)writing;return false;}
static uint64_t buf_get_u64(const uint8_t *buf,unsigned first,unsigned bits) {uint64_t v=0;assert(first==0&&bits<=64);for(unsigned n=0;n<bits;n++)v|=(uint64_t)((buf[n/8]>>(n%8))&1)<<n;return v;}
static void buf_set_u64(uint8_t *buf,unsigned first,unsigned bits,uint64_t value) {assert(first==0&&bits<=64);memcpy(buf,&value,DIV_ROUND_UP(bits,8));}
static char *buf_to_hex_str(const uint8_t *buf,unsigned bits) {(void)buf;(void)bits;char *p=malloc(2);assert(p);p[0]='0';p[1]=0;return p;}
static int riscv011_set_register(struct target *target,enum gdb_regno id,uint64_t value) {(void)target;(void)id;(void)value;return ERROR_FAIL;}
static int riscv013_set_register(struct target *target,enum gdb_regno id,uint64_t value) {(void)target;if(backend_failure)return ERROR_FAIL;writes++;last_reg=id;last_value=value;return ERROR_OK;}
static int riscv013_set_register_buf(struct target *target,unsigned id,uint8_t *buf) {(void)target;(void)id;(void)buf;return backend_failure?ERROR_FAIL:ERROR_OK;}
static int riscv_reg_get(struct target *target,uint64_t *value,enum gdb_regno id) {*value=buf_get_u64(target->regs[id].value,0,target->regs[id].size);return ERROR_OK;}
