/* QuickMenu V1.8: direction 0 up, 1 right, 2 down, 3 left. */
extern void QuickMenu_ClearNativeMapTextures(void);
static int qmMapFocus,qmMapFloor,qmMapSide,qmMapItem,qmPreviousMap,qmMapAvailable,qmSession;
static int qmSaving,qmYes,qmTriggerHeld;
static u32 qmSavedAt;
static int qmAudioOwned;
/* Per logical frame, exactly the same decision that suppresses Play_Update. */
static int qmGameplayPaused;
int QuickMenu_IsGameplayPaused(void){return qmGameplayPaused;}
static int qmOpen, qmPreviousR3, qmDir=-1, qmIndex=-1, qmLastDir=-1, qmLastIndex=-1, qmStick=-1;
static u32 qmRepeatDue;
static int qmRepeatInterval;
/* Session-local selection, separated by save slot. Identity survives list reordering. */
static struct { int valid, slot, type, value, atCenter; } qmMemory[3];
#include <math.h>
/* Real-time staggered transition. Slots are visible ranks, not inventory indices.
 * Direction changes do not restart the transition. Reversal starts from the
 * currently drawn positions; closing retains the world freeze until finished. */
extern u32 QuickMenu_NowMs(void);
static int qmVisible, qmAnimCap[4], qmLayoutKnown, qmReady;
static u32 qmAnimStart;
static int qmAnimDuration, qmAnimDelay, qmAnimStrength;
/* Map fade is independent of the staggered item and center animation. */
static float qmRearFade, qmRearFadeFrom;
static int qmRearReady;
static u32 qmRearReadyElapsed;
static float qmAnimFrom[4][8], qmAnimValue[4][8], qmCenterFrom, qmCenterValue, qmBlurFrom, qmBlurValue;
static int QM_AnimSetting(const char* key,int def,int lo,int hi) {
    int v=CVarGetInteger(key,def);return v<lo?lo:v>hi?hi:v;
}
static float QM_Unit(float v){return v<0?0:v>1?1:v;}
static float QM_Progress(float elapsed,int delay,int duration) {
    if(elapsed<delay)return 0;
    return duration<=0?1:QM_Unit((elapsed-delay)/duration);
}
static float QM_MapSmooth(float t){t=QM_Unit(t);return t*t*(3.0f-2.0f*t);}
/* The ready time is observed, never guessed from a fixed frame delay.
 * Normally finish at entry duration; if the renderer is unusually late,
 * allow a short fade instead of flashing a full-opacity map. */
static float QM_RearMapFadeAt(u32 elapsed,int ready){
    float span,t;
    if(!qmOpen)return qmRearFadeFrom*(1.0f-QM_MapSmooth(QM_Progress((float)elapsed,0,qmAnimDuration)));
    /* Once entry is complete, a floor/cache change must not replay entry. */
    if(qmRearFade>=1.0f)return 1.0f;
    if(!ready){qmRearReady=0;qmRearFadeFrom=0.0f;return 0.0f;}
    if(!qmRearReady){qmRearReady=1;qmRearReadyElapsed=elapsed;}
    span=(float)qmAnimDuration-(float)qmRearReadyElapsed;
    if(span<50.0f)span=50.0f;
    t=(float)(elapsed-qmRearReadyElapsed)/span;
    return qmRearFadeFrom+(1.0f-qmRearFadeFrom)*QM_MapSmooth(t);
}
float QuickMenu_MapFrontAlpha(void){
    if(qmOpen)return qmCenterValue;
    return qmCenterFrom*(1.0f-QM_MapSmooth(QM_Progress((float)(u32)(QuickMenu_NowMs()-qmAnimStart),0,qmAnimDuration)));
}
static void QM_Animate(void) {
    int d,j,done=1,maxCount=0;float elapsed,p,e,exponent,target=(float)qmOpen;
    if(!qmVisible)return;
    elapsed=(float)(u32)(QuickMenu_NowMs()-qmAnimStart);
    for(d=0;d<4;d++)for(j=0;j<8;j++){
        int count=qmAnimCap[d],rank=qmOpen?j:count-1-j;
        if(count>maxCount)maxCount=count;
        if(rank<0)rank=0;
        p=QM_Progress(elapsed,rank*qmAnimDelay,qmAnimDuration);
        exponent=1.08f+(qmAnimStrength/100.0f)*2.1f*j/(count>1?count-1:1);
        if(exponent>3.18f)exponent=3.18f;
        e=qmOpen?1.0f-powf(1.0f-p,exponent):powf(p,exponent);
        qmAnimValue[d][j]=QM_Unit(qmAnimFrom[d][j]+(target-qmAnimFrom[d][j])*e);
        if(j<count && p<1.0f && qmAnimFrom[d][j]!=target)done=0;
    }
    p=QM_Progress(elapsed,0,qmAnimDuration/2);
    qmCenterValue=QM_Unit(qmCenterFrom+(target-qmCenterFrom)*p);
    if(p<1.0f && qmCenterFrom!=target)done=0;
    p=QM_Progress(elapsed,0,qmAnimDuration);
    qmBlurValue=QM_Unit(qmBlurFrom+(target-qmBlurFrom)*p);
    if(p<1.0f && qmBlurFrom!=target)done=0;
    qmReady=qmOpen && (qmReady || (qmLayoutKnown && elapsed*2.0f >= qmAnimDuration+(maxCount>0?maxCount-1:0)*qmAnimDelay));
    if(!qmOpen && done)qmVisible=0;
}
static void QM_AudioPause(int opening){
    if(opening && !qmAudioOwned){func_800F64E0(1);qmAudioOwned=1;}
    else if(!opening && qmAudioOwned){qmAudioOwned=0;func_800F64E0(0);}
}
static void QM_ClearAnimation(void){
    QM_AudioPause(0);
    int d,j;qmOpen=qmVisible=qmLayoutKnown=qmReady=0;qmCenterValue=qmBlurValue=0;qmRearFade=qmRearFadeFrom=0.0f;qmRearReady=0;qmRearReadyElapsed=0;
    for(d=0;d<4;d++){qmAnimCap[d]=0;for(j=0;j<8;j++)qmAnimValue[d][j]=0;}
}
static void QM_Transition(int opening){
    int d,j;
    QM_Animate();
    if(!qmVisible && opening)QM_ClearAnimation();
    QM_AudioPause(opening);
    qmOpen=opening;qmVisible=1;qmReady=0;qmAnimStart=QuickMenu_NowMs();
    qmAnimDuration=opening?300:200;
    qmAnimDelay=qmAnimDuration?40:0;
    if(!opening)qmAnimDelay=(qmAnimDelay*65+50)/100;
    qmAnimStrength=65;
    for(d=0;d<4;d++)for(j=0;j<8;j++)qmAnimFrom[d][j]=qmAnimValue[d][j];
    qmCenterFrom=qmCenterValue;qmBlurFrom=qmBlurValue;
    qmRearFadeFrom=qmRearFade;qmRearReady=0;qmRearReadyElapsed=0;
    QM_Animate();
}
int QuickMenu_IsVisible(void){return qmVisible;}
void QuickMenu_SetVisibleCount(int d,int count){if(d>=0 && d<4 && qmOpen)qmAnimCap[d]=count<0?0:count>8?8:count;}
void QuickMenu_LayoutComplete(void){qmLayoutKnown=1;}
float QuickMenu_GetAnimation(int d,int rank){return d>=0 && d<4 && rank>=0 && rank<8?qmAnimValue[d][rank]:0;}
float QuickMenu_GetCenterAnimation(void){return qmCenterValue;}

