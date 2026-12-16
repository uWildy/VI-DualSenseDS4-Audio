#ifndef DS_SURVEY_LABELS_H
#define DS_SURVEY_LABELS_H
/* Shared survey UI/report vocabulary. These are user labels, not game sound IDs. */
#define SURVEY_PHASES 32u
#define SURVEY_CLASSIC_COUNT 5u
#define SURVEY_EXTENDED_COUNT 23u
#define SURVEY_TAG_COUNT 26u
static const char* const ds_survey_tags[SURVEY_TAG_COUNT]={
 "Baseline","Phone UI / ring","Phone voice","GPS voice","Police scanner",
 "Phone notification","Phone camera","Vehicle lock / alarm","Inventory UI","Mission notification",
 "Character switch","Object interaction","Fishing","Billiards","Golf / mini-golf","Basketball",
 "Gym","Arcade / videogame","Racing","Diving","Shooting range","Drone activity","Reload sound",
 "Other A","Other B","Other C"
};
static inline const char* ds_survey_label(unsigned tag){return tag<SURVEY_TAG_COUNT?ds_survey_tags[tag]:"Unknown";}
static inline unsigned ds_survey_limit(unsigned mode){return mode==2?SURVEY_PHASES:mode==1?SURVEY_EXTENDED_COUNT:SURVEY_CLASSIC_COUNT;}
static inline unsigned ds_survey_duration(unsigned mode,unsigned phase){
 static const unsigned ms[]={10000,12000,30000,20000,20000};
 if(phase>=ds_survey_limit(mode))return 0;
 if(!phase)return ms[0];
 if(mode==2)return 60000;
 return phase<SURVEY_CLASSIC_COUNT?ms[phase]:20000;
}
#endif
