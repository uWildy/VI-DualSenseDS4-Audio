#include <assert.h>
#include <stdio.h>
#include "../src/sync_math.h"
/* Simulated stable 10 ms arrivals. Not a real WASAPI/device test. */
static void simulation(unsigned in,unsigned out){
 unsigned q=1920,peak=q;float ratio=1,phase=0;
 unsigned consumed=0,produced=0;
 for(int block=0;block<3000;block++){
  q+=in;ratio=ds_sync_ratio(ratio,q,1920);
  assert(ratio>=0.9599f&&ratio<=1.1201f);
  for(unsigned j=0;j<out;j++){assert(q>1);unsigned n=ds_sync_advance(&phase,ratio,q);assert(n<=2);assert(phase>=0&&phase<1);q-=n;consumed+=n;produced++;}
  if(q>peak)peak=q;
 }
 assert(q<6000);assert(peak<12000);
 printf("input=%u output=%u per tick; end queue=%u, peak=%u, ratio=%.4f, consumed=%u, rendered=%u\n",in,out,q,peak,ratio,consumed,produced);
}
int main(void){
 float phase=.95f;assert(ds_sync_advance(&phase,1.12f,1)==1&&phase==0);
 simulation(480,480);simulation(480,447);simulation(480,490);
 puts("PASS");return 0;
}
