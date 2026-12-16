/* Shared pure arithmetic for the read-only survey. */
#define SURVEY_GROUPS 256u
#include "survey_labels.h"
#define SURVEY_STRIDE 0x820u
static int ds_group_index(unsigned long long address,unsigned long long storage,unsigned count){
 if(!storage||!count||count>SURVEY_GROUPS||address<storage)return -1;
 unsigned long long diff=address-storage;
 if(diff%SURVEY_STRIDE||diff/SURVEY_STRIDE>=count)return -1;
 return (int)(diff/SURVEY_STRIDE);
}
static unsigned ds_activity(unsigned active,unsigned windows){return windows?(unsigned)((unsigned long long)active*1000/windows):0;}
