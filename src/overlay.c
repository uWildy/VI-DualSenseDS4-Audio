/* VI DualSense Audio UI. Separate VISE plugin, ABI 1.4 subset.
   Uses the documented VISE HUD and keyboard registration slots, no DX hooks.
   https://github.com/letilav0/VISE/blob/main/sdk/include/vise.h */
#include "survey_labels.h"
typedef unsigned int U32;typedef int I32;typedef unsigned short U16;typedef unsigned long long U64;typedef void *P;
#ifdef _MSC_VER
#define API __declspec(dllimport)
#define EXPORT __declspec(dllexport)
#else
#define API
#define EXPORT
#endif
#define LOAD(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
#define STORE(p,v) __atomic_store_n((p),(v),__ATOMIC_RELEASE)
API P GetModuleHandleW(const unsigned short*);API P GetProcAddress(P,const char*);
typedef struct{const char*data;U64 len;} Str;
typedef struct{U32 id,generation;} Handle;
typedef struct Draw Draw;
struct Draw{U32 size;P ctx;float width,height;
 void(*rect)(P,float,float,float,float,float,float,float,float,float);
 void(*outline)(P,float,float,float,float,float,float,float,float,float,float);
 void(*line)(P,float,float,float,float,float,float,float,float,float);
 void(*text)(P,float,float,Str,float,float,float,float,float,I32);
 void(*measure)(P,Str,float,float*,float*);
};
typedef struct{U32 size;U16 major,minor;P ctx;
 void(*log)(P,I32,Str);
 I32(*register_tick)(P,void(*)(P,double),P,Handle*);
 I32(*unregister_tick)(P,Handle);
 I32(*cap)(P,Str,I32*);
 P register_ui,unregister_ui,invoke_native,invoke_interface,resolve_native_name,is_menu_open,target_image,subscribe_event,unsubscribe_event,emit_event,register_script,unregister_script,script_wait;
 I32(*register_hud)(P,void(*)(P,const Draw*),P,Handle*);
 I32(*unregister_hud)(P,Handle);
 I32(*register_key)(P,void(*)(P,U32,I32,U32),P,Handle*);
 I32(*unregister_key)(P,Handle);
} Host;
typedef struct{U32 size;U16 major,minor;Str name,version,author;} Info;
_Static_assert(sizeof(Host)==184,"VISE ABI 1.4 size");
_Static_assert(__builtin_offsetof(Host,register_hud)==152,"HUD slot");
_Static_assert(__builtin_offsetof(Host,register_key)==168,"key slot");
_Static_assert(sizeof(Draw)==64,"draw ABI");
typedef U32(*Getter)(U32);typedef U32(*Setter)(U32,U32);typedef U32(*Saver)(void);
typedef const char*(*Namer)(U32);
typedef struct{Getter get;Setter set;Saver save;Namer name;} Audio;
static const Host*host;static Handle hud,key;static U32 opened,page,selected[4],dirty,save_error;
static Str str(const char*s){U64 n=0;while(s[n])n++;return (Str){s,n};}
static void msg(I32 lvl,const char*s){if(host&&host->log)host->log(host->ctx,lvl,str(s));}
static int resolve(Audio*a){P h=GetModuleHandleW(L"VI-DualSenseAudio.dll");if(!h)return 0;a->get=(Getter)GetProcAddress(h,"VI_DS_Get");a->set=(Setter)GetProcAddress(h,"VI_DS_Set");a->save=(Saver)GetProcAddress(h,"VI_DS_Save");a->name=(Namer)GetProcAddress(h,"VI_DS_DeviceName");return a->get&&a->set&&a->save&&a->name&&a->get(0);}
static void save(Audio*a){if(LOAD(&dirty)){U32 ok=a->save();STORE(&save_error,!ok);if(ok)STORE(&dirty,0);}}
/* Audio settings are owned by the existing audio DLL.
   Query only on an overlay hotkey, never from the render/audio thread. */
