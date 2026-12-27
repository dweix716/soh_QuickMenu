/* Direct page switching. All pages enter at the viewport center. */
typedef struct {
    int count, order[3], target, previous, moving, reflow;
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
    qmRing.previous=QM_TargetPage();
    qmRing.target=QM_ModPage(qmRing.target+delta,qmRing.count);
    qmRing.stamp=now;qmRing.moving=1;
}
/* Page locations are measured in HUD coordinates, centered on the viewport.
 * With two pages the only rear page sits directly behind the front. */
static float QM_RearX(int id,int front){
    if(qmRing.count<3)return 0.0f;
    if(front==0)return id==1?-55.0f:55.0f;
    if(front==1)return id==0?55.0f:-55.0f;
    return id==0?-55.0f:55.0f;
}
int QuickMenu_PagePose(int id,float* x,float* scale,float* alpha,float* z){
    int front=QM_TargetPage(),present=0;
    for(int i=0;i<qmRing.count;i++)if(qmRing.order[i]==id)present=1;
    if(!present)return 0;
    float t=qmRing.moving?QM_Unit((float)(u32)(QuickMenu_NowMs()-qmRing.stamp)/180):1;
    float e=t*t*(3-2*t);
    float rearX=QM_RearX(id,front);
    if(id==front){
        float start=qmRing.moving?QM_RearX(id,qmRing.previous):0;
        *x=start*(1-e);*scale=.58f+.42f*e;*alpha=e;*z=1;
    }else{
        *x=rearX;*scale=.58f;*alpha=.66f;*z=0;
        if(qmRing.moving && id==qmRing.previous){
            *x=rearX*e;*scale=1-.42f*e;*alpha=.66f+.34f*(1-e);
        }
    }
    return 1;
}
static void QM_ChangeRing(int map,int music,int visible,u32 now){
    int keep=QM_TargetPage();(void)visible;(void)now;QM_RingInit(map,music,keep);
}