static int qmCount[4];
static struct { int item, slot, type, value; } qmEntries[4][32];
/* Feedback is keyed by equipment identity or inventory slot, never screen rank. */
static u32 qmEquipPulse[4][4],qmBindPulse[32];
static unsigned char qmEquipPulseValid[4][4],qmBindPulseValid[32];
static void QM_ClearFeedback(void){
    memset(qmEquipPulseValid,0,sizeof(qmEquipPulseValid));
    memset(qmBindPulseValid,0,sizeof(qmBindPulseValid));
}
static float QM_Feedback(u32 start,int valid){
    u32 elapsed=QuickMenu_NowMs()-start;float t;
    if(!valid || elapsed>=250u)return 0.0f;
    t=elapsed/250.0f;
    return t<0.3f?t/0.3f:1.0f-(t-0.3f)/0.7f;
}
float QuickMenu_GetEquipFeedback(int d,int n){
    int t,v;
    if(d<0 || d>=4 || n<0 || n>=qmCount[d])return 0;
    t=qmEntries[d][n].type;v=qmEntries[d][n].value;
    if(t<0 || t>=4 || v<1 || v>3)return 0;
    return QM_Feedback(qmEquipPulse[t][v],qmEquipPulseValid[t][v]);
}
float QuickMenu_GetCenterEquipFeedback(void){return QuickMenu_GetEquipFeedback(qmLastDir,qmLastIndex);}
float QuickMenu_GetBindFeedback(int slot){
    if(slot<0 || slot>=32)return 0;
    return QM_Feedback(qmBindPulse[slot],qmBindPulseValid[slot]);
}
static void QM_Add(int d,int item,int slot,int type,int value) {
    int n=qmCount[d]; if(n>=32)return;
    qmEntries[d][n].item=item; qmEntries[d][n].slot=slot; qmEntries[d][n].type=type; qmEntries[d][n].value=value; qmCount[d]++;
}
/* The broken knife shares equipment value 3 with the intact blade. */
static int QM_EquipmentItem(int type,int value) {
    int item=ITEM_SWORD_KOKIRI+type*3+value-1;
    if(item==ITEM_SWORD_BGS && !gSaveContext.bgsFlag &&
       CHECK_OWNED_EQUIP_ALT(EQUIP_TYPE_SWORD,EQUIP_INV_SWORD_BROKENGIANTKNIFE))
        return ITEM_SWORD_KNIFE;
    return item;
}
static void QM_Refresh(void) {
    static const int rightSlots[]={SLOT_STICK,SLOT_SLINGSHOT,SLOT_BOOMERANG,SLOT_BOW,SLOT_BOMB,SLOT_BOMBCHU,SLOT_HOOKSHOT,SLOT_NUT,SLOT_HAMMER,SLOT_BEAN,SLOT_BOTTLE_1,SLOT_BOTTLE_2,SLOT_BOTTLE_3,SLOT_BOTTLE_4,SLOT_TRADE_ADULT};
    static const int leftSlots[]={SLOT_DINS_FIRE,SLOT_FARORES_WIND,SLOT_NAYRUS_LOVE};
    int t,v,s,item,d,i; for(d=0;d<4;d++)qmCount[d]=0;
    for(t=0;t<4;t++)for(v=1;v<=3;v++) {
        if(t==EQUIP_TYPE_BOOTS && v==1 && !LINK_IS_ADULT)continue;
        if((CHECK_OWNED_EQUIP(t,v-1) || (t==EQUIP_TYPE_BOOTS && v==1 && LINK_IS_ADULT)) && CHECK_AGE_REQ_EQUIP(t,v))
            QM_Add(t==EQUIP_TYPE_BOOTS?3:t==EQUIP_TYPE_TUNIC?2:0,QM_EquipmentItem(t,v),-1,t,v);
    }
    for(i=0;i<ARRAY_COUNT(rightSlots);i++) {
        s=rightSlots[i];item=gSaveContext.inventory.items[s];
        if(s==SLOT_TRADE_ADULT && (item<ITEM_POCKET_EGG || item>ITEM_CLAIM_CHECK))continue;
        if(item!=ITEM_NONE && CHECK_AGE_REQ_SLOT(s))QM_Add(1,item,s,-1,0);
    }
    item=gSaveContext.inventory.items[SLOT_TRADE_CHILD];
    if(item>=ITEM_WEIRD_EGG && item<=ITEM_MASK_TRUTH && CHECK_AGE_REQ_SLOT(SLOT_TRADE_CHILD))QM_Add(3,item,SLOT_TRADE_CHILD,-1,0);
    if(gSaveContext.inventory.items[SLOT_LENS]==ITEM_LENS && CHECK_AGE_REQ_SLOT(SLOT_LENS))QM_Add(3,ITEM_LENS,SLOT_LENS,-1,0);
    for(i=0;i<ARRAY_COUNT(leftSlots);i++) {
        s=leftSlots[i];item=gSaveContext.inventory.items[s];
        if(item!=ITEM_NONE && CHECK_AGE_REQ_SLOT(s))QM_Add(3,item,s,-1,0);
    }
    item=gSaveContext.inventory.items[SLOT_OCARINA];
    if((item==ITEM_OCARINA_FAIRY || item==ITEM_OCARINA_TIME) && CHECK_AGE_REQ_SLOT(SLOT_OCARINA))QM_Add(3,item,SLOT_OCARINA,-1,0);
}
static void QM_Remember(void) {
    int f=gSaveContext.fileNum,d=qmLastDir,n=qmLastIndex;
    if(f<0 || f>=ARRAY_COUNT(qmMemory) || d<0 || n<0 || n>=qmCount[d])return;
    qmMemory[f].valid=1;
    qmMemory[f].slot=qmEntries[d][n].slot;
    qmMemory[f].type=qmEntries[d][n].type;
    qmMemory[f].value=qmEntries[d][n].value;
    qmMemory[f].atCenter=qmDir<0;
}
static void QM_Restore(void) {
    int f=gSaveContext.fileNum,d,n;
    qmDir=qmIndex=qmLastDir=qmLastIndex=-1;
    if(f<0 || f>=ARRAY_COUNT(qmMemory) || !qmMemory[f].valid)return;
    for(d=0;d<4;d++)for(n=0;n<qmCount[d];n++) {
        if(qmEntries[d][n].slot==qmMemory[f].slot && qmEntries[d][n].type==qmMemory[f].type && qmEntries[d][n].value==qmMemory[f].value) {
            qmLastDir=d;qmLastIndex=n;
            if(!qmMemory[f].atCenter){qmDir=d;qmIndex=n;}
            return;
        }
    }
}
/* V0.7 axes: negative side is reversed, positive side retains inventory order.
 * Input changes the logical selection immediately; visual scrolling is separate. */
