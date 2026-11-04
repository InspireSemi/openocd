/* SPDX-License-Identifier: GPL-2.0-or-later */
int main(int argc, char **argv) {
 uint8_t buffer[32]; unsigned checks=0;
 for(unsigned b=0;b<32;b++) buffer[b]=0xff;
 if(argc>1) {
  unsigned count=(unsigned)strtoul(argv[1],0,10);
  uint64_t got=buf_get_u64(buffer,0,count);
  return got==UINT64_MAX ? 0:1;
 }
 for(unsigned first=0;first<64;first++)for(unsigned count=1;count<=64;count++)for(unsigned pattern=0;pattern<32;pattern++) {
  for(unsigned b=0;b<32;b++)buffer[b]=(uint8_t)((b*73u)^(pattern*29u)^0xa5u);
  uint64_t expected=0;
  for(unsigned bit=0;bit<count;bit++)if((buffer[(first+bit)/8]>>((first+bit)%8))&1u)expected|=UINT64_C(1)<<bit;
  uint64_t got=buf_get_u64(buffer,first,count);
  if(got!=expected){printf("GUARD_UNIT_MISMATCH first=%u count=%u pattern=%u\n",first,count,pattern);return 1;}
  checks++;
 }
 printf("HOST_GENERIC_GUARD_PASS first=0..63 count=1..64 patterns=32 checks=%u\n",checks);
 return 0;
}
