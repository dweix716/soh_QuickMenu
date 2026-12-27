/* Direct page switching. All pages enter at the viewport center. */
typedef struct {
    int count, order[3], target, moving, reflow;
    u32 stamp;
} QM_Orbit;
static QM_Orbit qmRing;
static int QM_ModPage(int v,int n){return n?(v%n+n)%n:0;}
static int QM_TargetPage(void){return qmRing.count?qmRing.order[qmRing.target]:0;}
static int QM_NearestPage(void){return QM_TargetPage();}
static int QM_Turning(void){return qmRing.moving;}
static void QM_RingInit(int map,int music,int keep){
    memset(&qmRing,0,sizeof(qmRing));qmRing.count=1;
    if(map)qmRing.order[qmRing.count++]=1;
    if(music)qmRing.order[qmRing.count++]=2;
    for(int i=0;i<qmRing.count;i++)if(qmRing.order[i]==keep)qmRing.target=i;
}
static void QM_SampleRing(u32 now){
    if(qmRing.moving && (u32)(now-qmRing.stamp)>=180)qmRing.moving=0;
}
static void QM_TurnRing(int delta,u32 now){
    if(qmRing.count<2 || !delta)return;
    qmRing.target=QM_ModPage(qmRing.target+delta,qmRing.count);
    qmRing.stamp=now;qmRing.moving=1;
}
int QuickMenu_PagePose(int id,float* x,float* scale,float* alpha,float* z){
    if(id!=QM_TargetPage())return 0;
    float t=qmRing.moving?QM_Unit((float)(u32)(QuickMenu_NowMs()-qmRing.stamp)/180):1;
    float e=t*t*(3-2*t);
    *x=0;*scale=0.90f+0.10f*e;*alpha=e;*z=1;
    return 1;
}
static void QM_ChangeRing(int map,int music,int visible,u32 now){
    int keep=QM_TargetPage();(void)visible;(void)now;QM_RingInit(map,music,keep);
}
