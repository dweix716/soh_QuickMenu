/* QuickMenu v0.8.4: direction 0 up, 1 right, 2 down, 3 left. */
extern int QuickMenu_R3Down(void), QuickMenu_ButtonDown(int key);
static int qmMapFocus,qmMapFloor,qmMapSide,qmMapItem,qmPreviousMap,qmMapAvailable,qmSession;
static float qmMapFrom;
static u32 qmMapStart;
static int qmAudioOwned;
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
static float qmAnimFrom[4][8], qmAnimValue[4][8], qmCenterFrom, qmCenterValue, qmBlurFrom, qmBlurValue;
static int QM_AnimSetting(const char* key,int def,int lo,int hi) {
    int v=CVarGetInteger(key,def);return v<lo?lo:v>hi?hi:v;
}
static float QM_Unit(float v){return v<0?0:v>1?1:v;}
static float QM_Progress(float elapsed,int delay,int duration) {
    if(elapsed<delay)return 0;
    return duration<=0?1:QM_Unit((elapsed-delay)/duration);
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
    int d,j;qmOpen=qmVisible=qmLayoutKnown=qmReady=0;qmCenterValue=qmBlurValue=0;
    for(d=0;d<4;d++){qmAnimCap[d]=0;for(j=0;j<8;j++)qmAnimValue[d][j]=0;}
}
static void QM_Transition(int opening){
    int d,j;
    QM_Animate();
    if(!qmVisible && opening)QM_ClearAnimation();
    QM_AudioPause(opening);
    qmOpen=opening;qmVisible=1;qmReady=0;qmAnimStart=QuickMenu_NowMs();
    qmAnimDuration=opening?QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.EnterMs"),260,0,500):QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.ExitMs"),220,0,500);
    qmAnimDelay=qmAnimDuration?QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.StaggerMs"),85,40,200):0;
    if(!opening)qmAnimDelay=(qmAnimDelay*65+50)/100;
    qmAnimStrength=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.Ease"),65,0,100);
    for(d=0;d<4;d++)for(j=0;j<8;j++)qmAnimFrom[d][j]=qmAnimValue[d][j];
    qmCenterFrom=qmCenterValue;qmBlurFrom=qmBlurValue;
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
static void QM_Refresh(void) {
    static const int rightSlots[]={SLOT_STICK,SLOT_SLINGSHOT,SLOT_BOOMERANG,SLOT_BOW,SLOT_BOMB,SLOT_BOMBCHU,SLOT_HOOKSHOT,SLOT_NUT,SLOT_HAMMER,SLOT_BEAN,SLOT_BOTTLE_1,SLOT_BOTTLE_2,SLOT_BOTTLE_3,SLOT_BOTTLE_4,SLOT_TRADE_ADULT};
    static const int leftSlots[]={SLOT_DINS_FIRE,SLOT_FARORES_WIND,SLOT_NAYRUS_LOVE};
    int t,v,s,item,d,i; for(d=0;d<4;d++)qmCount[d]=0;
    for(t=0;t<4;t++)for(v=1;v<=3;v++) {
        if(t==EQUIP_TYPE_BOOTS && v==1 && !LINK_IS_ADULT)continue;
        if((CHECK_OWNED_EQUIP(t,v-1) || (t==EQUIP_TYPE_BOOTS && v==1 && LINK_IS_ADULT)) && CHECK_AGE_REQ_EQUIP(t,v))
            QM_Add(t==EQUIP_TYPE_BOOTS?3:t==EQUIP_TYPE_TUNIC?2:0,ITEM_SWORD_KOKIRI+t*3+v-1,-1,t,v);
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
        p=from+(target-from)*t*t*(3.0f-2.0f*t)+qmAxisSpeed[a]*duration*t*inv*inv;
        if(t<1.0f && duration>0.0f)v=(target-from)*6.0f*t*inv/duration+qmAxisSpeed[a]*(1.0f-4.0f*t+3.0f*t*t);
    }else{
        p=from+(target-from)*(1.0f-inv*inv*inv);
        if(t<1.0f && duration>0.0f)v=3.0f*(target-from)*inv*inv/duration;
    }
    if(velocity)*velocity=v;
    return p;
}
float QuickMenu_AxisPosition(int a){return QM_AxisSample(a,QuickMenu_NowMs(),NULL);}
static void QM_AxisSettle(int a,u32 now,int interval){
    float speed,current=QM_AxisSample(a,now,&speed),remaining=qmAxisTarget[a]-current;
    int duration=QM_ScrollDurationMs(interval);
    if(fabsf(remaining)<0.0001f){current=(float)qmAxisTarget[a];duration=0;speed=0.0f;}
    else if(speed*remaining<=0.0f)speed=0.0f;
    else if(fabsf(speed)*duration>3.0f*fabsf(remaining))speed=3.0f*remaining/duration;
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
    QM_AxisSelect();
}
static void QM_AxisMove(int d,u32 now,int interval,int repeat){
    int a=d%2?0:1,delta=d==1 || d==2?1:-1,count=QuickMenu_AxisCount(a),next;
    float current,speed;
    if(!count)return;
    current=QM_AxisSample(a,now,&speed);
    /* Rebase both the logical target and the entire visual track. */
    if(qmWrapMode && (qmAxisTarget[a]>count*4 || qmAxisTarget[a]<-count*4)){
        int normalized=QM_AxisMod(qmAxisTarget[a],count),shift=normalized-qmAxisTarget[a];
        current+=(float)shift;qmAxisFrom[a]+=(float)shift;qmAxisTarget[a]=normalized;
    }
    next=qmAxisTarget[a]+delta;
    if(!qmWrapMode){if(next<0)next=0;if(next>=count)next=count-1;}
    if(count==1)next=qmAxisTarget[a];
    if(next!=qmAxisTarget[a]){
        qmAxisTarget[a]=next;
        if(repeat){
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
            qmAxisFrom[a]=current;qmAxisStart[a]=now;qmAxisDuration[a]=QM_ScrollDurationMs(interval);qmAxisMotion[a]=0;
        }
    }else if(qmAxisMotion[a]==1){QM_AxisSettle(a,now,interval);}
    qmAxisHeldDir=d;qmAxis=a;QM_AxisSelect();QM_AxisRemember(a);
}
static void QM_Confirm(PlayState* play,int key) {
    int d=qmLastDir,n=qmLastIndex,item,slot,type,value,i,same;
    if(d<0 || n<0 || n>=qmCount[d])return;
    item=qmEntries[d][n].item;slot=qmEntries[d][n].slot;type=qmEntries[d][n].type;value=qmEntries[d][n].value;
    if(type>=0) {
        if(key!=-1)return;
        /* All equipment, including boots, is explicitly selected. Re-selecting
         * the current equipment confirms it rather than toggling it off. */
        Inventory_ChangeEquipment(type,value);
        if(type==EQUIP_TYPE_SWORD) {
            if(item==ITEM_SWORD_BGS && !gSaveContext.bgsFlag && CHECK_OWNED_EQUIP_ALT(EQUIP_TYPE_SWORD,EQUIP_INV_SWORD_BROKENGIANTKNIFE))item=ITEM_SWORD_KNIFE;
            gSaveContext.equips.buttonItems[0]=item;gSaveContext.infTable[29]=0;
            if(item==ITEM_SWORD_BGS && gSaveContext.bgsFlag)gSaveContext.swordHealth=8;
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
float QuickMenu_MapBlend(void){
    float t=QM_Unit((float)(u32)(QuickMenu_NowMs()-qmMapStart)/200.0f);
    t=t*t*(3.0f-2.0f*t);
    return qmMapFrom+(qmMapFocus-qmMapFrom)*t;
}
static void QM_MapSwitch(int focus){
    qmMapFrom=QuickMenu_MapBlend();qmMapStart=QuickMenu_NowMs();qmMapFocus=focus;
    if(qmScrollMode)QM_AxisRelease(qmMapStart,QM_RepeatMs());
    qmStick=-1;qmRepeatInterval=0;
    QM_Sound(focus?NA_SE_SY_WIN_SCROLL_RIGHT:NA_SE_SY_WIN_SCROLL_LEFT);
}
static void QM_MapMove(int d){
    int oldF=qmMapFloor,oldS=qmMapSide,oldI=qmMapItem,i,delta=d==0?-1:1;
    if(d==1)qmMapSide=1;else if(d==3)qmMapSide=0;
    else if(qmMapSide){i=qmMapItem+delta;if(i>=0 && i<3)qmMapItem=i;}
    else for(i=qmMapFloor+delta;i>=0 && i<8;i+=delta)if(QuickMenu_MapFloorVisible(i)){qmMapFloor=i;break;}
    if(oldF!=qmMapFloor || oldS!=qmMapSide || oldI!=qmMapItem)QM_Sound(NA_SE_SY_CURSOR);
}
static int QM_Tick(PlayState* play) {
    int menuKey=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.MenuButton"),0,0,9);
    int mapKey=QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.MapButton"),1,0,9);
    int r3=menuKey==9?!!(play->state.input[0].cur.button & BTN_Z):QuickMenu_ButtonDown(menuKey);
    int map=mapKey==9?!!(play->state.input[0].cur.button & BTN_Z):QuickMenu_ButtonDown(mapKey);
    int edge=r3&&!qmPreviousR3,mapEdge=map&&!qmPreviousMap,d=-1,x,y,k,oldDir,oldIndex;
    if(menuKey==9)edge=!!(play->state.input[0].press.button & BTN_Z);
    if(mapKey==9)mapEdge=!!(play->state.input[0].press.button & BTN_Z);
    static const int keys[]={BTN_CLEFT,BTN_CDOWN,BTN_CRIGHT,BTN_DUP,BTN_DDOWN,BTN_DLEFT,BTN_DRIGHT};
    Input* in=&play->state.input[0];Player* p=GET_PLAYER(play);qmPreviousR3=r3;qmPreviousMap=map;
    qmMapAvailable=QM_MapSupported(play);if(!qmMapAvailable){qmMapFocus=0;qmMapFrom=0;}
    if(menuKey==mapKey)mapEdge=0;
    if(!p || gSaveContext.gameMode!=GAMEMODE_NORMAL || play->pauseCtx.state || play->pauseCtx.debugState || play->msgCtx.msgMode!=MSGMODE_NONE || Play_InCsMode(play) || play->transitionTrigger!=TRANS_TRIGGER_OFF || play->transitionMode!=TRANS_MODE_OFF || play->gameOverCtx.state!=GAMEOVER_INACTIVE || (p->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) || (p->stateFlags1 & (PLAYER_STATE1_DEAD|PLAYER_STATE1_GETTING_ITEM|PLAYER_STATE1_START_CHANGING_HELD_ITEM))) {if(play->pauseCtx.state)qmAudioOwned=0;QM_ClearAnimation();qmMapFocus=0;qmMapFrom=0;return 0;}
    QM_Animate();
    if(mapEdge && qmMapAvailable && qmOpen && !edge){QM_MapSwitch(!qmMapFocus);return 1;}
    if(edge){
        if(qmOpen){if(qmScrollMode)QM_AxisRelease(QuickMenu_NowMs(),QM_RepeatMs());QM_Transition(0);return 1;}
        if(!qmVisible){QM_ClearFeedback();QM_Refresh();QM_Restore();qmSession++;
            qmMapFocus=0;qmMapFrom=0;qmMapStart=QuickMenu_NowMs();qmMapSide=qmMapItem=0;
            qmMapFloor=VREG(30);if(qmMapFloor<0 || qmMapFloor>=8)qmMapFloor=0;
            if(qmMapAvailable && !QuickMenu_MapFloorVisible(qmMapFloor))for(k=0;k<8;k++)if(QuickMenu_MapFloorVisible(k)){qmMapFloor=k;break;}
            qmScrollMode=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"),1)!=0;
            qmWrapMode=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.WrapItems"),0)!=0;
            if(qmScrollMode)QM_AxisInit();
        }
        QM_Transition(1);qmMapFocus=0;qmMapFrom=0;qmMapStart=QuickMenu_NowMs();qmStick=-1;qmRepeatDue=0;qmRepeatInterval=0;return 1;
    }
    if(!qmOpen)return qmVisible;
    if(in->press.button & BTN_B){if(qmScrollMode)QM_AxisRelease(QuickMenu_NowMs(),QM_RepeatMs());QM_Transition(0);return 1;}
    if(!qmReady){qmStick=-1;qmRepeatDue=0;qmRepeatInterval=0;return 1;}
    x=in->cur.stick_x;y=in->cur.stick_y;
    if(x>35 || x< -35 || y>35 || y< -35) d=(x<0?-x:x)>(y<0?-y:y)?(x>0?1:3):(y>0?0:2);
    if(qmMapFocus){if(QM_RepeatMove(d,QuickMenu_NowMs(),QM_RepeatMs()))QM_MapMove(d);return 1;}
    {
        u32 now=QuickMenu_NowMs();int interval=QM_RepeatMs(),repeat=(d>=0 && d==qmStick);
        if(qmScrollMode && d!=qmAxisHeldDir)QM_AxisRelease(now,interval);
        if(QM_RepeatMove(d,now,interval)){
            oldDir=qmDir;oldIndex=qmIndex;if(qmScrollMode)QM_AxisMove(d,now,interval,repeat);else QM_Move(d);
            if(oldDir!=qmDir || oldIndex!=qmIndex){QM_Remember();QM_Sound(NA_SE_SY_CURSOR);}
        }
    }
    if(in->press.button & BTN_A)QM_Confirm(play,-1);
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
void QuickMenu_Reset(void){QM_ClearFeedback();QM_ClearAnimation();qmMapAvailable=qmMapFocus=0;qmMapFrom=0;qmSession++;qmPreviousR3=QuickMenu_ButtonDown(QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.MenuButton"),0,0,9));qmPreviousMap=QuickMenu_ButtonDown(QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.MapButton"),1,0,9));}

/* Cache only an opaque, fully settled rear composite. The normal HUD and
 * foreground are never captured. Dedicated buffers are allocated with the
 * engine's native resize-aware framebuffer API, not borrowed from pause or motion blur. */
extern s32 gQuickMenuSourceFB,gQuickMenuCacheFB;
typedef struct {
    int session,w,h,left,right,msaa,strength,rear,alt,mirror,language,floor,mapSize,mapX,mapY,mapOpacity;
    int iconSize,centerSize,gap,x,y,count,arrow,ammo,key,repeat,scroll,wrap;
} QM_BlurKey;
static QM_BlurKey qmCachedKey;
static u8 qmCacheCopied;
static int qmCachePending;
static u32 qmCacheSince;
static QM_BlurKey qmCandidateKey;
static int qmCandidateValid;
static void QM_InvalidateBlur(void){qmCachePending=0;qmCacheCopied=0;qmCandidateValid=0;}
static int QM_BlurStrength(void){return QM_AnimSetting(CVAR_ENHANCEMENT("QuickMenu.Blur"),2,0,4);}
static int QM_BuildBlurKey(QM_BlurKey* k,float factor){
    int d,j;
    memset(k,0,sizeof(*k));
    if(!qmVisible || !qmOpen || qmBlurValue<1.0f || factor<1.0f || !QM_BlurStrength() ||
        gQuickMenuSourceFB<0 || gQuickMenuCacheFB<0)return 0;
    k->session=qmSession;k->w=OTRGetGameRenderWidth();k->h=OTRGetGameRenderHeight();
    if(k->w<32 || k->h<32)return 0;
    k->left=OTRGetRectDimensionFromLeftEdge(0);k->right=OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH);
    k->msaa=CVarGetInteger(CVAR_SETTING("MSAAValue"),1);
    k->strength=QM_BlurStrength();k->alt=ResourceMgr_IsAltAssetsEnabled();
    k->mirror=CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"),0);
    k->rear=qmMapAvailable?(qmMapFocus?2:1):0;
    if(k->rear==1){
        if(qmCenterValue<1.0f)return 0;
        k->floor=qmMapFloor;k->language=gSaveContext.language;
        k->mapSize=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MapSize"),80);
        k->mapX=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MapX"),160);
        k->mapY=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MapY"),120);
        k->mapOpacity=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MapOpacity"),20);
    }else if(k->rear==2){
        /* Wait for the rear icons, their scrolling and equip/bind feedback to settle. */
        if(!qmReady || qmCenterValue<1.0f || (u32)(QuickMenu_NowMs()-qmMapStart)<(u32)(QM_RepeatMs()*2+250))return 0;
        for(d=0;d<4;d++)for(j=0;j<qmAnimCap[d];j++)if(qmAnimValue[d][j]<1.0f)return 0;
        k->iconSize=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.IconSize"),24);
        k->centerSize=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterSize"),32);
        k->gap=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Gap"),8);
        k->x=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.X"),160);
        k->y=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Y"),120);
        k->count=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Count"),5);
        k->arrow=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.ArrowOffset"),2);
        k->ammo=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.AmmoSize"),6);
        k->key=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.KeySize"),12);
        k->repeat=QM_RepeatMs();k->scroll=qmScrollMode;k->wrap=qmWrapMode;
    }
    return 1;
}
/* Returns true only after the renderer has actually copied the composite.
 * Call BEFORE rendering the rear layer so cached geometry is not redrawn. */
int QuickMenu_TryCachedBlur(PlayState* play,float factor){
    QM_BlurKey k;Gfx* gfx;
    QM_Animate();
    if(!QM_BuildBlurKey(&k,factor)){QM_InvalidateBlur();return 0;}
    if(!qmCachePending || memcmp(&k,&qmCachedKey,sizeof(k))!=0 || !qmCacheCopied)return 0;
    OPEN_DISPS(play->state.gfxCtx);
    gfx=OVERLAY_DISP;
    FB_DrawFromFramebuffer(&gfx,gQuickMenuCacheFB,255);
    OVERLAY_DISP=gfx;
    CLOSE_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    return 1;
}
/* Use the original engine's framebuffer copy setup and full-image coordinate
 * convention. Each shifted tap rebinds the source texture; no stale tile,
 * depth, culling or matrix state inherited from the dungeon map. */
void QuickMenu_BlurLayer(PlayState* play,float factor) {
    int strength=QM_BlurStrength();
    int w=OTRGetGameRenderWidth(),h=OTRGetGameRenderHeight(),r,i,dx,dy,cacheReady=0;
    static const int ox[]={0,-1,1,0,0,-1,1,-1,1};
    static const int oy[]={0,0,0,-1,1,-1,-1,1,1};
    Gfx* gfx;QM_BlurKey key;
    QM_Animate();
    if(!qmVisible || qmBlurValue<=0 || strength<=0 || w<32 || h<32 || gQuickMenuSourceFB<0 || factor<=0.0f){QM_InvalidateBlur();return;}
    if(QM_BuildBlurKey(&key,factor)){
        if(!qmCandidateValid || memcmp(&key,&qmCandidateKey,sizeof(key))!=0){
            qmCandidateKey=key;qmCandidateValid=1;qmCacheSince=QuickMenu_NowMs();
        }
        cacheReady=key.rear!=2 || (u32)(QuickMenu_NowMs()-qmCacheSince)>=(u32)(QM_RepeatMs()*2);
    }else QM_InvalidateBlur();
    r=(int)((strength*h+120)/240*qmBlurValue*factor);if(r<1)r=1;
    if(r>w/8)r=w/8;if(r>h/8)r=h/8;
    OPEN_DISPS(play->state.gfxCtx);
    gfx=OVERLAY_DISP;
    FB_CopyToFramebuffer(&gfx,0,gQuickMenuSourceFB,false,NULL);
    gDPPipeSync(gfx++);
    /* Same base state as FB_DrawFromFramebuffer, with bilinear sampling. */
    gDPSetOtherMode(gfx++,G_AD_NOISE | G_CD_NOISE | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE | G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE,
                    G_AC_NONE | G_ZS_PRIM | G_RM_CLD_SURF | G_RM_CLD_SURF2);
    gSPClearGeometryMode(gfx++,G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(gfx++,G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gDPSetCombineLERP(gfx++,TEXEL0,0,ENVIRONMENT,0,0,0,0,ENVIRONMENT,TEXEL0,0,ENVIRONMENT,0,0,0,0,ENVIRONMENT);
    gDPSetScissor(gfx++,G_SC_NON_INTERLACE,0,0,SCREEN_WIDTH,SCREEN_HEIGHT);
    for(i=0;i<9;i++) {
        dx=ox[i]*r;dy=oy[i]*r;
        gDPPipeSync(gfx++);
        gDPSetEnvColor(gfx++,255,255,255,i==0?255:(int)(255.0f*qmBlurValue*factor/(i+1)));
        gDPSetTextureImageFB(gfx++,0,0,0,gQuickMenuSourceFB);
        gDPImageRectangle(gfx++,OTRGetRectDimensionFromLeftEdge(0)*4,0,r+dx,r+dy,
            OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH)*4,SCREEN_HEIGHT*4,w-r+dx,h-r+dy,
            G_TX_RENDERTILE,w,h);
    }
    gDPPipeSync(gfx++);
    gDPSetEnvColor(gfx++,255,255,255,255);
    if(cacheReady){
        qmCachedKey=key;qmCacheCopied=0;qmCachePending=1;
        FB_CopyToFramebuffer(&gfx,0,gQuickMenuCacheFB,false,&qmCacheCopied);
    }else {qmCachePending=0;qmCacheCopied=0;}
    OVERLAY_DISP=gfx;
    CLOSE_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}

extern void QuickMenu_DrawBackLayer(PlayState* play);
static void QM_BlurScene(PlayState* play){
    if(!qmVisible){QM_InvalidateBlur();return;}
    if(qmMapAvailable)QuickMenu_DrawBackLayer(play);
    else if(!QuickMenu_TryCachedBlur(play,1.0f))QuickMenu_BlurLayer(play,1.0f);
}
