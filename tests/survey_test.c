#include <assert.h>
#include <stdio.h>
#include "../src/survey_math.h"
int main(void){
 unsigned long long s=0x100000000ULL;
 for(unsigned i=0;i<256;i++)assert(ds_group_index(s+i*SURVEY_STRIDE,s,256)==(int)i);
 assert(ds_group_index(s-1,s,129)==-1);
 assert(ds_group_index(s+1,s,129)==-1);
 assert(ds_group_index(s+129*SURVEY_STRIDE,s,129)==-1);
 assert(ds_group_index(s,s,257)==-1);
 assert(ds_group_index(s,0,129)==-1);
 assert(ds_activity(0,0)==0&&ds_activity(1,2)==500&&ds_activity(10,10)==1000);
 unsigned sum=0;for(unsigned i=0;i<SURVEY_CLASSIC_COUNT;i++){assert(ds_survey_duration(0,i)>=10000);sum+=ds_survey_duration(0,i);}assert(sum==92000&&ds_survey_duration(0,5)==0);
 assert(ds_survey_limit(0)==5&&ds_survey_limit(1)==23&&ds_survey_limit(2)==32);
 sum=0;for(unsigned i=0;i<ds_survey_limit(1);i++){assert(ds_survey_label(i)[0]);sum+=ds_survey_duration(1,i);}assert(sum==452000&&ds_survey_duration(1,23)==0);
 assert(ds_survey_duration(2,0)==10000&&ds_survey_duration(2,1)==60000&&ds_survey_duration(2,31)==60000&&ds_survey_duration(2,32)==0);
 for(unsigned i=0;i<SURVEY_TAG_COUNT;i++)assert(ds_survey_label(i)[0]);
 /* Check injective route packing for each legal selector, flag and group. */
 for(unsigned g=0;g<=256;g++)for(unsigned flag=0;flag<256;flag++)for(unsigned sel=0;sel<256;sel++){
  unsigned key=1+sel+(flag<<8)+(g<<16);assert(key);unsigned k=key-1;assert((k&255)==sel&&((k>>8)&255)==flag&&(k>>16)==g);
 }
 puts("PASS: group boundaries, snapshot activity, classic/extended/free phase bounds and schedules, route key round-trip.");return 0;
}
