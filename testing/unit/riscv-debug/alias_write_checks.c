
static unsigned checks, failures;
static void check(const char *name,bool good) {checks++;if(!good){failures++;printf("ECHO_CHECK_FAIL %s\n",name);}}
static void reset(unsigned bits) {memset(&t,0,sizeof(t));t.state=TARGET_HALTED;t.info.dtm_version=1;backend_failure=false;writes=0;last_reg=0;last_value=0;for(unsigned i=0;i<2048;i++){t.regs[i].number=i;t.regs[i].size=bits;t.regs[i].exist=true;t.regs[i].value=t.regs[i].bytes;t.regs[i].name="mock";buf_set_u64(t.regs[i].value,0,bits,0xa5a5a5a5a5a5a5a5ULL);}}
int main(void) {
 for(unsigned bits=32;bits<=64;bits+=32) {
  uint64_t wanted=bits==64?0x110000000000ULL:0x12345678ULL;
  uint8_t input[16]={0};buf_set_u64(input,0,bits,wanted);
  reset(bits);
  check("pc_write_returns_success",riscv013_reg_set(&t.regs[GDB_REGNO_PC],input)==0);
  check("pc_write_reaches_DPC",writes==1&&last_reg==GDB_REGNO_DPC&&last_value==wanted);
  check("DPC_cache_filled",buf_get_u64(t.regs[GDB_REGNO_DPC].value,0,bits)==wanted);
  check("PC_alias_echo_matches_successful_write",buf_get_u64(t.regs[GDB_REGNO_PC].value,0,bits)==wanted);
  check("PC_validity_policy_unchanged",!t.regs[GDB_REGNO_PC].valid&&!t.regs[GDB_REGNO_PC].dirty);
  reset(bits);uint64_t old=buf_get_u64(t.regs[GDB_REGNO_PC].value,0,bits);backend_failure=true;
  check("failed_write_reported",riscv013_reg_set(&t.regs[GDB_REGNO_PC],input)!=0);
  check("failed_write_leaves_echo_unchanged",buf_get_u64(t.regs[GDB_REGNO_PC].value,0,bits)==old);
  reset(bits);
  check("GPR_positive_write",riscv013_reg_set(&t.regs[10],input)==0);
  check("GPR_positive_echo",buf_get_u64(t.regs[10].value,0,bits)==wanted);
  reset(bits);buf_set_u64(input,0,bits,1);
  check("privilege_write_success",riscv013_reg_set(&t.regs[GDB_REGNO_PRIV],input)==0);
  check("privilege_write_reaches_DCSR",writes==1&&last_reg==GDB_REGNO_DCSR);
  check("privilege_alias_echo",buf_get_u64(t.regs[GDB_REGNO_PRIV].value,0,bits)==1);
 }
 reset(64);t.regs[GDB_REGNO_V0].size=128;uint8_t vector[16];memset(vector,0x5a,sizeof(vector));
 check("vector_positive_write",riscv013_reg_set(&t.regs[GDB_REGNO_V0],vector)==0);
 check("vector_echo_unchanged",memcmp(t.regs[GDB_REGNO_V0].value,vector,16)==0);
 printf("ECHO_UNIT_DONE checks=%u failures=%u\n",checks,failures);
 return failures?1:0;
}
