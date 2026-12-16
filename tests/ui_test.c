/* Compile with GCC on Linux x86_64 using -mabi=ms -fshort-wchar -ffreestanding
   -mno-red-zone -maccumulate-outgoing-args. No game or audio device needed.
   Define PREVIEW to dump the main HUD commands as a standalone SVG. */
#include "../src/overlay.c"
#define SYS __attribute__((sysv_abi))
SYS extern int printf(const char*,...);
SYS extern void exit(int) __attribute__((noreturn));
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static U32 v[37],writes,saves,fail,devflag,show,labels,disconnected,stats,hd,rd,englishlabels;
static void (*draw_cb)(P,const Draw*);
static void (*input_cb)(P,U32,I32,U32);
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int weq(const U16*a,const U16*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static U32 get(U32 id){CHECK(id<37&&id!=11&&id!=12);return v[id];}
static U32 set(U32 id,U32 value){CHECK(id<37&&id!=11);writes++;v[id]=value;return 1;}
static U32 sv(void){saves++;return !fail;}
static const char*nm(U32 slot){return slot?"Динамики (3- DualSense Wireless Controller)":"";}
static void press(U32 vk);
static I32 tickreg(P p,void(*cb)(P,double),P arg,Handle*h){
 (void)p;(void)cb;(void)arg;(void)h;CHECK(0);return -1;
}
P GetModuleHandleW(const U16*s){CHECK(weq(s,L"VI-DualSenseAudio.dll"));return (P)1;}
U32 GetModuleFileNameW(P m,U16*path,U32 cap){
 CHECK(m==(P)1&&cap>=64);const U16*s=L"C:\\Games\\Vodka\\mods\\VI-DualSenseAudio.dll";
 U32 i=0;while(s[i]){path[i]=s[i];i++;}path[i]=0;return i;
}
U32 GetPrivateProfileIntW(const U16*s,const U16*k,I32 def,const U16*p){
 CHECK(weq(p,L"C:\\Games\\Vodka\\mods\\VI-DualSenseAudio.ini"));
 CHECK(def==0);CHECK(weq(s,L"Developer")&&weq(k,L"EnableDebug"));return devflag;
}
P GetProcAddress(P m,const char*s){
 CHECK(m==(P)1);
 if(eq(s,"VI_DS_Get"))return (P)get;
 if(eq(s,"VI_DS_Set"))return (P)set;
 if(eq(s,"VI_DS_Save"))return (P)sv;
 if(eq(s,"VI_DS_DeviceName"))return (P)nm;
 return 0;
}
static I32 hudreg(P p,void(*cb)(P,const Draw*),P arg,Handle*h){
 CHECK(!p&&!arg);draw_cb=cb;h->id=1;return 0;
}
static I32 keyreg(P p,void(*cb)(P,U32,I32,U32),P arg,Handle*h){
 CHECK(!p&&!arg);input_cb=cb;h->id=2;return 0;
}
static I32 unreg(P p,Handle h){CHECK(!p&&h.id&&h.id<=3);rd++;return 0;}
static void press(U32 vk){input_cb(0,vk,1,0);input_cb(0,vk,0,0);}
static void measure(P c,Str s,float sc,float*w,float*h){
 CHECK(c&&s.data&&s.len);unsigned n=0;
 for(unsigned j=0;j<s.len;j++)n+=((unsigned char)s.data[j]&192)!=128;
 *w=9.4f*n*sc;*h=18*sc;
}
static U32 rgb(float r,float g,float b){
 return ((U32)(255*r+.5f)<<16)|((U32)(255*g+.5f)<<8)|(U32)(255*b+.5f);
}
static void tr(P c,float x,float y,float w,float h,float r,float g,float b,float a,float radius){
 Draw*d=c;
 CHECK(x>=0&&y>=0&&w>0&&h>0&&x+w<=d->width+.01f&&y+h<=d->height+.01f&&a>0&&a<=1);
 hd++;
 if(show)printf("<rect x='%.2f' y='%.2f' width='%.2f' height='%.2f' fill='#%06x' rx='%.2f'/>\n",x,y,w,h,rgb(r,g,b),radius);
}
static void tt(P c,float x,float y,Str s,float sc,float r,float g,float b,float a,I32 align){
 Draw*d=c;float w,h;measure(c,s,sc,&w,&h);
 CHECK(x>=0&&y>=0&&x<=d->width&&y+h<=d->height&&sc>0&&a>0&&align>=0&&align<=2);
 if(page!=PAGE_DEBUG&&opened){float left=x-align*w*.5f;CHECK(left>=-.01f&&left+w<=d->width+.01f);}
 for(U32 i=0;i<s.len;i++)CHECK(s.data[i]>=32&&s.data[i]<=126&&s.data[i]!='?');
 if(eq(s.data,"Audio output")||eq(s.data,"Volume")||eq(s.data,"Sound effects")||eq(s.data,"Device"))labels++;
 if(eq(s.data,"Audio output"))englishlabels++;
 if(eq(s.data,"Подключить снова")||eq(s.data,"Reconnect"))disconnected++;
 if(eq(s.data,"Queue (ms)")||eq(s.data,"Audio survey"))stats++;
 CHECK(!eq(s.data,"Полицейская рация")&&!eq(s.data,"Police scanner"));
 if(show){
    printf("<text x='%.2f' y='%.2f' font-size='%.2f' fill='#%06x' text-anchor='%s' font-weight='%d'>",x,y+sc*15,18*sc,rgb(r,g,b),align==0?"start":align==1?"middle":"end",sc>1.3f?700:400);
    for(U32 i=0;i<s.len;i++){if(s.data[i]=='<')printf("&lt;");else printf("%c",(unsigned char)s.data[i]);}
    printf("</text>\n");
 }
}
static void choose(U32 id){
 U32 n;const Row *r=rows_for(page,!v[5],&n);
 for(U32 i=0;i<n;i++)if(r[i].id==id){selected[page]=i;return;}
 CHECK(0);
}
SYS int main(void){
 Host h={0};h.size=sizeof h;h.major=1;h.minor=4;h.register_tick=tickreg;h.unregister_tick=unreg;h.register_hud=hudreg;h.register_key=keyreg;h.unregister_hud=h.unregister_key=unreg;
 Info info={0};
 CHECK(!vise_plugin_init(&h,&info)&&eq(info.version.data,"0.6.4"));
 Draw d={0};d.size=sizeof d;d.ctx=&d;d.rect=tr;d.text=tt;d.measure=measure;d.width=1920;d.height=1080;
 v[0]=1;v[2]=200;v[5]=1;v[6]=122;v[11]=1;v[14]=2;v[15]=1;v[16]=1;v[33]=1;
 draw_cb(0,&d);CHECK(!hd);input_cb(0,122,1,3);CHECK(!opened);
 press(122);press(9);CHECK(opened&&page==PAGE_MAIN&&!developer);
#ifdef PREVIEW
 show=1;
 printf("<svg xmlns='http://www.w3.org/2000/svg' width='960' height='832' viewBox='24 132.8 480 416' font-family='Inter'>\n");
 draw_cb(0,&d);printf("</svg>\n");return 0;
#endif
 draw_cb(0,&d);CHECK(labels==4&&!stats&&!disconnected);
 press(38);CHECK(selected[0]==3);press(40);press(39);CHECK(v[10]==1);
 press(13);CHECK(v[10]==2);press(39);CHECK(!v[10]);
 press(40);press(39);CHECK(v[2]==225);
 for(U32 i=0;i<40;i++)press(39);
 CHECK(v[2]==800);
 for(U32 i=0;i<40;i++)press(37);
 CHECK(!v[2]);v[2]=200;
 press(40);press(13);CHECK(page==PAGE_FX);press(13);press(40);press(39);CHECK(v[3]&&v[4]);
 press(27);CHECK(opened&&page==PAGE_FX);press(8);CHECK(opened&&page==PAGE_MAIN&&selected[0]==2&&!saves);
 press(40);press(13);CHECK(page==PAGE_DEVICE);press(39);CHECK(v[13]==1);
 press(40);press(13);CHECK(!v[16]);press(40);press(13);CHECK(v[19]==1);
 press(40);press(13);CHECK(page==PAGE_MAIN);
 press(27);CHECK(opened);press(122);CHECK(!opened&&saves==1&&!dirty&&v[11]==1);
 v[11]=0;v[5]=0;press(122);draw_cb(0,&d);CHECK(disconnected==1);
 choose(19);press(13);U32 before=writes;v[5]=1;press(13);CHECK(before==writes&&!v[10]);
 choose(2);press(39);fail=1;press(122);CHECK(dirty&&save_error);
 fail=0;press(122);press(122);CHECK(!dirty&&!save_error&&!v[11]);
 v[6]=123;v[7]=1;press(122);CHECK(opened);
 press(123);input_cb(0,123,1,2);CHECK(opened);
 input_cb(0,122,1,3);CHECK(page==PAGE_MAIN);
 press(122);vise_plugin_shutdown(&h);CHECK(rd==2);
 devflag=1;CHECK(!vise_plugin_init(&h,&info));input_cb(0,122,1,3);
 CHECK(page==PAGE_DEBUG&&opened );choose(30);press(13);CHECK(v[30]==1);
 press(39);CHECK(v[30]==3);press(37);CHECK(v[30]==2);before=writes;input_cb(0,13,1,8);CHECK(writes==before);
 choose(26);press(13);CHECK(v[26]==1);choose(18);press(13);CHECK(v[18]==1);
 v[34]=2;v[31]=1;v[35]=1;v[32]=12;draw_cb(0,&d);CHECK(stats==2);
 press(27);CHECK(page==PAGE_DEBUG);press(8);CHECK(page==PAGE_MAIN);draw_cb(0,&d);CHECK(englishlabels);
 press(122);CHECK(!opened);hd=0;draw_cb(0,&d);CHECK(hd);
 press(122);CHECK(page==PAGE_MAIN);v[30]=0;
 U32 sizes[][2]={{320,250},{640,480},{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160}};
 for(U32 i=0;i<ARRAY_LEN(sizes);i++){
  d.width=sizes[i][0];d.height=sizes[i][1];
  for(U32 up=0;up<2;up++)for(U32 pg=0;pg<PAGE_COUNT;pg++){
    page=pg;v[5]=up;U32 n;rows_for(pg,!up,&n);
    U32 oldsel=selected[pg],oldwrites=writes,oldsaves=saves;
    for(U32 mod=0;mod<16;mod++){
      input_cb(0,27,1,mod);input_cb(0,27,0,mod);
      CHECK(opened&&page==pg&&selected[pg]==oldsel&&writes==oldwrites&&saves==oldsaves);
    }
    for(U32 k=0;k<n;k++){selected[pg]=k;stats=0;draw_cb(0,&d);CHECK(stats==(pg==PAGE_DEBUG?2:0));}
    d.measure=0;draw_cb(0,&d);d.measure=measure;
    v[0]=0;draw_cb(0,&d);v[0]=1;
  }
 }
 vise_plugin_shutdown(&h);CHECK(rd==4&&!v[11]);

 printf("PASS 0.6.4: mock HUD, version, registration, four rows, device recovery, effects, output, gain, save retry, no scanner access, debug opt-in, F11 only, Esc ignored, no tick or pad API, survey, capture, keyboard UI, seven resolutions.\n");
 return 0;
}
