/* Optional guided observation of existing hooks and validated mixer groups.
   No new patches, route injection, or playback changes. Background snapshots
   are approximate (asynchronous, first channel only). No raw audio saved. */
#include "survey_math.h"
#define SURVEY_KEYS 1024u
typedef struct {U32 key,count;} SurveyRoute;
typedef struct {U32 callbacks,windows,active,peak,channels,last_callbacks;} SurveyGroup;
typedef struct {U32 duration,lookups,unbucketed,invalid_groups,trim,drop,under,queue_peak,skipped,tag;SurveyRoute routes[SURVEY_KEYS];SurveyGroup groups[SURVEY_GROUPS];} SurveyPhase;
static SurveyPhase survey_data[SURVEY_PHASES];
static U32 survey_token,survey_users,survey_epoch,survey_count,survey_used;
static U64 survey_storage,survey_manager,survey_tick_id;
/* state: 0 idle, 1 running, 2 waiting, 3 writing, 4 saved, 5 aborted/error */
static int survey_enter(void){U32 token=LOAD(&survey_token);if(!token)return 0;ADD(&survey_users,1);if(LOAD(&survey_token)==token)return 1;__atomic_sub_fetch(&survey_users,1,__ATOMIC_RELEASE);return 0;}
static void survey_leave(void){__atomic_sub_fetch(&survey_users,1,__ATOMIC_RELEASE);}
static void survey_lookup(U32 selector,U8 flag,I32 group){
 if(!survey_enter())return;
 SurveyPhase*p=&survey_data[LOAD(&survey_phase)];ADD(&p->lookups,1);
 /* Full selector 0..255, exact flag, group -1..255; others counted as overflow. */
 if(selector>255||group< -1||group>=256){ADD(&p->unbucketed,1);survey_leave();return;}
 U32 key=1+selector+((U32)flag<<8)+((U32)(group+1)<<16);U32 start=(key*0x9e3779b9u)>>(32-10);int found=0;
 for(U32 i=0;i<16;i++){SurveyRoute*r=&p->routes[(start+i)&(SURVEY_KEYS-1)];U32 old=LOAD(&r->key);if(!old){U32 e=0;if(__atomic_compare_exchange_n(&r->key,&e,key,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))old=key;else old=e;}if(old==key){ADD(&r->count,1);found=1;break;}}
 if(!found)ADD(&p->unbucketed,1);survey_leave();
}
static void survey_mixer(U64 group){if(!survey_enter())return;SurveyPhase*p=&survey_data[LOAD(&survey_phase)];int idx=ds_group_index(group,LOAD(&survey_storage),LOAD(&survey_count));if(idx>=0)ADD(&p->groups[idx].callbacks,1);else ADD(&p->invalid_groups,1);survey_leave();}
static int survey_layout(U64*m,U64*storage,U32*count){U32 cap=0;*m=manager_now();*storage=0;*count=0;
 return *m&&*m==LOAD(&pad_manager)&&readmem(*m+0x10,&cap,4)&&readmem(*m+0x14,count,4)&&readmem(*m+0x18,storage,8)&&*storage&&*count&&*count<=cap&&cap<=SURVEY_GROUPS&&ds_group_index(LOAD(&pad_group),*storage,*count)==LOAD(&speaker_group_id);
}
static int survey_layout_matches(void){U64 m,s;U32 n;return survey_layout(&m,&s,&n)&&m==survey_manager&&s==LOAD(&survey_storage)&&n==LOAD(&survey_count);}
static void survey_snapshot(SurveyPhase*p){
 /* No direct dereference of an unknown group or its sample pointer. ReadProcessMemory
    fails safely if it is unmapped. This samples just 64 first-channel floats. */
 for(U32 i=0;i<LOAD(&survey_count);i++){SurveyGroup*g=&p->groups[i];U32 cb=LOAD(&g->callbacks);if(cb==g->last_callbacks)continue;g->last_callbacks=cb;U64 addr=LOAD(&survey_storage)+(U64)i*SURVEY_STRIDE,src=0;U32 ch=0;float samples[64];
  if(!readmem(addr+0x7d0,&ch,4)||!ch||ch>8||!readmem(addr+0x670,&src,8)||!src||!readmem(src,samples,sizeof(samples)))continue;
  U32 peak=0;for(U32 j=0;j<64;j++){float v=samples[j];if(!(v>=-16.0f&&v<=16.0f))continue;if(v<0)v=-v;if(v>1)v=1;U32 q=(U32)(v*32767);if(q>peak)peak=q;}
  g->channels=ch;g->windows++;if(peak>=33)g->active++;if(peak>g->peak)g->peak=peak;
 }
}
static int file_phase(P f,U32 i){return file_num(f,i+1,10)&&file_str(f," - ")&&file_str(f,ds_survey_label(survey_data[i].tag));}
static int survey_write(void){W dst[1024];U32 n=0;while(ini_path[n]&&n<1000)n++;while(n&&ini_path[n-1]!='\\'&&ini_path[n-1]!='/')n--;if(n>900)return 0;for(U32 j=0;j<n;j++)dst[j]=ini_path[j];CW prefix=L"VI-DS-autotest-";while(*prefix)dst[n++]=*prefix++;W b[21];U32 k=0;U64 v=survey_tick_id;do{b[k++]=(W)('0'+v%10);v/=10;}while(v);while(k)dst[n++]=b[--k];CW ext=L".txt";while(*ext)dst[n++]=*ext++;dst[n]=0;
 P f=CreateFileW(dst,0x40000000,1,NULL,1,0x80,NULL);if(f==BAD)return 0;
 int ok=file_str(f,"VI DualSense Audio 0.0.14 audio survey\r\nRead-only: all observed selectors at the existing lookup site; no blind rerouting. Group indices session-local. PCM activity is approximate (64 first-channel floats, asynchronous snapshots; not proof of voice). Zero windows = unmeasured.\r\nMode (0=classic 1=extended 2=free): ")&&file_num(f,LOAD(&survey_run_mode),10)&&file_str(f,"\r\nGroup count: ")&&file_num(f,LOAD(&survey_count),10)&&file_str(f,"\r\nPad index: ")&&file_num(f,(U32)LOAD(&speaker_group_id),10)&&file_str(f,"\r\nPhase,Duration_ms,Lookups,Unbucketed,Invalid_group_callbacks,Trimmed,Dropped,Underrun,Peak_queue_ms,Skipped\r\n");
 for(U32 i=0;i<survey_used&&ok;i++){SurveyPhase*p=&survey_data[i];U32 a[]={p->duration,p->lookups,p->unbucketed,p->invalid_groups,p->trim,p->drop,p->under,p->queue_peak,p->skipped};ok=file_phase(f,i);for(U32 j=0;j<9&&ok;j++)ok=file_str(f,",")&&file_num(f,a[j],10);if(ok)ok=file_str(f,"\r\n");}
 ok=ok&&file_str(f,"\r\nPhase,Selector,Flag,Returned_group_plus1 (0=invalid),Count\r\n");
 for(U32 i=0;i<survey_used&&ok;i++)for(U32 j=0;j<SURVEY_KEYS&&ok;j++){SurveyRoute*r=&survey_data[i].routes[j];if(!r->count)continue;U32 key=r->key-1;ok=file_phase(f,i)&&file_str(f,",")&&file_num(f,key&255,10)&&file_str(f,",")&&file_num(f,(key>>8)&255,10)&&file_str(f,",")&&file_num(f,key>>16,10)&&file_str(f,",")&&file_num(f,r->count,10)&&file_str(f,"\r\n");}
 ok=ok&&file_str(f,"\r\nPhase,Group_index,Callbacks,Valid_snapshots,Active_snapshots,Activity_permille,Baseline_activity_permille,Peak_PCM16,Channels\r\n");
 for(U32 i=0;i<survey_used&&ok;i++)for(U32 j=0;j<LOAD(&survey_count)&&ok;j++){SurveyGroup*g=&survey_data[i].groups[j],*base=&survey_data[0].groups[j];if(!g->callbacks&&!base->callbacks)continue;U32 a[]={j,g->callbacks,g->windows,g->active,ds_activity(g->active,g->windows),ds_activity(base->active,base->windows),g->peak,g->channels};ok=file_phase(f,i);for(U32 z=0;z<8&&ok;z++)ok=file_str(f,",")&&file_num(f,a[z],10);if(ok)ok=file_str(f,"\r\n");}
 /* Automatic shortlist, not an identification of sound content. Baseline
    with zero callbacks counts as inactive; baseline with failed reads is unknown. */
 ok=ok&&file_str(f,"\r\nPositive activity changes (up to 8 per phase; minimum 3 valid snapshots, not voice identification)\r\nPhase,Rank,Group_index,Delta_activity_permille,Active_snapshots,Valid_snapshots,Peak_PCM16\r\n");
 for(U32 i=1;i<survey_used&&ok;i++){if(survey_data[i].skipped||survey_data[i].duration<1000)continue;U8 used[SURVEY_GROUPS];zero(used,sizeof(used));for(U32 rank=1;rank<=8&&ok;rank++){I32 best=-1;U32 score=0;
  for(U32 j=0;j<LOAD(&survey_count);j++){SurveyGroup*g=&survey_data[i].groups[j],*base=&survey_data[0].groups[j];if(used[j]||g->windows<3||(base->callbacks&&base->windows<3))continue;U32 a=ds_activity(g->active,g->windows),b=ds_activity(base->active,base->windows);if(a>b&&a-b>score){best=(I32)j;score=a-b;}}
  if(best<0)break;used[best]=1;SurveyGroup*g=&survey_data[i].groups[best];U32 a[]={rank,(U32)best,score,g->active,g->windows,g->peak};ok=file_phase(f,i);for(U32 z=0;z<6&&ok;z++)ok=file_str(f,",")&&file_num(f,a[z],10);if(ok)ok=file_str(f,"\r\n");
 }}
 CloseHandle(f);return ok;
}
static void survey_stop_hooks(void){STORE(&survey_token,0);while(LOAD(&survey_users))Sleep(1);}
/* Free mode: baseline then up to 31 manually labelled, bounded segments.
   Enter ends an active free event; Right in waiting saves the report. */
