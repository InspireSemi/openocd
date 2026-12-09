/* SPDX-License-Identifier: GPL-2.0-or-later */
int main(int argc,char **argv) {
 unsigned char data[16]={0};struct scan_field field={0,data};struct riscv_batch batch={true,1,&field};unsigned checks=0;
 if(argc>1 && !strcmp(argv[1],"wide")) { for(unsigned i=0;i<9;i++)data[i]=0xff;field.num_bits=66;return riscv_batch_was_scan_busy(&batch,0)?0:2; }
 unsigned last=(argc>1)?(unsigned)strtoul(argv[1],0,10):32;
 for(unsigned abits=1;abits<=last;abits++)for(unsigned status=0;status<4;status++)for(unsigned pattern=0;pattern<32;pattern++) {
  uint64_t address=((UINT64_C(0x9e3779b97f4a7c15)*(pattern+1))&((UINT64_C(1)<<abits)-1));
  uint32_t payload=UINT32_C(0x6d656d73)^(pattern*UINT32_C(0x10204081));memset(data,0,sizeof(data));
  data[0]=(unsigned char)status;
  for(unsigned b=0;b<32;b++)if((payload>>b)&1)data[(b+2)/8]|=1u<<((b+2)%8);
  for(unsigned b=0;b<abits;b++)if((address>>b)&1)data[(b+34)/8]|=1u<<((b+34)%8);
  field.num_bits=abits+34;bool result=riscv_batch_was_scan_busy(&batch,0);bool expected=status==3;
  if(result!=expected) {printf("UNIT_MISMATCH abits=%u status=%u pattern=%u expected=%u observed=%u\n",abits,status,pattern,expected,result);return 1;}checks++;
 }
 printf("HOST_BUSY_UNIT_PASS abits=1..%u checks=%u\n",last,checks);return 0;
}