static int qmScrollMode,qmWrapMode,qmAxis;
static int qmAxisTarget[2];
static float qmAxisFrom[2];
static u32 qmAxisStart[2];
static int qmAxisDuration[2];
/* 0: discrete ease, 1: continuous time-based track, 2: release settle. */
static int qmAxisMotion[2],qmAxisHeldDir=-1;
static float qmAxisSpeed[2],qmAxisCorrection[2],qmAxisCorrectionSlope[2];
static int QM_RepeatMs(void){int v=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.RepeatMs"),125,50,500);return ((v+2)/5)*5;}
/* One source of truth: 50–500ms repeat => 100–1000ms transition. */
static int QM_ScrollDurationMs(int interval){return interval*2;}

static struct { int valid,slot,type,value; } qmAxisMemory[3][2];
static int QM_AxisNegative(int a){return a==0?3:0;}
static int QM_AxisPositive(int a){return a==0?1:2;}
int QuickMenu_AxisCount(int a){return qmCount[QM_AxisNegative(a)]+qmCount[QM_AxisPositive(a)];}
static int QM_AxisMod(int k,int count){int r=k%count;return r<0?r+count:r;}
int QuickMenu_AxisEntry(int a,int k,int* d,int* n){
    int count=QuickMenu_AxisCount(a),neg=QM_AxisNegative(a),split=qmCount[neg];
    if(count<=0)return 0;
    if(qmWrapMode)k=QM_AxisMod(k,count);
    if(k<0 || k>=count)return 0;
    if(k<split){*d=neg;*n=split-1-k;}else{*d=QM_AxisPositive(a);*n=k-split;}
    return 1;
}
static int QM_AxisIndex(int d,int n){return d==0 || d==3?qmCount[d]-1-n:qmCount[(d+2)%4]+n;}
int QuickMenu_ScrollMode(void){return qmScrollMode;}
int QuickMenu_WrapMode(void){return qmWrapMode;}
int QuickMenu_ActiveAxis(void){return qmAxis;}
int QuickMenu_AxisTarget(int a){return qmAxisTarget[a];}
/* Sample a retargeted segment in slots/ms. Preserve the incoming derivative
 * and the original endpoint/deadline. A reversal gets a short braking arc
 * within that deadline, capped at 0.035 slots of forward travel. */
float QuickMenu_Join(float from,float target,float speed,float duration,float t,float* velocity){
    float delta=target-from,inv=1.0f-t;
    *velocity=0.0f;
    if(duration<=0.0f || t>=1.0f)return target;
    if(t<=0.0f){*velocity=speed;return from;}
    if(speed*delta<=0.0f && speed!=0.0f){
        float brake=0.070f/fabsf(speed);
        if(brake>duration*0.10f)brake=duration*0.10f;
        float elapsed=t*duration;
        if(elapsed<brake){
            *velocity=speed*(1.0f-elapsed/brake);
            return from+speed*elapsed*(1.0f-0.5f*elapsed/brake);
        }
        from+=0.5f*speed*brake;
        delta=target-from;duration-=brake;
        t=(elapsed-brake)/duration;inv=1.0f-t;speed=0.0f;
    }
    /* Very short remaining distance: time-warp the cubic instead of
     * clipping the initial velocity or overshooting the selected slot. */
    if(delta!=0.0f && fabsf(speed)*duration>3.0f*fabsf(delta)){
        float k=speed*duration/(3.0f*delta),den=1.0f+(k-1.0f)*t;
        float u=inv/den;
        *velocity=speed*u*u/(den*den);
        return target-delta*u*u*u;
    }
    *velocity=delta*6.0f*t*inv/duration+speed*inv*(1.0f-3.0f*t);
    return from+delta*t*t*(3.0f-2.0f*t)+speed*duration*t*inv*inv;
}
/* Continuous motion is anchored once per held direction. Repeated input only
 * advances the logical target; it never restarts the visual velocity curve. */
static float QM_AxisSample(int a,u32 now,float* velocity){
    float elapsed=(float)(u32)(now-qmAxisStart[a]),duration=(float)qmAxisDuration[a];
    float t=duration<=0?1.0f:QM_Unit(elapsed/duration),inv=1.0f-t;
    float from=qmAxisFrom[a],target=(float)qmAxisTarget[a],p,v=0.0f;
    if(qmAxisMotion[a]==1){
        float correction=qmAxisCorrection[a]*(1.0f+2.0f*t)*inv*inv+qmAxisCorrectionSlope[a]*duration*t*inv*inv;
        p=from+qmAxisSpeed[a]*elapsed+correction;
        v=qmAxisSpeed[a];
        if(t<1.0f && duration>0.0f)v+=qmAxisCorrection[a]*6.0f*t*(t-1.0f)/duration+qmAxisCorrectionSlope[a]*(1.0f-4.0f*t+3.0f*t*t);
        /* Never visually advance beyond a committed selection, even on a stalled input tick. */
        if((qmAxisSpeed[a]>0.0f && p>=target)||(qmAxisSpeed[a]<0.0f && p<=target)){p=target;v=0.0f;}
    }else if(qmAxisMotion[a]==2){
        p=QuickMenu_Join(from,target,qmAxisSpeed[a],duration,t,&v);
    }else{
        p=from+(target-from)*(1.0f-inv*inv*inv);
        if(t<1.0f && duration>0.0f)v=3.0f*(target-from)*inv*inv/duration;
    }
    if(velocity)*velocity=v;
    return p;
}
float QuickMenu_AxisPosition(int a,u32 now,float* speed){return QM_AxisSample(a,now,speed);}
static void QM_AxisSettle(int a,u32 now,int interval){
    float speed,current=QM_AxisSample(a,now,&speed),remaining=qmAxisTarget[a]-current;
    int duration=QM_ScrollDurationMs(interval);
    if(fabsf(remaining)<0.0001f){current=(float)qmAxisTarget[a];duration=0;speed=0.0f;}
    qmAxisFrom[a]=current;qmAxisSpeed[a]=speed;qmAxisStart[a]=now;qmAxisDuration[a]=duration;qmAxisMotion[a]=2;
}
static void QM_AxisRelease(u32 now,int interval){
    if(qmAxisHeldDir>=0){int a=qmAxisHeldDir%2?0:1;if(qmAxisMotion[a]==1)QM_AxisSettle(a,now,interval);}
    qmAxisHeldDir=-1;
}
static void QM_AxisSelect(void){
    int d,n;
    if(QuickMenu_AxisEntry(qmAxis,qmAxisTarget[qmAxis],&d,&n)){
        qmDir=qmLastDir=d;qmIndex=qmLastIndex=n;
    }else qmDir=qmIndex=qmLastDir=qmLastIndex=-1;
}
static void QM_AxisRemember(int a){
    int f=gSaveContext.fileNum,d,n;
    if(f<0 || f>=3 || !QuickMenu_AxisEntry(a,qmAxisTarget[a],&d,&n))return;
    qmAxisMemory[f][a].valid=1;
    qmAxisMemory[f][a].slot=qmEntries[d][n].slot;
    qmAxisMemory[f][a].type=qmEntries[d][n].type;
    qmAxisMemory[f][a].value=qmEntries[d][n].value;
}
/* 0 = horizontal focus, 1 = vertical. Reversals resume at the sampled position. */
static u32 qmSwapStart,qmSwapDuration;
static float qmSwapFrom,qmSwapVelocity;
static int qmSwapEntry;
static float QM_SwapSample(u32 now,float* velocity){
    float t=qmSwapDuration?QM_Unit((float)(u32)(now-qmSwapStart)/qmSwapDuration):1.0f;
    return QM_Unit(QuickMenu_Join(qmSwapFrom,(float)qmAxis,qmSwapVelocity,
                                (float)qmSwapDuration,t,velocity));
}
float QuickMenu_AxisBlend(u32 now,int* entry){
    float velocity;
    if(entry)*entry=qmSwapEntry;
    return QM_SwapSample(now,&velocity);
}
/* A turn can interrupt a previous transfer before the old icon is back
 * in its row. Preserve each item's share of the diagonal displacement.
 * Slots are normalized, so wrap/rebase never changes the owner. */
static float qmTransfer[2][64];
static float QM_TransferProgress(u32 now){
    float t=qmSwapDuration?QM_Unit((float)(u32)(now-qmSwapStart)/qmSwapDuration):1.0f;
    return t*t*(3.0f-2.0f*t);
}
float QuickMenu_TransferShare(int a,int k,u32 now){
    int count=QuickMenu_AxisCount(a);
    if(!count || k<0 || k>=count)return 0.0f;
    if(a==qmAxis)return qmTransfer[a][k];
    float owner=k==QM_AxisMod(qmAxisTarget[a],count)?1.0f:0.0f;
    return qmTransfer[a][k]+(owner-qmTransfer[a][k])*QM_TransferProgress(now);
}
static void QM_CaptureTransfer(u32 now){
    int a,k;
    for(a=0;a<2;a++){
        for(k=0;k<QuickMenu_AxisCount(a);k++){
            qmTransfer[a][k]=QuickMenu_TransferShare(a,k,now);
        }
    }
}
static int QM_AxisNext(int index,int delta,int switching,int count,int wrap){
    if(count<=1 || (switching && delta<0))return index;
    if(!wrap && (index+delta<0 || index+delta>=count))return index;
    return index+delta;
}
static void QM_AxisInit(void){
    int a,k,d,n,f=gSaveContext.fileNum;
    qmAxis=qmLastDir>=0?(qmLastDir%2?0:1):0;
    for(a=0;a<2;a++){
        int count=QuickMenu_AxisCount(a),split=qmCount[QM_AxisNegative(a)];
        qmAxisTarget[a]=split<count?split:(count>0?count-1:0);
        if(f>=0 && f<3 && qmAxisMemory[f][a].valid)for(k=0;k<count;k++){
            if(QuickMenu_AxisEntry(a,k,&d,&n) && qmEntries[d][n].slot==qmAxisMemory[f][a].slot &&
                qmEntries[d][n].type==qmAxisMemory[f][a].type && qmEntries[d][n].value==qmAxisMemory[f][a].value){qmAxisTarget[a]=k;break;}
        }
        if(a==qmAxis && qmLastDir>=0)qmAxisTarget[a]=QM_AxisIndex(qmLastDir,qmLastIndex);
        qmAxisFrom[a]=(float)qmAxisTarget[a];qmAxisDuration[a]=0;qmAxisMotion[a]=0;qmAxisSpeed[a]=0.0f;
    }
    qmAxisHeldDir=-1;
    if(!QuickMenu_AxisCount(qmAxis))qmAxis=1-qmAxis;
    for(a=0;a<2;a++)for(k=0;k<64;k++)
        qmTransfer[a][k]=(k==qmAxisTarget[a])?1.0f:0.0f;
    qmSwapDuration=0;qmSwapVelocity=0;qmSwapFrom=(float)qmAxis;qmSwapEntry=qmAxisTarget[qmAxis];
    QM_AxisSelect();
}
static void QM_AxisMove(int d,u32 now,int interval,int repeat){
    int a=d%2?0:1,delta=d==1 || d==2?1:-1,count=QuickMenu_AxisCount(a),next;
    float current,speed;
    if(!count)return;
    current=QM_AxisSample(a,now,&speed);
    /* Rebase both the logical target and the entire visual track. */
    if(qmWrapMode && (qmAxisTarget[a]>count*4 || qmAxisTarget[a]<-count*4)){
        /* The render key contains cycle parity. Rebase by an even
         * number of laps in either direction so the entire row keeps its history. */
        int normalized=QM_AxisMod(qmAxisTarget[a],2*count),shift=normalized-qmAxisTarget[a];
        current+=(float)shift;qmAxisFrom[a]+=(float)shift;qmAxisTarget[a]=normalized;
    }
    if(a!=qmAxis){
        QM_CaptureTransfer(now);
        /* At a completed switch this axis has no visible bubble left.
         * Its next departure starts with the current selection. */
        if((u32)(now-qmSwapStart)>=qmSwapDuration){
            int k,total=QuickMenu_AxisCount(qmAxis);
            for(k=0;k<total;k++)
                qmTransfer[qmAxis][k]=(k==QM_AxisMod(qmAxisTarget[qmAxis],total))?1.0f:0.0f;
        }
        qmSwapFrom=QM_SwapSample(now,&qmSwapVelocity);
        qmSwapStart=now;qmSwapDuration=QM_ScrollDurationMs(interval);
        qmSwapEntry=qmAxisTarget[a];
        /* A discrete track keeps its original deadline. A held track
         * must settle once, without snapping to its logical target. */
        if(qmAxisMotion[qmAxis]==1)QM_AxisSettle(qmAxis,now,interval);
    }
    next=QM_AxisNext(qmAxisTarget[a],delta,a!=qmAxis,count,qmWrapMode);
    if(next!=qmAxisTarget[a]){
        qmAxisTarget[a]=next;
        if(!qmWrapMode && (next==0 || next==count-1) && repeat){
            qmAxisFrom[a]=current;qmAxisSpeed[a]=speed;qmAxisStart[a]=now;
            qmAxisDuration[a]=QM_ScrollDurationMs(interval);qmAxisMotion[a]=2;
        }else if(repeat){
            if(qmAxisMotion[a]!=1 || qmAxisHeldDir!=d || speed==0.0f || fabsf(qmAxisSpeed[a]-(float)delta/interval)>0.000001f){
                /* The nominal line trails committed selections by half a step at the next deadline.
                 * This absorbs 20 Hz input quantization (100/150 ms at 125 ms).
                 * Hermite correction joins the line without a position jump. */
                float late=(float)(u32)(now-(qmRepeatDue-(u32)interval));
                if(late>interval)late=0.0f;
                qmAxisSpeed[a]=(float)delta/interval;
                qmAxisFrom[a]=next-delta*(1.5f-late/interval);
                qmAxisCorrection[a]=current-qmAxisFrom[a];
                qmAxisCorrectionSlope[a]=speed-qmAxisSpeed[a];
                qmAxisStart[a]=now;qmAxisDuration[a]=QM_ScrollDurationMs(interval);qmAxisMotion[a]=1;
            }
        }else{
            qmAxisFrom[a]=current;qmAxisStart[a]=now;qmAxisDuration[a]=QM_ScrollDurationMs(interval);
            qmAxisSpeed[a]=speed;
            qmAxisMotion[a]=fabsf(speed)>0.000001f?2:0;
        }
    }else if(qmAxisMotion[a]==1){QM_AxisSettle(a,now,interval);}
    qmAxisHeldDir=d;qmAxis=a;QM_AxisSelect();QM_AxisRemember(a);
}
/* Same A-button policy as KaleidoScope, including the Master Sword fallback. */
static int QM_EquipChoice(int type,int value){
    if(!CVarGetInteger(CVAR_ENHANCEMENT("EquipmentCanBeRemoved"),0) ||
       CUR_EQUIP_VALUE(type)!=value)return value;
    switch(type){
        case EQUIP_TYPE_SHIELD:return EQUIP_VALUE_SHIELD_NONE;
        case EQUIP_TYPE_TUNIC:return EQUIP_VALUE_TUNIC_KOKIRI;
        case EQUIP_TYPE_BOOTS:return EQUIP_VALUE_BOOTS_KOKIRI;
        case EQUIP_TYPE_SWORD:{
            int mode=CVarGetInteger(CVAR_ENHANCEMENT("SwordToggle"),SWORD_TOGGLE_NONE);
            if(mode==SWORD_TOGGLE_BOTH_AGES || (mode==SWORD_TOGGLE_CHILD && LINK_IS_CHILD))
                return EQUIP_VALUE_SWORD_NONE;
            if(value==EQUIP_VALUE_SWORD_BIGGORON && CHECK_OWNED_EQUIP(EQUIP_TYPE_SWORD,EQUIP_INV_SWORD_MASTER))
                return EQUIP_VALUE_SWORD_MASTER;
            break;
        }
    }
    return value;
}
int QuickMenu_CanConfirm(void);
static void QM_Confirm(PlayState* play,int key) {
    int d=qmLastDir,n=qmLastIndex,item,slot,type,value,i,same;
    if(d<0 || n<0 || n>=qmCount[d])return;
    item=qmEntries[d][n].item;slot=qmEntries[d][n].slot;type=qmEntries[d][n].type;value=qmEntries[d][n].value;
    if(type>=0) {
        if(key!=-1)return;
        value=QM_EquipChoice(type,value);
        Inventory_ChangeEquipment(type,value);
        if(type==EQUIP_TYPE_SWORD) {
            if(value==EQUIP_VALUE_SWORD_NONE){
                gSaveContext.equips.buttonItems[0]=ITEM_NONE;
                Flags_SetInfTable(INFTABLE_SWORDLESS);
            }else{
                item=QM_EquipmentItem(type,value);
                gSaveContext.equips.buttonItems[0]=item;
                Flags_UnsetInfTable(INFTABLE_SWORDLESS);
                if(item==ITEM_SWORD_BGS && gSaveContext.bgsFlag)gSaveContext.swordHealth=8;
            }
            Interface_LoadItemIcon1(play,0);
        }
        Player_SetEquipmentData(play,GET_PLAYER(play));
        if(type<4 && value>=1 && value<=3 && CUR_EQUIP_VALUE(type)==value){
            qmEquipPulse[type][value]=QuickMenu_NowMs();qmEquipPulseValid[type][value]=1;
        }
    } else {
        if(key<0 || key>=ARRAY_COUNT(gSaveContext.equips.cButtonSlots))return;
        same=gSaveContext.equips.buttonItems[key+1]!=ITEM_NONE && gSaveContext.equips.cButtonSlots[key]==slot;
        for(i=0;i<ARRAY_COUNT(gSaveContext.equips.cButtonSlots);i++) {
            if(gSaveContext.equips.cButtonSlots[i]==slot) {
                gSaveContext.equips.buttonItems[i+1]=ITEM_NONE;gSaveContext.equips.cButtonSlots[i]=SLOT_NONE;
            }
        }
        if(slot>=0 && slot<32)qmBindPulseValid[slot]=0;
        if(!same){gSaveContext.equips.buttonItems[key+1]=item;gSaveContext.equips.cButtonSlots[key]=slot;Interface_LoadItemIcon1(play,key+1);
            if(slot>=0 && slot<32){qmBindPulse[slot]=QuickMenu_NowMs();qmBindPulseValid[slot]=1;}
        }
    }
    Audio_PlaySoundGeneral(NA_SE_SY_DECIDE,&gSfxDefaultPos,4,&gSfxDefaultFreqAndVolScale,&gSfxDefaultFreqAndVolScale,&gSfxDefaultReverb);
}
static void QM_Sound(u16 id) {
    Audio_PlaySoundGeneral(id,&gSfxDefaultPos,4,&gSfxDefaultFreqAndVolScale,&gSfxDefaultFreqAndVolScale,&gSfxDefaultReverb);
}
static void QM_Move(int d) {
    if(qmDir<0){if(!qmCount[d])return;qmDir=d;qmIndex=0;}
    else if(d==qmDir){if(qmIndex+1<qmCount[d])qmIndex++;}
    else if(d==(qmDir+2)%4){if(qmIndex==0){qmDir=-1;qmIndex=-1;return;}qmIndex--;}
    else {if(!qmCount[d])return;qmDir=d;qmIndex=0;}
    qmLastDir=qmDir;qmLastIndex=qmIndex;
}
/* Deadline-based repeat: keep fractional logic-tick remainder, never burst. */
static int QM_RepeatMove(int d, u32 now, int interval) {
    int move=0;
    if(interval<50)interval=50;
    if(interval>500)interval=500;
    interval=((interval+2)/5)*5;
    if(d<0){qmStick=-1;qmRepeatInterval=0;return 0;}
    if(d!=qmStick){qmRepeatDue=now+(u32)interval;move=1;}
    else if(interval!=qmRepeatInterval){qmRepeatDue=now+(u32)interval;}
    else if((u32)(now-qmRepeatDue)<0x80000000u){
        u32 late=now-qmRepeatDue;
        qmRepeatDue+=(late/(u32)interval+1u)*(u32)interval;
        move=1;
    }
    qmStick=d;qmRepeatInterval=interval;
    return move;
}
/* Independent map state: never modify pauseCtx or R_MAP_TEX_INDEX. */
int QuickMenu_MapAvailable(void){return qmMapAvailable;}
int QuickMenu_MapFocus(void){return qmMapFocus;}
int QuickMenu_MapFloor(void){return qmMapFloor;}
int QuickMenu_MapSide(void){return qmMapSide;}
int QuickMenu_MapItem(void){return qmMapItem;}
int QuickMenu_Session(void){return qmSession;}
int QuickMenu_RepeatMs(void){return QM_RepeatMs();}
int QuickMenu_ClassicStick(void){return qmOpen && !qmMapFocus?qmStick:-1;}
u32 QuickMenu_RepeatDeadline(void){return qmRepeatDue;}
static int QM_MapSupported(PlayState* play){
    return CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.DungeonMap"),1) && gMapData && gSaveContext.mapIndex<10 &&
      ((play->sceneNum>=SCENE_DEKU_TREE && play->sceneNum<=SCENE_ICE_CAVERN) ||
       (play->sceneNum>=SCENE_DEKU_TREE_BOSS && play->sceneNum<=SCENE_SHADOW_TEMPLE_BOSS));
}
int QuickMenu_MapFloorVisible(int f){
    int m=gSaveContext.mapIndex;
    return qmMapAvailable && f>=0 && f<8 && gMapData->floorID[m][f] &&
      (f==VREG(30) || (gSaveContext.sceneFlags[m].floors & gBitFlags[f]) || CHECK_DUNGEON_ITEM(DUNGEON_MAP,m));
}
/* @CAROUSEL@ */
int QuickMenu_MapInFront(void){return QM_NearestPage()==1;}
int QuickMenu_SaveState(void){return qmSaving;}
int QuickMenu_SaveYes(void){return qmYes;}
int QuickMenu_SaveEnabled(void){
    return gSaveContext.fileNum!=0xff && CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Save"),1);
}
int QuickMenu_PageReady(void){return qmOpen && qmReady && !QM_Turning() && !qmSaving;}
static int QM_SaveTick(PlayState* play,Input* in,int cancel){
    if(!qmSaving)return 0;
    if(cancel || (in->press.button & (BTN_B|BTN_START)) || !QuickMenu_SaveEnabled()){
        qmSaving=0;return 1;
    }
    if(qmSaving==2){
        if((u32)(QuickMenu_NowMs()-qmSavedAt)>=1200 || (in->press.button&BTN_A))qmSaving=0;
        return 1;
    }
    int old=qmYes;
    if(in->cur.stick_x<-35 || (in->press.button&BTN_DLEFT))qmYes=1;
    else if(in->cur.stick_x>35 || (in->press.button&BTN_DRIGHT))qmYes=0;
    if(old!=qmYes)QM_Sound(NA_SE_SY_CURSOR);
    if(in->press.button&BTN_A){
        qmSaving=0;
        if(qmYes){
            Play_PerformSave(play);
            QM_Sound(NA_SE_SY_PIECE_OF_HEART);
            qmSavedAt=QuickMenu_NowMs();
            if(!CVarGetInteger(CVAR_ENHANCEMENT("SkipSaveConfirmation"),0))qmSaving=2;
        }
    }
    return 1;
}
static void QM_MapMove(int d){
    int oldF=qmMapFloor,oldS=qmMapSide,oldI=qmMapItem,i,delta=d==0?-1:1;
    if(d==1)qmMapSide=1;else if(d==3)qmMapSide=0;
    else if(qmMapSide){i=qmMapItem+delta;if(i>=0 && i<3)qmMapItem=i;}
    else for(i=qmMapFloor+delta;i>=0 && i<8;i+=delta)if(QuickMenu_MapFloorVisible(i)){qmMapFloor=i;break;}
    if(oldF!=qmMapFloor || oldS!=qmMapSide || oldI!=qmMapItem)QM_Sound(NA_SE_SY_CURSOR);
}
static void QM_InvalidateBlur(void);
static int qmMusicEnabled, qmScore, qmPrevSelect, qmSong, qmWaitNeutral;
enum { QM_IDLE, QM_LEAD, QM_LISTEN };
static int qmPhase,qmTimer,qmPlayed,qmButtons[8];
int QuickMenu_MusicEnabled(void){return qmMusicEnabled;}
int QuickMenu_MusicFront(void){return QM_NearestPage()==2;}
int QuickMenu_Song(void){return qmSong;}
int QuickMenu_Learned(int i){
    int bit=QUEST_SONG_MINUET+(i+6)%12;
    return CHECK_QUEST_ITEM(bit)!=0;
}
static int QM_AudioIndex(void){return gOcarinaSongItemMap[(qmSong+6)%12];}
int QuickMenu_PlayReady(void){
    return qmOpen && qmReady && qmMapFocus && qmScore && !qmPhase &&
           QuickMenu_PageReady() && QuickMenu_Learned(qmSong);
}
static int qmKeyAlpha[8];
int QuickMenu_SongWidth(void){
    int n=gOcarinaSongButtons[QM_AudioIndex()].numButtons;
    return n>8?8:n;
}
int QuickMenu_KeyAlpha(int i){return qmPhase==QM_LISTEN?qmKeyAlpha[i]:255;}
int QuickMenu_SongKeys(int* keys){
    int i,n=0,s=QM_AudioIndex();
    if(!QuickMenu_Learned(qmSong))return 0;
    if(qmPhase==QM_LEAD)return 0;
    if(qmPhase==QM_LISTEN){
        for(i=0;i<qmPlayed;i++)keys[i]=qmButtons[i];
        return qmPlayed;
    }
    n=gOcarinaSongButtons[s].numButtons;
    if(n>8)n=8;
    for(i=0;i<n;i++)keys[i]=gOcarinaSongButtons[s].buttonsIndex[i];
    return n;
}
static void QM_StopSong(void){
    if(qmPhase==QM_LISTEN)AudioOcarina_SetInstrument(0);
    qmPhase=qmPlayed=qmTimer=0;
}
static void QM_ReadStaff(OcarinaStaff* staff){
    int pos=staff->pos,btn=staff->buttonIndex;
    if(pos<=qmPlayed || pos>8 || btn<0 || btn>4)return;
    /* Fill skipped positions from the same native table on slow updates. */
    while(qmPlayed<pos-1){
        int s=QM_AudioIndex();
        if(qmPlayed>=gOcarinaSongButtons[s].numButtons)return;
        qmButtons[qmPlayed]=gOcarinaSongButtons[s].buttonsIndex[qmPlayed];
        qmPlayed++;
    }
    qmButtons[qmPlayed++]=btn;
}
static u32 qmSongStart;
static int QM_SongTick(void){
    OcarinaStaff* staff;
    int i;
    switch(qmPhase){
        case QM_LEAD:
            if(--qmTimer==0){
                AudioOcarina_SetInstrument(1);
                AudioOcarina_SetInstrument(1);
                AudioOcarina_SetPlaybackSong(QM_AudioIndex()+1,1);
                staff=AudioOcarina_GetPlaybackStaff();
                staff->pos=0;
                for(i=0;i<8;i++)qmKeyAlpha[i]=0;
                qmSongStart=QuickMenu_NowMs();qmPhase=QM_LISTEN;
            }
            return 1;
        case QM_LISTEN:
            staff=AudioOcarina_GetPlaybackStaff();
            QM_ReadStaff(staff);
            for(i=0;i<qmPlayed;i++){
                qmKeyAlpha[i]+=VREG(50)>0?VREG(50):255;
                if(qmKeyAlpha[i]>255)qmKeyAlpha[i]=255;
            }
            if(staff->state==0 || (u32)(QuickMenu_NowMs()-qmSongStart)>30000)QM_StopSong();
            return 1;
    }
    return 0;
}
static void QM_SongMove(int d){
    int old=qmSong;
    if(d==0 || d==2)qmSong=(qmSong+6)%12;
    else qmSong=qmSong/6*6+(qmSong+(d==1?1:5))%6;
    if(old!=qmSong)QM_Sound(NA_SE_SY_CURSOR);
}
static void QM_FocusTarget(void){
    qmScore=QM_TargetPage()==2;qmMapFocus=QM_TargetPage()!=0;
    if(qmScore)for(int i=0;i<12 && !QuickMenu_Learned(qmSong);i++)qmSong=(qmSong+1)%12;
}
static void QM_PageStep(int delta){
    if(qmRing.count<2)return;
    u32 now=QuickMenu_NowMs();
    if(qmScrollMode)QM_AxisRelease(now,QM_RepeatMs());
    QM_TurnRing(delta,now);QM_FocusTarget();
    qmStick=-1;qmRepeatInterval=0;
    QM_Sound(delta>0?NA_SE_SY_WIN_SCROLL_LEFT:NA_SE_SY_WIN_SCROLL_RIGHT);
}
static void QM_DirectPage(int id){
    int wanted=QM_TargetPage()==id?0:id;
    int next=qmRing.order[QM_ModPage(qmRing.target+1,qmRing.count)];
    QM_PageStep(next==wanted?1:-1);
}
static int QM_Tick(PlayState* play) {
    int r3=!!(play->state.input[0].cur.button & BTN_QUICKMENU_TOGGLE);
    int map=!!(play->state.input[0].cur.button & BTN_QUICKMENU_MAP);
    int sel=!!(play->state.input[0].cur.button & BTN_QUICKMENU_MUSIC);
    int selectEdge=sel&&!qmPrevSelect;
    int edge=r3&&!qmPreviousR3,mapEdge=map&&!qmPreviousMap,d=-1,x,y,k,oldDir,oldIndex;
    static const int keys[]={BTN_CLEFT,BTN_CDOWN,BTN_CRIGHT,BTN_DUP,BTN_DDOWN,BTN_DLEFT,BTN_DRIGHT};
    Input* in=&play->state.input[0];Player* p=GET_PLAYER(play);qmPreviousR3=r3;qmPreviousMap=map;
    qmPrevSelect=sel;
    int triggers=((in->cur.button & BTN_QUICKMENU_LEFT)?1:0)|((in->cur.button & BTN_QUICKMENU_RIGHT)?2:0);
    int triggerEdge=triggers&~qmTriggerHeld;
    qmTriggerHeld=triggers;
    int hasMap=QM_MapSupported(play),music=!!CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Music"),1);
    if(!qmRing.count || qmMapAvailable!=hasMap || qmMusicEnabled!=music){
        int entering=hasMap && !qmMapAvailable;
        qmMapAvailable=hasMap;qmMusicEnabled=music;
        if(!music)QM_StopSong();
        if(entering && qmOpen){
            qmMapFloor=VREG(30);qmMapSide=qmMapItem=0;
            if(!QuickMenu_MapFloorVisible(qmMapFloor)){
                qmMapFloor=0;
                for(k=0;k<8;k++)if(QuickMenu_MapFloorVisible(k)){qmMapFloor=k;break;}
            }
        }
        QM_ChangeRing(hasMap,music,qmOpen,QuickMenu_NowMs());
        QM_FocusTarget();
    }
    /* Menu toggle wins if both logical shortcuts fire together. */
    if(edge)mapEdge=0;
    /* Interface_Draw skips the entire HUD under NoUI. Keep sampling edges
     * above, but release our pause even if the effect starts mid-menu. */
    if(!p || gSaveContext.gameMode!=GAMEMODE_NORMAL || GameInteractor_NoUIActive() ||
       play->pauseCtx.state || play->pauseCtx.debugState || R_PAUSE_MENU_MODE!=0 ||
       play->msgCtx.msgMode!=MSGMODE_NONE || Play_InCsMode(play) ||
       play->transitionTrigger!=TRANS_TRIGGER_OFF || play->transitionMode!=TRANS_MODE_OFF ||
       play->gameOverCtx.state!=GAMEOVER_INACTIVE || (p->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) ||
       (p->stateFlags1 & (PLAYER_STATE1_DEAD|PLAYER_STATE1_GETTING_ITEM|PLAYER_STATE1_START_CHANGING_HELD_ITEM))) {
        if(play->pauseCtx.state)qmAudioOwned=0;
        QM_StopSong();qmScore=qmWaitNeutral=0;QM_InvalidateBlur();QM_ClearAnimation();qmMapFocus=0;qmSaving=0;
        return 0;
    }
    QM_Animate();
    /* Sample shortcut edges above the lock so held keys cannot fire later. */
    QM_SampleRing(QuickMenu_NowMs());
    if(QM_SongTick())return 1;
    if(QM_SaveTick(play,in,edge))return 1;
    if(qmOpen && !edge){
        if(mapEdge && qmMapAvailable){QM_DirectPage(1);return 1;}
        if(selectEdge && qmMusicEnabled){QM_DirectPage(2);return 1;}
        if(triggerEdge && triggers!=3 && qmRing.count>1){
            QM_PageStep(triggerEdge==1?1:-1);return 1;
        }
    }
    if(edge){
        if(qmOpen){if(qmScrollMode)QM_AxisRelease(QuickMenu_NowMs(),QM_RepeatMs());QM_Transition(0);return 1;}
        if(!qmVisible){QM_ClearFeedback();QM_Refresh();QM_Restore();qmSession++;QM_InvalidateBlur();
            if(qmMapAvailable)QuickMenu_ClearNativeMapTextures();
            qmMapFocus=0;qmMapSide=qmMapItem=0;
            qmMapFloor=VREG(30);if(qmMapFloor<0 || qmMapFloor>=8)qmMapFloor=0;
            if(qmMapAvailable && !QuickMenu_MapFloorVisible(qmMapFloor))for(k=0;k<8;k++)if(QuickMenu_MapFloorVisible(k)){qmMapFloor=k;break;}
            qmScrollMode=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"),1)!=0;
            qmWrapMode=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.WrapItems"),0)!=0;
            if(qmScrollMode)QM_AxisInit();
        }
        QM_RingInit(qmMapAvailable,qmMusicEnabled,0);qmSaving=0;
        QM_Transition(1);qmScore=qmWaitNeutral=qmMapFocus=0;qmStick=-1;qmRepeatDue=0;qmRepeatInterval=0;return 1;
    }
    if(!qmOpen)return qmVisible;
    if(!qmReady || QM_Turning()){qmStick=-1;qmRepeatDue=0;qmRepeatInterval=0;return 1;}
    if(in->press.button & BTN_B){
        if(qmScrollMode)QM_AxisRelease(QuickMenu_NowMs(),QM_RepeatMs());
        if(QuickMenu_SaveEnabled()){qmSaving=1;qmYes=1;qmWaitNeutral=1;qmStick=-1;}
        else QM_Transition(0);
        return 1;
    }
    x=in->cur.stick_x;y=in->cur.stick_y;
    if(x>35 || x< -35 || y>35 || y< -35) d=(x<0?-x:x)>(y<0?-y:y)?(x>0?1:3):(y>0?0:2);
    if(qmWaitNeutral){if(d<0)qmWaitNeutral=0;d=-1;}
    if(qmMapFocus && qmScore){
        if(QM_RepeatMove(d,QuickMenu_NowMs(),QM_RepeatMs()))QM_SongMove(d);
        else if((in->press.button & BTN_A) && QuickMenu_PlayReady()){
            qmPhase=QM_LEAD;qmTimer=10;qmPlayed=0;qmStick=-1;qmWaitNeutral=1;
            QM_SongTick();
        }
        return 1;
    }
    if(qmMapFocus && (in->press.button&BTN_A)){QM_DirectPage(1);return 1;}
    if(qmMapFocus){if(QM_RepeatMove(d,QuickMenu_NowMs(),QM_RepeatMs()))QM_MapMove(d);return 1;}
    {
        u32 now=QuickMenu_NowMs();int interval=QM_RepeatMs(),repeat=(d>=0 && d==qmStick);
        if(qmScrollMode && d!=qmAxisHeldDir)QM_AxisRelease(now,interval);
        if(QM_RepeatMove(d,now,interval)){
            oldDir=qmDir;oldIndex=qmIndex;if(qmScrollMode)QM_AxisMove(d,now,interval,repeat);else QM_Move(d);
            if(oldDir!=qmDir || oldIndex!=qmIndex){QM_Remember();QM_Sound(NA_SE_SY_CURSOR);}
        }
    }
    if((in->press.button & BTN_A) && QuickMenu_CanConfirm())QM_Confirm(play,-1);
    for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(in->press.button & keys[k]){QM_Confirm(play,k);break;}
    return 1;
}
int QuickMenu_GetCount(int d){return qmVisible && d>=0 && d<4?qmCount[d]:0;}
int QuickMenu_IsOpen(void){return qmOpen;}
int QuickMenu_GetItem(int d,int n){return d>=0 && d<4 && n>=0 && n<qmCount[d]?qmEntries[d][n].item:-1;}
int QuickMenu_GetSlot(int d,int n){return d>=0 && d<4 && n>=0 && n<qmCount[d]?qmEntries[d][n].slot:-1;}
int QuickMenu_IsEquipped(int d,int n){
    int t;
    if(d<0 || d>=4 || n<0 || n>=qmCount[d])return 0;
    t=qmEntries[d][n].type;
    return t>=0 && CUR_EQUIP_VALUE(t)==qmEntries[d][n].value;
}
int QuickMenu_IsCenterEquipped(void){return QuickMenu_IsEquipped(qmLastDir,qmLastIndex);}
int QuickMenu_GetCenterSlot(void){return QuickMenu_GetSlot(qmLastDir,qmLastIndex);}
int QuickMenu_GetDir(void){return qmDir;}
int QuickMenu_GetIndex(void){return qmIndex;}
int QuickMenu_GetCenter(void){return QuickMenu_GetItem(qmLastDir,qmLastIndex);}
/* Use the same selection, readiness and map gates as QM_Tick/QM_Confirm. */
int QuickMenu_CanConfirm(void){
    int d=qmLastDir,n=qmLastIndex;
    return QuickMenu_PageReady() && !qmMapFocus &&
        d>=0 && d<4 && n>=0 && n<qmCount[d] && qmEntries[d][n].type>=0;
}
void QuickMenu_Reset(void){
    QM_StopSong();qmSong=qmPrevSelect=qmScore=qmWaitNeutral=0;
    qmTriggerHeld=0;qmRing.count=0;qmGameplayPaused=0;QM_ClearFeedback();QM_ClearAnimation();qmMapAvailable=qmMapFocus=0;qmSaving=0;qmSession++;qmPreviousR3=qmPreviousMap=0;}

/* V0.8.5.2: one native world snapshot, one world-only blur, two independent
 * rear composites. Never use a copy until the renderer confirms completion.
 * All three composites are derived from the same unscaled world snapshot. */
extern s32 gQuickMenuSourceFB,gQuickMenuCacheFB,gQuickMenuMapCacheFB,gQuickMenuItemsCacheFB,gQuickMenuStageFB;
extern void FB_QuickMenuDraw(Gfx** gfxp,s32 fb,u8 alpha);
extern void FB_QuickMenuBlur(Gfx** gfxp,s32 fb,int strength);
extern void QuickMenu_DrawRearSnapshot(PlayState* play,int role);
extern int QuickMenu_RearItemsSettled(void);
extern void QuickMenu_GetClassicTargets(int targets[4]);
typedef struct {
    int session,w,h,left,right,msaa,strength,alt,mirror,scene;
    int front,rearOpacity,music,hasMap,song;u32 learned;
    int floor,language,mapSize,mapX,mapY,mapOpacity,mapIndex,mapRoom,mapItems,mq;
    u32 visitedRooms,visitedFloors,treasure;
    int iconSize,centerSize,gap,x,y,count,arrow,ammo,key,repeat,scroll,wrap;
    int dir,index,lastDir,lastIndex,axis,target[2],dpad;
    int classicTargets[4];
    u32 itemsRevision;
} QM_BlurKey;
typedef struct { QM_BlurKey key; u8 copied; int requested; } QM_BlurCache;
/* 0 world only, 1 behind items, 2 behind the selected secondary page. */
static QM_BlurCache qmRaw, qmCaches[3];
static int qmRearStable;

static void QM_InvalidateBlur(void){
    int i;qmRearStable=0;qmRaw.requested=qmRaw.copied=0;
    for(i=0;i<3;i++){qmCaches[i].requested=0;qmCaches[i].copied=0;}
}
static int QM_BlurStrength(void){return 1;}
static s32 QM_CacheFB(int role){return role==0?gQuickMenuCacheFB:role==1?gQuickMenuMapCacheFB:gQuickMenuItemsCacheFB;}
static u32 QM_ItemRevision(void){
    u32 hash=2166136261u;int d,j,k,item;
#define QM_HASH(v) (hash=(hash^(u32)(v))*16777619u)
    for(d=0;d<4;d++){
        QM_HASH(qmCount[d]);
        for(j=0;j<qmCount[d];j++){
            item=qmEntries[d][j].item;QM_HASH(item);QM_HASH(qmEntries[d][j].slot);QM_HASH(QuickMenu_IsEquipped(d,j));
            switch(item){case ITEM_STICK:case ITEM_NUT:case ITEM_BOMB:case ITEM_BOW:case ITEM_SLINGSHOT:case ITEM_BOMBCHU:case ITEM_BEAN:QM_HASH(AMMO(item));break;default:break;}
        }
    }
    for(k=0;k<7;k++){QM_HASH(gSaveContext.equips.buttonItems[k+1]);QM_HASH(gSaveContext.equips.cButtonSlots[k]);}
#undef QM_HASH
    return hash;
}
static int QM_BuildBlurKey(QM_BlurKey* k,int role,PlayState* play){
    memset(k,0,sizeof(*k));
    if(!qmVisible || !QM_BlurStrength() || gQuickMenuSourceFB<0 || QM_CacheFB(role)<0 || (role && gQuickMenuStageFB<0))return 0;
    k->session=qmSession;k->w=OTRGetGameRenderWidth();k->h=OTRGetGameRenderHeight();
    if(k->w<32 || k->h<32 || k->w>32767 || k->h>32767)return 0;
    k->left=OTRGetRectDimensionFromLeftEdge(0);k->right=OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    k->msaa=CVarGetInteger(CVAR_SETTING("MSAAValue"),1);k->scene=play->sceneNum;
    k->strength=QM_BlurStrength();k->alt=ResourceMgr_IsAltAssetsEnabled();
    k->mirror=CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"),0);
    if(role){
        k->front=QM_TargetPage();
        k->rearOpacity=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.RearMapOpacity"),48,0,100);
        int m=gSaveContext.mapIndex;
        k->music=qmMusicEnabled;k->hasMap=qmMapAvailable;
        if(qmMusicEnabled && k->front!=2){k->song=qmSong;k->learned=gSaveContext.inventory.questItems;}
        if(qmMapAvailable && k->front!=1){
            if(m<0 || m>=10)return 0;
            k->floor=qmMapFloor;k->language=gSaveContext.language;k->mapIndex=m;k->mapRoom=play->interfaceCtx.mapRoomNum;
            k->mapItems=gSaveContext.inventory.dungeonItems[m];k->mq=ResourceMgr_IsGameMasterQuest();
            k->visitedRooms=gSaveContext.sceneFlags[m].rooms;k->visitedFloors=gSaveContext.sceneFlags[m].floors;
            k->treasure=play->actorCtx.flags.chest;
            k->mapSize=110;
            k->mapX=160;
            k->mapY=120;
            k->mapOpacity=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.MapOpacity"),48,0,100);
        }
    }
    if(role==2){
        if(!qmMapAvailable && !qmMusicEnabled)return 0;
        k->iconSize=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.IconSize"),24);
        k->centerSize=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterSize"),32);
        k->gap=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Gap"),8);
        k->x=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.X"),160);
        k->y=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Y"),120);
        k->count=8;
        k->arrow=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.ArrowOffset"),2);
        k->ammo=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.AmmoSize"),6);
        k->key=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.KeySize"),12);
        k->repeat=QM_RepeatMs();k->scroll=qmScrollMode;k->wrap=qmWrapMode;
        k->dir=qmDir;k->index=qmIndex;k->lastDir=qmLastDir;k->lastIndex=qmLastIndex;
        k->axis=qmAxis;k->target[0]=qmAxisTarget[0];k->target[1]=qmAxisTarget[1];
        if(!qmScrollMode)QuickMenu_GetClassicTargets(k->classicTargets);
        k->dpad=CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0);k->itemsRevision=QM_ItemRevision();
    }
    return 1;
}
static int QM_KeySame(const QM_BlurKey* a,const QM_BlurKey* b){return memcmp(a,b,sizeof(*a))==0;}
static int QM_CacheValid(PlayState* play,int role){
    QM_BlurKey k;QM_BlurCache* c=&qmCaches[role];
    return c->requested && c->copied && QM_BuildBlurKey(&k,role,play) && QM_KeySame(&k,&c->key);
}
static void QM_DrawFB(PlayState* play,s32 fb,int alpha){
    Gfx* gfx;if(alpha<=0)return;
    OPEN_DISPS(play->state.gfxCtx);gfx=OVERLAY_DISP;
    gDPPipeSync(gfx++);gSPGrayscale(gfx++,false);
    FB_QuickMenuDraw(&gfx,fb,(u8)alpha);
    gDPPipeSync(gfx++);
    OVERLAY_DISP=gfx;CLOSE_DISPS(play->state.gfxCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QM_CaptureFB(PlayState* play,s32 fb,QM_BlurCache* cache,const QM_BlurKey* key){
    Gfx* gfx;
    cache->key=*key;cache->copied=0;cache->requested=1;
    OPEN_DISPS(play->state.gfxCtx);gfx=OVERLAY_DISP;
    gDPPipeSync(gfx++);
    /* Capture only once per request, including interpolated frames. */
    FB_CopyToFramebuffer(&gfx,0,fb,true,&cache->copied);
    OVERLAY_DISP=gfx;CLOSE_DISPS(play->state.gfxCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QM_BuildFB(PlayState* play,s32 source,int role,const QM_BlurKey* key){
    Gfx* gfx;
    OPEN_DISPS(play->state.gfxCtx);gfx=OVERLAY_DISP;
    FB_QuickMenuBlur(&gfx,source,key->strength);
    OVERLAY_DISP=gfx;CLOSE_DISPS(play->state.gfxCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    QM_CaptureFB(play,QM_CacheFB(role),&qmCaches[role],key);
}
static int QM_CanCaptureRear(int role){
    int d,j;u32 now=QuickMenu_NowMs();
    if(!qmOpen)return 0;
    /* Map geometry is static and snapshot opacity is independent of entry.
     * Prepare it as soon as the world snapshot is confirmed. */
    if(role==1)return 1;
    if(qmCenterValue<1.0f || qmBlurValue<1.0f || !qmReady)return 0;
    if(!qmMapFocus && qmStick>=0)return 0;
    for(d=0;d<4;d++)for(j=0;j<qmAnimCap[d];j++)if(qmAnimValue[d][j]<1.0f)return 0;
    for(d=0;d<4;d++)for(j=0;j<qmCount[d];j++){
        if(QuickMenu_GetEquipFeedback(d,j)>0.0f || QuickMenu_GetBindFeedback(qmEntries[d][j].slot)>0.0f)return 0;
    }
    if(qmScrollMode){
        if((u32)(now-qmSwapStart)<qmSwapDuration)return 0;
        for(d=0;d<2;d++)if(fabsf(QM_AxisSample(d,now,NULL)-qmAxisTarget[d])>0.001f)return 0;
    }else if(!QuickMenu_RearItemsSettled())return 0;
    return 1;
}
/* In-flight composites are refreshed on each interpolated presentation.
 * The renderer flushes COPYFB before sampling the distinct stage texture.
 * At rest only the final composite is retained, keyed by its rear content. */
static void QM_Composite(PlayState* play,int role){
    Gfx* gfx;
    QM_DrawFB(play,gQuickMenuSourceFB,255);
    QuickMenu_DrawRearSnapshot(play,role);
    OPEN_DISPS(play->state.gfxCtx);
    gfx=OVERLAY_DISP;
    gDPPipeSync(gfx++);
    FB_CopyToFramebuffer(&gfx,0,gQuickMenuStageFB,false,NULL);
    FB_QuickMenuBlur(&gfx,gQuickMenuStageFB,QM_BlurStrength());
    OVERLAY_DISP=gfx;
    CLOSE_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QM_Background(PlayState* play,int role){
    QM_BlurKey world,job;int alpha;
    QM_Animate();
    if(!QM_BuildBlurKey(&world,0,play)){QM_InvalidateBlur();return;}
    alpha=(int)(255.0f*qmBlurValue+0.5f);
    if(!qmRaw.requested || !QM_KeySame(&qmRaw.key,&world)){
        QM_InvalidateBlur();
        if(qmOpen)QM_CaptureFB(play,gQuickMenuSourceFB,&qmRaw,&world);
        return;
    }
    if(!qmRaw.copied){
        if(qmOpen)QM_CaptureFB(play,gQuickMenuSourceFB,&qmRaw,&world);
        return;
    }
    if(!QM_CacheValid(play,0)){
        if(!qmOpen)return;
        /* Build the world once at full strength. Keep the entry fade by
         * laying the confirmed raw snapshot back over the new result. */
        QM_BuildFB(play,gQuickMenuSourceFB,0,&world);
        if(alpha<255)QM_DrawFB(play,gQuickMenuSourceFB,255-alpha);
        return;
    }
    if(role && QM_BuildBlurKey(&job,role,play)){
        int still=!qmRing.moving && !qmRing.reflow;
        int settled=still && QM_CanCaptureRear(role);
        if(still && QM_CacheValid(play,role)){
            QM_DrawFB(play,QM_CacheFB(role),255);
        }else{
            QM_Composite(play,role);
            if(settled && qmRearStable==role)QM_CaptureFB(play,QM_CacheFB(role),&qmCaches[role],&job);
        }
        qmRearStable=settled?role:0;
        qmRearFade=QM_RearMapFadeAt((u32)(QuickMenu_NowMs()-qmAnimStart),1);
        QM_DrawFB(play,gQuickMenuCacheFB,(int)(255*(1-qmRearFade)+0.5f));
    }else{qmRearStable=0;QM_DrawFB(play,gQuickMenuCacheFB,255);}
    if(alpha<255)QM_DrawFB(play,gQuickMenuSourceFB,255-alpha);
}

static void QM_BlurScene(PlayState* play){
    QM_Animate();
    if(!qmVisible || play->pauseCtx.state || play->pauseCtx.debugState || R_PAUSE_MENU_MODE!=0){QM_InvalidateBlur();return;}
    QM_Background(play,(qmSaving || qmRing.count<=1)?0:(qmMapFocus?2:1));
}