API U32 GetModuleFileNameW(P,U16*,U32);
API U32 GetPrivateProfileIntW(const U16*,const U16*,I32,const U16*);
static U32 developer,options_loaded;
static void load_options(void){
    if(LOAD(&options_loaded))return;
    P module=GetModuleHandleW(L"VI-DualSenseAudio.dll");
    if(!module)return;
    U16 path[1024];
    U32 n=GetModuleFileNameW(module,path,1024);
    if(!n||n>=1000)return;
    while(n&&path[n-1]!='\\'&&path[n-1]!='/')n--;
    if(!n)return;
    const U16 *name=L"VI-DualSenseAudio.ini";
    while(*name)path[n++]=*name++;
    path[n]=0;
    STORE(&developer,GetPrivateProfileIntW(L"Developer",L"EnableDebug",0,path)==1);
    STORE(&options_loaded,1);
}
enum {PAGE_MAIN, PAGE_FX, PAGE_DEVICE, PAGE_DEBUG, PAGE_COUNT};
enum {NAV_FX=100,NAV_DEVICE,NAV_BACK};
#define ARRAY_LEN(x) ((U32)(sizeof(x)/sizeof((x)[0])))
typedef struct {U32 id;const char *label;} Row;
static const Row main_rows[]={
    {10,"Audio output"},{2,"Volume"},
    {NAV_FX,"Sound effects"},{NAV_DEVICE,"Device"},
    {19,"Reconnect"}
};
static const Row fx_rows[]={
    {3,"Voice clarity"},{4,"Dynamic compression"},
    {NAV_BACK,"Back"}
};
static const Row device_rows[]={
    {13,"Audio device"},{16,"Auto reconnect"},
    {19,"Reconnect / rescan"},{NAV_BACK,"Back"}
};
#define DBG(id,label) {id,label}
static const Row debug_rows[]={
    DBG(24,"Connection preset"),DBG(17,"Latency preset"),DBG(20,"Adaptive audio sync"),
    DBG(18,"Diagnostic marker"),DBG(25,"Trace type"),DBG(26,"Record WAV / trace"),
    DBG(34,"Survey mode"),DBG(35,"Event label (Free)"),DBG(30,"Audio survey"),
    DBG(0,"Save settings"),DBG(NAV_BACK,"Back to main menu")
};
static const Row *rows_for(U32 p,U32 offline,U32 *n){
    if(p==PAGE_DEBUG&&LOAD(&developer)){*n=ARRAY_LEN(debug_rows);return debug_rows;}
    if(p==PAGE_FX){*n=ARRAY_LEN(fx_rows);return fx_rows;}
    if(p==PAGE_DEVICE){*n=ARRAY_LEN(device_rows);return device_rows;}
    *n=ARRAY_LEN(main_rows)-(offline?0:1);return main_rows;
}
static void open_menu(U32 p){
    STORE(&page,p);STORE(&opened,1);
}
static void close_menu(Audio*a,int ready){
    STORE(&opened,0);STORE(&page,PAGE_MAIN);
    if(ready)save(a);
}
static void on_key(P user,U32 vk,I32 down,U32 mod){
    (void)user;
    if(!down||vk==27)return;
    if(!LOAD(&opened)&&(vk<112||vk>135))return;
    Audio a;
    int ready=resolve(&a);
    if(vk==122&&!(mod&8)){
        load_options();
        if((mod&7)==3&&LOAD(&developer)){
            if(LOAD(&opened)&&LOAD(&page)==PAGE_DEBUG)close_menu(&a,ready);
            else open_menu(PAGE_DEBUG);
            return;
        }
        if(!(mod&7)){
            if(LOAD(&opened))close_menu(&a,ready);
            else open_menu(PAGE_MAIN);
            return;
        }
    }
    if(!LOAD(&opened))return;
    if((mod&8)&&(vk==13||vk==8))return;
    U32 pg=LOAD(&page),n;
    if(vk==8){
        if(pg!=PAGE_MAIN)STORE(&page,PAGE_MAIN);
        return;
    }
    const Row* rows=rows_for(pg,ready&&!a.get(5),&n);
    U32 row=LOAD(&selected[pg]);
    if(row>=n){row=0;STORE(&selected[pg],0);if(vk==13||vk==37||vk==39)return;}
    if(vk==38||vk==40){STORE(&selected[pg],(row+(vk==38?n-1:1))%n);return;}
    if(vk!=37&&vk!=39&&vk!=13)return;
    U32 id=rows[row].id;
    if(id==NAV_BACK){if(vk==13||vk==37)STORE(&page,PAGE_MAIN);return;}
    if(id==NAV_FX||id==NAV_DEVICE){
        if(vk==13||(vk==39&&!(mod&8)))STORE(&page,id==NAV_FX?PAGE_FX:PAGE_DEVICE);
        return;
    }
    if(!ready)return;
    if(!id){if(vk==13)save(&a);return;}
    if(id==30){if(vk==13)a.set(30,1);else if(!(mod&8))a.set(30,vk==37?2:3);return;}
    if(id==18||id==19||id==26){if(vk==13)a.set(id,1);return;}
    U32 cur=a.get(id),v=cur;
    if(id==10||id==34||id==24||id==25)v=(cur+(vk==37?2:1))%3;
    else if(id==2){if(vk==37)v=cur>=25?cur-25:0;else if(vk==39)v=cur<=775?cur+25:800;else return;}
    else if(id==13){U32 count=a.get(14)+1;v=(cur+(vk==37?count-1:1))%count;}
    else if(id==35){U32 count=SURVEY_TAG_COUNT-1;v=1+((cur>=1&&cur<=count?cur-1:0)+(vk==37?count-1:1))%count;}
    else if(id==17)v=cur>3?1:(cur+(vk==37?3:1))%4;
    else v=vk==13?!cur:vk==39;
    if(v!=cur&&a.set(id,v)&&id!=34&&id!=35){STORE(&dirty,1);STORE(&save_error,0);}
}
static void text(const Draw*d,float x,float y,const char*s,float scale,float r,float g,float b,I32 align){d->text(d->ctx,x,y,str(s),scale,r,g,b,1,align);}
static void rect(const Draw*d,float x,float y,float w,float h,float r,float g,float b,float a,float round){d->rect(d->ctx,x,y,w,h,r,g,b,a,round);}
static void value_str(char*b,U32 v,char suffix){char tmp[12];U32 n=0,i=0;do{tmp[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)b[i++]=tmp[--n];if(suffix)b[i++]=suffix;b[i]=0;}
static const char* survey_mode_label(U32 mode){return mode==2?"Free":mode==1?"Extended":"Classic";}
static void survey_progress(char*b,U32 phase,U32 mode){value_str(b,phase+1,'/');U32 n=0;while(b[n])n++;value_str(b+n,ds_survey_limit(mode),0);}
/* One screen design, expressed in HUD logical pixels. Text stays in VISE's
   font. Each label is measured independently of its right-hand value. */
typedef struct {const Draw*d;float x,y,s;} Panel;
static float channel(U32 c,U32 shift){return ((c>>shift)&255)*(1.0f/255);}
static void box(const Panel*p,float x,float y,float w,float h,U32 c,float radius){
    float s=p->s;
    rect(p->d,p->x+s*x,p->y+s*y,w*s,h*s,channel(c,16),channel(c,8),channel(c,0),1,radius*s);
}
static void label(const Panel*p,float x,float y,const char*name,float scale,U32 c,I32 align,float maxwidth){
    float s=p->s,sw=0,sh=0;
    if(!name||!*name)return;
    if(p->d->measure){
        p->d->measure(p->d->ctx,str(name),s*scale,&sw,&sh);
        if(sw>s*maxwidth)scale*=s*maxwidth/sw;
    }else{
        U32 len=0;
        for(const unsigned char*t=(const unsigned char*)name;*t;t++)len+=(*t&192)!=128;
        if(len*11*scale>maxwidth)scale=maxwidth/(len*11);
    }
    text(p->d,p->x+x*s,p->y+y*s,name,scale*s,channel(c,16),channel(c,8),channel(c,0),align);
}
static U32 blend(U32 a,U32 b,U32 i,U32 n){
    U32 out=0;
    for(U32 shift=0;shift<24;shift+=8)
        out|=((((a>>shift)&255)*(n-i)+((b>>shift)&255)*i)/n)<<shift;
    return out;
}
static void banner(const Panel*p){
    /* Solid narrow strips avoid requiring textures or a custom renderer. */
    for(U32 i=0;i<80;i++){
        U32 c=i<44?blend(0x662055,0xc3396b,i,44):blend(0xc3396b,0xff936d,i-44,35);
        box(p,6*i,0,i==79?6:6.4f,98,c,0);
    }
    static const unsigned char wave[]={12,16,24,20,19,32,45,38,25,22,18,28,40,52,62,47,30,23,29,25,14};
    for(U32 i=0;i<ARRAY_LEN(wave);i++)box(p,306+7.5f*i,49-wave[i]*.5f,4.5f,wave[i],0xffe6c6,2);
}
static const char* device_value(char*buf,U32 v){
    if(!v)return "Auto";
    buf[0]='#';value_str(buf+1,v,0);return buf;
}
static void device_line(const Panel*p,Audio*a,U32 ready,float y){
    const char*name="";
    if(ready){
        U32 choice=a->get(13);
        name=a->name(choice?choice:a->get(15));
    }
    if(name&&*name){
        /* Windows can return a localized prefix even on the English UI.
           Keep a recognisable ASCII model and the endpoint slot. */
        const char *q=name;
        while(*q&&(*q==' '||(unsigned char)*q>=128||*q=='?'))q++;
        char b[96];U32 j=0;
        b[j++]='#';
        value_str(b+j,a->get(13)?a->get(13):a->get(15),0);
        while(b[j])j++;
        b[j++]=' ';b[j++]=' ';
        U32 first=j;
        while(*q&&j<90){
            unsigned char ch=(unsigned char)*q++;
            if(ch>=32&&ch<127&&ch!='?')b[j++]=(char)ch;
        }
        if(j==first){const char *fallback="DualSense";while(*fallback)b[j++]=*fallback++;}
        b[j]=0;label(p,24,y,b,.91f,0xe5cadb,0,432);
    }else label(p,24,y,"No active device",.91f,0xe5cadb,0,432);
}
static void draw_menu(const Draw*d,Audio*a,U32 ready,U32 pg,U32 state){
    U32 online=ready&&a->get(5),n;
    const Row*rows=rows_for(pg,ready&&!online,&n);
    U32 sel=LOAD(&selected[pg]);if(sel>=n)sel=0;
    float foot=110+n*62+(pg==PAGE_DEVICE?38:0),height=foot+58;
    float s=d->height/1080.0f;
    if(s<.80f)s=.80f;
    if(s>2)s=2;
    if(528*s>d->width)s=d->width/528;
    if((height+32)*s>d->height)s=d->height/(height+32);
    Panel panel={d,24*s,(d->height-height*s)*.20f,s};
    const Panel*p=&panel;
    box(p,0,0,480,height,0x181522,6);
    banner(p);
    const char *title=pg==PAGE_FX?("Sound effects"):
                      pg==PAGE_DEVICE?("Device"):"DualSense Audio";
    label(p,24,16,title,1.52f,0xffffff,0,272);
    const char*status=!ready?("Waiting for audio"):
          LOAD(&save_error)?("Save failed"):
          state>=1&&state<=3?("Audio test running"):
          online?("Connected"):("Disconnected");
    box(p,25,67,10,10,online&&!LOAD(&save_error)?0x89ffd9:0xffe396,5);
    label(p,44,61,status,.98f,0xffffff,0,250);
    for(U32 i=0;i<n;i++){
        float y=110+i*62;
        U32 id=rows[i].id,focus=i==sel;
        U32 ink=focus?0x191327:0xfafafa,accent=focus?0x191327:0xff7996;
        if(focus){
            box(p,0,y+1,480,60,0xfff5ee,0);
            box(p,0,y+1,6,60,0xff7996,0);
        }else if(i&&i!=sel+1)box(p,24,y,432,1,0x373341,0);
        label(p,id==NAV_BACK?49:25,y+19,rows[i].label,1.12f,ink,0,id==2?148:id==10||id==13?218:266);
        char buf[24];
        if(id==NAV_BACK){label(p,24,y+18,"<",1.14f,accent,0,20);continue;}
        if(!ready){label(p,454,y+19,"--",1,accent,2,100);continue;}
        if(id==10||id==13){
            U32 v=a->get(id);
            const char *val=id==13?device_value(buf,v):
                v==0?"DualSense":v==1?("Both"):("Speakers");
            label(p,260,y+18,"<",1.18f,accent,0,18);
            label(p,357,y+19,val,1.10f,accent,1,148);
            label(p,455,y+18,">",1.18f,accent,2,18);
        }else if(id==2){
            U32 v=a->get(2);if(v>800)v=800;
            U32 color=focus?0xdc355f:0xff7996;
            float w=176*v/800.0f;
            box(p,187,y+28,176,6,focus?0xdbc9cc:0x46515d,3);
            if(v)box(p,187,y+28,w,6,color,3);
            box(p,180+w,y+24,14,14,color,7);
            value_str(buf,v,'%');label(p,455,y+19,buf,1.12f,accent,2,76);
        }else if(id==NAV_FX||id==NAV_DEVICE||id==19){
            const char *val="";
            if(id==NAV_FX){
                U32 v=a->get(3)+2*a->get(4);
                val=v==0?("Off"):v==1?("Voice"):v==2?("Compression"):("Both");
            }else if(id==NAV_DEVICE)val=device_value(buf,a->get(13));
            else val="Enter";
            label(p,428,y+20,val,1.0f,focus?ink:0xcbc5d2,2,128);
            label(p,455,y+18,">",1.18f,accent,2,18);
        }else{
            U32 on=a->get(id);
            box(p,404,y+17,50,28,on?(focus?0xe3426a:0xff7996):0x575967,14);
            box(p,on?430:408,y+21,20,20,0xffffff,10);
        }
    }
    if(pg==PAGE_DEVICE){
        device_line(p,a,ready,foot-28);
    }
    box(p,24,foot+3,432,1,0x433d4b,0);
    U32 sub=0xddd4e2;
    label(p,24,foot+21,"Arrows  Adjust",.82f,sub,0,140);
    label(p,190,foot+21,"Enter  Select",.82f,sub,0,122);
    label(p,456,foot+21,pg==PAGE_MAIN?"F11  Close":"Bksp Back  F11 Close",.82f,sub,2,150);
}

static void on_hud(P user,const Draw*d){(void)user;if(!d||d->size<64||!d->rect||!d->text||d->width<320||d->height<250)return;
 if(!LOAD(&opened)&&!LOAD(&developer))return;
 Audio survey={0};int survey_ready=resolve(&survey);U32 state=survey_ready&&LOAD(&developer)?survey.get(30):0;
 if(!LOAD(&opened)){
  if(state==1||state==2){U32 mode=survey.get(34),phase=survey.get(31);if(phase>=ds_survey_limit(mode))return;U32 tag=state==2&&mode==2?survey.get(35):survey.get(36);float sc=d->height/1080.0f;if(sc<0.5f)sc=0.5f;if(590*sc>d->width)sc=d->width/590;
   float x=(d->width-580*sc)/2,y=18*sc;rect(d,x,y,580*sc,64*sc,0.035f,0.045f,0.075f,0.92f,8*sc);char progress[24];survey_progress(progress,phase,mode);text(d,x+14*sc,y+8*sc,progress,0.92f*sc,0.50f,0.80f,1,0);text(d,x+90*sc,y+8*sc,ds_survey_label(tag),0.92f*sc,0.94f,0.96f,1,0);
   if(state==1){char val[16];value_str(val,survey.get(32),'s');text(d,x+14*sc,y+34*sc,mode==2&&phase?"Recording. Debug > Audio survey > Enter":"Recording automatically",0.85f*sc,0.5f,0.8f,1,0);text(d,x+565*sc,y+34*sc,val,0.85f*sc,0.5f,0.8f,1,2);}else text(d,x+14*sc,y+34*sc,mode==2?"Debug > Choose event. Enter start / Right save":"Debug > Audio survey. Enter / Right skip",0.85f*sc,0.5f,0.8f,1,0);
  }return;
 }
 if(!LOAD(&opened))return;
 U32 pg=LOAD(&page),n;
 if(pg!=PAGE_DEBUG||!LOAD(&developer)){
   draw_menu(d,&survey,survey_ready,pg==PAGE_DEBUG?PAGE_MAIN:pg,state);return;
 }
 const Row*rows=rows_for(PAGE_DEBUG,0,&n);
 float rows_end=86.0f+n*38.0f;
 float footer=rows_end+86.0f;
 float h_units=footer+92.0f;
 float sc=d->height/1080.0f;if(sc<0.6f)sc=0.6f;if(sc>1.5f)sc=1.5f;if(610*sc>d->width)sc=d->width/610;if((h_units+24)*sc>d->height)sc=d->height/(h_units+24);
 float w=580*sc,h=h_units*sc,x=15*sc,y=(d->height-h)*0.20f;Audio a=survey;int ready=survey_ready;U32 sel=LOAD(&selected[pg]);
 rect(d,x,y,w,h,0.035f,0.045f,0.075f,0.95f,14*sc);rect(d,x+16*sc,y+16*sc,5*sc,45*sc,0.40f,0.70f,1,1,3*sc);
 text(d,x+34*sc,y+16*sc,"DualSense Audio  /  Debug",1.3f*sc,0.94f,0.96f,1,0);
 text(d,x+34*sc,y+44*sc,!ready?"Audio DLL not ready":a.get(5)?"Audio stream active":"Audio stream inactive",.88f*sc,.7f,.8f,1,0);
 for(U32 i=0;i<n;i++){float yy=y+(86+i*38)*sc;
  if(i==sel)rect(d,x+12*sc,yy,w-24*sc,35*sc,0.14f,0.22f,0.36f,1,7*sc);
  else rect(d,x+12*sc,yy,w-24*sc,35*sc,0.08f,0.10f,0.16f,1,7*sc);
  text(d,x+25*sc,yy+9*sc,rows[i].label,1.0f*sc,0.90f,0.94f,1,0);
  char value[24];const char*v="--";
  if(rows[i].id==NAV_BACK)v="ENTER";
  else if(ready){U32 id=rows[i].id,cur=id?a.get(id):0;
   if(!id)v=LOAD(&save_error)?"ERROR":LOAD(&dirty)?"ENTER":"SAVED";
   else if(id==17)v=cur==0?"20 / 20 ms":cur==1?"40 / 40 ms":cur==2?"60 / 60 ms":cur==3?"80 / full (legacy)":"Custom";
   else if(id==19)v="ENTER";
   else if(id==24)v=cur==1?"< USB >":cur==2?"< Bluetooth >":"< Custom >";
   else if(id==25)v=cur==1?"< Phone >":cur==2?"< GPS >":"< General >";
   else if(id==26)v=cur==1?"STOP (ENTER)":cur==2?"SAVING...":a.get(27)==1?"SAVED / START":a.get(27)==2?"ERROR / RETRY":"START (ENTER)";
   else if(id==34)v=survey_mode_label(cur);
   else if(id==35)v=a.get(34)==2?ds_survey_label(cur):"N/A";
   else if(id==30)v=!a.get(33)?"N/A":cur==1?(a.get(34)==2&&a.get(31)?"STOP (ENTER)":"RUNNING"):cur==2?"NEXT (ENTER)":cur==3?"SAVING...":cur==4?"SAVED / START":cur==5?"ABORT / RETRY":"START (ENTER)";
   else if(id==18){value[0]='#';value_str(value+1,cur,0);v=value;}
   else v=cur?"ON":"OFF";
  }
  float vs=1.0f*sc;
  if(d->measure){float tw=0,th=0;d->measure(d->ctx,str(v),vs,&tw,&th);if(tw>255*sc)vs*=255*sc/tw;}
  text(d,x+w-26*sc,yy+9*sc,v,vs,0.47f,0.79f,1,2);
 }
 if(ready){Panel info={d,x,y,sc};device_line(&info,&a,ready,rows_end+8);
   char val[24];
   text(d,x+18*sc,y+(rows_end+34)*sc,"Queue (ms)",0.82f*sc,0.71f,0.78f,0.88f,0);value_str(val,a.get(21),0);text(d,x+142*sc,y+(rows_end+34)*sc,val,0.86f*sc,0.47f,0.79f,1,2);
   text(d,x+180*sc,y+(rows_end+34)*sc,"Sync (x0.001)",0.82f*sc,0.71f,0.78f,0.88f,0);value_str(val,a.get(22),0);text(d,x+343*sc,y+(rows_end+34)*sc,val,0.86f*sc,0.47f,0.79f,1,2);
   text(d,x+365*sc,y+(rows_end+34)*sc,"Trimmed",0.82f*sc,0.71f,0.78f,0.88f,0);value_str(val,a.get(23),0);text(d,x+w-18*sc,y+(rows_end+34)*sc,val,0.86f*sc,0.47f,0.79f,1,2);
   text(d,x+18*sc,y+(rows_end+54)*sc,"Underrun frames",0.82f*sc,0.71f,0.78f,0.88f,0);value_str(val,a.get(28),0);text(d,x+225*sc,y+(rows_end+54)*sc,val,0.86f*sc,0.47f,0.79f,1,2);
   text(d,x+275*sc,y+(rows_end+54)*sc,"Dropped",0.82f*sc,0.71f,0.78f,0.88f,0);value_str(val,a.get(29),0);text(d,x+w-18*sc,y+(rows_end+54)*sc,val,0.86f*sc,0.47f,0.79f,1,2);
 }
 text(d,x+18*sc,y+footer*sc,"UP / DOWN  select     BKSP  back     F11  save + close",0.85f*sc,0.71f,0.78f,0.88f,0);
 text(d,x+18*sc,y+(footer+20)*sc,"LEFT / RIGHT  adjust     ENTER  action",0.80f*sc,0.71f,0.78f,0.88f,0);
 text(d,x+18*sc,y+(footer+40)*sc,ready&&a.get(34)==2?"Free: Enter start/stop; Right save when ready; Left cancel.":"Survey: Enter start/next; Left cancel; Right skip.",0.76f*sc,0.52f,0.60f,0.73f,0);
 if(state==1||state==2){U32 mode=survey.get(34),phase=survey.get(31);if(phase<ds_survey_limit(mode)){char progress[24],val[16];survey_progress(progress,phase,mode);float yy=y+(footer+64)*sc;text(d,x+18*sc,yy,progress,0.82f*sc,0.5f,0.8f,1,0);text(d,x+90*sc,yy,ds_survey_label(state==2&&mode==2?survey.get(35):survey.get(36)),0.82f*sc,0.5f,0.8f,1,0);value_str(val,survey.get(32),'s');text(d,x+w-18*sc,yy,state==1?val:"READY",0.82f*sc,0.5f,0.8f,1,2);}}

}
EXPORT I32 vise_plugin_init(const Host*h,Info*i){if(!h||!i||h->major!=1||h->minor<4||h->size<sizeof(Host))return 2;
 STORE(&opened,0);STORE(&page,PAGE_MAIN);STORE(&developer,0);STORE(&options_loaded,0);
 host=h;if(!h->register_hud||!h->unregister_hud||!h->register_key||!h->unregister_key)return 3;
 I32 rc=h->register_hud(h->ctx,on_hud,0,&hud);if(rc){msg(3,"DualSense UI: HUD registration failed");return rc;}
 rc=h->register_key(h->ctx,on_key,0,&key);if(rc){h->unregister_hud(h->ctx,hud);msg(3,"DualSense UI: keyboard registration failed");return rc;}
 *i=(Info){sizeof(Info),1,4,str("VI-DualSense-Overlay"),str("0.6.4"),str("VI DualSense Audio")};msg(2,"DualSense UI 0.6.4 registered (ABI 1.4)");return 0;}
EXPORT void vise_plugin_shutdown(const Host*h){if(h!=host)return;STORE(&opened,0);h->unregister_key(h->ctx,key);h->unregister_hud(h->ctx,hud);host=0;}
I32 DllMain(P m,U32 r,P p){(void)m;(void)r;(void)p;return 1;}
int _fltused=0;