static void survey_save(void){STORE(&survey_remaining,0);STORE(&survey_state,3);STORE(&survey_state,survey_write()?4:5);}
static U32 survey_worker(P unused){(void)unused;U64 started=0,last_snapshot=0;U32 trim0=0,drop0=0,under0=0;STORE(&survey_available,1);
 for(;;){Sleep(100);U32 cmd=__atomic_exchange_n(&survey_cmd,0,__ATOMIC_ACQ_REL),state=LOAD(&survey_state),phase=LOAD(&survey_phase),mode=LOAD(&survey_run_mode);U64 now=GetTickCount64();
  if((state==1||state==2)&&(cmd==2||!LOAD(&route_on)||!survey_layout_matches())){survey_stop_hooks();STORE(&survey_remaining,0);STORE(&survey_state,5);continue;}
  if(cmd==3&&state==2){
   if(mode==2){survey_save();continue;}
   survey_data[phase].skipped=1;survey_data[phase].tag=phase;survey_used=phase+1;
   if(phase+1<ds_survey_limit(mode)){STORE(&survey_phase,phase+1);STORE(&survey_current_tag,phase+1);}else survey_save();continue;
  }
  /* Do not interpret Enter as both stop and start in one worker iteration. */
  int end_early=cmd==1&&state==1&&mode==2&&phase>0;
  if(cmd==1&&(state==0||state==2||state==4||state==5)){
   if(!LOAD(&route_on)||LOAD(&rec_state)){STORE(&survey_state,5);continue;}
   if(state!=2){survey_stop_hooks();U64 m,s;U32 count;if(!survey_layout(&m,&s,&count)){STORE(&survey_state,5);continue;}
    survey_manager=m;STORE(&survey_storage,s);STORE(&survey_count,count);survey_tick_id=now;zero(survey_data,sizeof(survey_data));survey_used=0;phase=0;mode=LOAD(&survey_mode);STORE(&survey_run_mode,mode);
   }
   if(phase>=ds_survey_limit(mode)){STORE(&survey_state,5);continue;}
   U32 tag=phase==0?0:mode==2?LOAD(&survey_tag):phase;survey_data[phase].tag=tag;survey_used=phase+1;STORE(&survey_current_tag,tag);
   STORE(&survey_phase,phase);started=now;last_snapshot=0;trim0=LOAD(&live_trim);drop0=LOAD(&live_dropped);under0=LOAD(&live_underrun);STORE(&survey_remaining,ds_survey_duration(mode,phase)/1000);STORE(&survey_state,1);if(!++survey_epoch)++survey_epoch;STORE(&survey_token,survey_epoch);state=1;
  }
  if(state==1){SurveyPhase*p=&survey_data[phase];U32 elapsed=(U32)(now-started),duration=ds_survey_duration(mode,phase);U32 q=LOAD(&live_queue_ms);if(q>p->queue_peak)p->queue_peak=q;
   if(now-last_snapshot>=200){survey_snapshot(p);last_snapshot=now;}
   if(elapsed>=duration||end_early){survey_stop_hooks();p->duration=elapsed;p->trim=LOAD(&live_trim)-trim0;p->drop=LOAD(&live_dropped)-drop0;p->under=LOAD(&live_underrun)-under0;STORE(&survey_remaining,0);
    if(phase+1<ds_survey_limit(mode)){STORE(&survey_phase,phase+1);STORE(&survey_current_tag,mode==2?LOAD(&survey_tag):phase+1);STORE(&survey_state,2);}else survey_save();
   }else STORE(&survey_remaining,(duration-elapsed+999)/1000);
  }
 }
 return 0;
}
