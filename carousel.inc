/* One logical phase for all pages. Positive turns bring the left peer forward.
 * Keep fractional position and velocity when a trigger interrupts a turn. */
typedef struct {
    int count, order[3], target, moving;
    int reflow, valid[3];
    float from[3][4], mix;
    u32 changed;
    u32 stamp;
    float pos, velocity, start, speed, brake, origin, duration, tangent;
} QM_Orbit;
static QM_Orbit qmRing;

static int QM_ModPage(int v,int n){return (v%n+n)%n;}
static int QM_TargetPage(void){return qmRing.order[QM_ModPage(qmRing.target,qmRing.count?qmRing.count:1)];}
static int QM_NearestPage(void){
    return qmRing.order[QM_ModPage((int)floorf(qmRing.pos+0.5f),qmRing.count?qmRing.count:1)];
}
static int QM_Turning(void){return qmRing.reflow || fabsf(qmRing.pos-qmRing.target)>0.095f;}
static void QM_RingInit(int map,int music,int keep){
    QM_Orbit* r=&qmRing;
    memset(r,0,sizeof(*r));r->count=1;
    if(map)r->order[r->count++]=1;
    if(music)r->order[r->count++]=2;
    for(int i=1;i<r->count;i++)if(r->order[i]==keep)r->target=i;
    r->pos=(float)r->target;
}
static void QM_SampleRing(u32 now){
    QM_Orbit* r=&qmRing;
    if(r->reflow){
        float t=QM_Unit((float)(u32)(now-r->changed)/330);
        r->mix=t*t*(3-2*t);
        if(t>=1)r->reflow=0;
    }
    if(!r->moving)return;
    float dt=(float)(u32)(now-r->stamp);
    if(dt<r->brake){
        float t=dt/r->brake;
        r->pos=r->start+r->speed*dt*(1-0.5f*t);
        r->velocity=r->speed*(1-t);return;
    }
    float t=(dt-r->brake)/r->duration,span=r->target-r->origin;
    if(t>=1){
        r->target=QM_ModPage(r->target,r->count);
        r->pos=(float)r->target;r->velocity=0;r->moving=0;return;
    }
    r->pos=r->origin+span*t*t*(3-2*t)+r->tangent*t*(1-t)*(1-t);
    r->velocity=(span*6*t*(1-t)+r->tangent*(1-t)*(1-3*t))/r->duration;
}
static void QM_TurnRing(int delta,u32 now){
    QM_Orbit* r=&qmRing;
    if(r->count<2 || !delta)return;
    QM_SampleRing(now);
    r->target+=delta;
    float dist=r->target-r->pos;
    while(fabsf(dist)>r->count+0.5f){
        r->target+=dist>0?-r->count:r->count;
        dist=r->target-r->pos;
    }
    r->stamp=now;r->start=r->pos;r->speed=r->velocity;
    r->brake=dist*r->speed<0?fminf(54,fabsf(r->speed)*22000):0;
    r->origin=r->start+0.5f*r->speed*r->brake;
    float len=fabsf(r->target-r->origin);
    r->duration=fmaxf(85,fminf(650,(r->count==2?620:540)*sqrtf(fminf(1,len))+fmaxf(0,len-1)*65));
    r->tangent=r->brake?0:copysignf(fminf(fabsf(r->speed)*r->duration,2.8f*len),r->speed);
    r->moving=1;
}
/* x is a fraction of the viewport width, before projection to native HUD coordinates. */
int QuickMenu_PagePose(int id,float* x,float* scale,float* alpha,float* z){
    int n=qmRing.count,i=0;
    while(i<n && qmRing.order[i]!=id)i++;
    if(i==n)return 0;
    float angle=(qmRing.pos-i)*6.28318530718f/n;
    float sine=sinf(angle),c=cosf(angle);
    float d=QM_Unit((1-c)/(n==3?1.5f:2.0f)),depth=d*(2-d);
    float farDepth=n==3?fmaxf(0,-c-0.5f)*2:0;
    float small=n==2?0.80f:(id==0?0.475f:id==1?0.735f:0.86f);
    *x=fabsf(sine)<0.000001f?0:sine*(n==3?470+43*(c+0.5f):435)/1600.0f;
    *scale=1-(1-small)*depth-0.037f*farDepth*farDepth;
    *alpha=1-d*d*(3-2*d)*(id==0?0.65f:0.45f)-0.13f*farDepth*farDepth;
    *z=c;
    if(qmRing.reflow){
        float* f=qmRing.from[id];
        float t=qmRing.mix;
        if(qmRing.valid[id]){
            *x=f[0]+(*x-f[0])*t;
            *scale=f[1]+(*scale-f[1])*t;
            *alpha=f[2]+(*alpha-f[2])*t;
            *z=f[3]+(*z-f[3])*t;
        }else{
            *scale*=0.93f+0.07f*t;
            *alpha*=t;
        }
    }
    return 1;
}

/* Settings may change while the menu is open. Never touch removed map data. */
static void QM_ChangeRing(int map,int music,int visible,u32 now){
    int keep=QM_TargetPage(),valid[3];
    float from[3][4]={{0}};
    if(visible){
        QM_SampleRing(now);
        for(int i=0;i<3;i++){
            float* f=from[i];
            valid[i]=QuickMenu_PagePose(i,f,f+1,f+2,f+3);
        }
    }
    QM_RingInit(map,music,keep);
    if(visible){
        qmRing.reflow=1;qmRing.changed=now;
        memcpy(qmRing.valid,valid,sizeof(valid));
        memcpy(qmRing.from,from,sizeof(from));
    }
}
