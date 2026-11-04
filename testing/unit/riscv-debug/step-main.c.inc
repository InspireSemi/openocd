/* SPDX-License-Identifier: GPL-2.0-or-later */
static int step_wrapper(struct target *t){backend_calls++;return riscv013_step_or_resume_current_hart(t,true);}
int main(int argc,char **argv){
 if(argc!=2)return 2;
 int which=atoi(argv[1]);struct target t={TARGET_HALTED,9};driver.on_step=prep;driver.step_current_hart=step_wrapper;
 int rc,expected=ERROR_FAIL,ok=0;
 switch(which){
 case 0:mode=1;rc=riscv013_step_or_resume_current_hart(&t,true);ok=rc==expected && recovery_calls==1 && recovery_saw_running && t.state==TARGET_HALTED;break;
 case 1:mode=0;rc=riscv013_step_or_resume_current_hart(&t,true);expected=ERROR_OK;ok=rc==expected && !recovery_calls;break;
 case 2:mode=1;rc=riscv013_step_or_resume_current_hart(&t,false);expected=ERROR_OK;ok=rc==expected && !recovery_calls;break;
 case 3:mode=1;recovery_failure=1;rc=riscv013_step_or_resume_current_hart(&t,true);ok=rc==expected && recovery_calls==1 && recovery_saw_running && t.state==TARGET_RUNNING;break;
 case 4:prep_failure=1;rc=riscv_step_rtos_hart(&t);ok=rc==expected && backend_calls==0 && writes==0;break;
 case 5:flush_failure=1;rc=riscv013_step_or_resume_current_hart(&t,true);ok=rc==expected && !writes && !recovery_calls;break;
 case 6:idle_failure=1;rc=riscv013_step_or_resume_current_hart(&t,true);ok=rc==expected && !writes && !recovery_calls;break;
 default:return 2;
 }
 printf("STEP_ERROR_UNIT case=%d rc=%d expected=%d recovery_calls=%d fresh_running=%d backend_calls=%d status_reads=%d writes=%d expectation_met=%d\n",which,rc,expected,recovery_calls,recovery_saw_running,backend_calls,status_reads,writes,ok);
 return ok?0:1;
}
