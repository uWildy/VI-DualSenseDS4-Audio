/* Small bounded linear-resampling controller, shared by DLL and host tests. */
static float ds_sync_ratio(float prior, unsigned depth, unsigned target){
    float goal=1.0f+((float)depth-(float)target)/24000.0f;
    if(goal<0.96f)goal=0.96f;
    if(goal>1.12f)goal=1.12f;
    return prior+0.06f*(goal-prior);
}
static unsigned ds_sync_advance(float *phase,float ratio,unsigned left){
    float p=*phase+ratio;unsigned step=(unsigned)p;
    if(step>=left){*phase=0;return left;}
    *phase=p-(float)step;return step;
}
