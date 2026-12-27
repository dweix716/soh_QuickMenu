#include "textures/map_48x85_static/map_48x85_static.h"
#include "textures/icon_item_24_static/icon_item_24_static.h"
#include "textures/icon_item_dungeon_static/icon_item_dungeon_static.h"
#include "textures/icon_item_nes_static/icon_item_nes_static.h"
#include "textures/icon_item_ger_static/icon_item_ger_static.h"
#include "textures/icon_item_fra_static/icon_item_fra_static.h"
#include "textures/icon_item_jpn_static/icon_item_jpn_static.h"
#include <math.h>
#include <stdio.h>
extern int QuickMenu_GetItem(int d,int n),QuickMenu_GetCount(int d),QuickMenu_IsOpen(void),QuickMenu_GetDir(void),QuickMenu_GetIndex(void),QuickMenu_GetCenter(void),QuickMenu_GetSlot(int d,int n),QuickMenu_GetCenterSlot(void);
extern int QuickMenu_IsVisible(void),QuickMenu_MapFocus(void);
extern u32 QuickMenu_NowMs(void);
extern void QuickMenu_SetVisibleCount(int d,int count);
extern float QuickMenu_GetAnimation(int d,int rank),QuickMenu_GetCenterAnimation(void);
extern int QuickMenu_IsEquipped(int d,int n),QuickMenu_IsCenterEquipped(void);
extern float QuickMenu_GetEquipFeedback(int d,int n),QuickMenu_GetCenterEquipFeedback(void),QuickMenu_GetBindFeedback(int slot);
static int QM_Setting(const char* name,int def,int lo,int hi){int v=CVarGetInteger(name,def);return v<lo?lo:v>hi?hi:v;}
#define QM_CFG(n,d,l,h) QM_Setting(CVAR_ENHANCEMENT("QuickMenu." n),d,l,h)
/* All geometry is local to an interpolated model-view matrix. 16 units per
 * HUD pixel allow fractional positions and thin, antialiased shape edges. */
extern void QuickMenu_LayoutComplete(void);
extern void FrameInterpolation_RecordOpenChild(const void*, int);
extern void FrameInterpolation_RecordCloseChild(void);
static void QM_Vertex(Vtx* v,float x,float y,int u,int t,int r,int g,int b,int a){
    memset(v,0,sizeof(*v));v->v.ob[0]=(s16)(x*16.0f);v->v.ob[1]=(s16)(-y*16.0f);
    v->v.tc[0]=u;v->v.tc[1]=t;v->v.cn[0]=r;v->v.cn[1]=g;v->v.cn[2]=b;v->v.cn[3]=a;
}
static Gfx* QM_Quad(PlayState* play,Gfx* dl,float x,float y,float w,float h,int tw,int th){
    Vtx* v=Graph_Alloc(play->state.gfxCtx,4*sizeof(Vtx));
    QM_Vertex(v,x,y,0,0,255,255,255,255);
    QM_Vertex(v+1,x+w,y,tw*32,0,255,255,255,255);
    QM_Vertex(v+2,x+w,y+h,tw*32,th*32,255,255,255,255);
    QM_Vertex(v+3,x,y+h,0,th*32,255,255,255,255);
    gSPVertex(dl++,v,4,0);gSP1Quadrangle(dl++,0,1,2,3,0);return dl;
}
static Gfx* QM_IA8(PlayState* play,Gfx* dl,void* tex,int tw,int th,float x,float y,float w,float h){
    gDPLoadTextureBlock(dl++,tex,G_IM_FMT_IA,G_IM_SIZ_8b,tw,th,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    return QM_Quad(play,dl,x,y,w,h,tw,th);
}
static Gfx* QM_ShapeMode(Gfx* dl){
    gDPPipeSync(dl++);gSPClearGeometryMode(dl++,G_CULL_BOTH|G_LIGHTING|G_ZBUFFER|G_FOG);
    gSPSetGeometryMode(dl++,G_SHADE|G_SHADING_SMOOTH);
    gDPSetCombineMode(dl++,G_CC_SHADE,G_CC_SHADE);
    return dl;
}
/* Four concentric rings: transparent fringe, shadow, gold, inner fringe. */
static void QM_DrawDiamond(PlayState* play,float x,float y,int size,int alpha){
    int i,k;float r=size*0.5f+2.0f+4.0f,w=0.5f*1.41421356f;
    float rad[6]={r+1.35f,r+0.8f,r,r-w,r-w-0.55f,r-w-1.1f};
    int opacity[6]={0,alpha*55/100,alpha,alpha,alpha*40/100,0};
    Vtx* v=Graph_Alloc(play->state.gfxCtx,24*sizeof(Vtx));
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    opacity[1]=alpha*55/100;opacity[2]=opacity[3]=alpha;opacity[4]=alpha*40/100;
    for(k=0;k<6;k++)for(i=0;i<4;i++){
        int dark=k==1;int rr=dark?30:255,gg=dark?23:(i==0?246:i==2?201:226),bb=dark?10:(i==0?180:i==2?95:137);
        QM_Vertex(v+k*4+i,x+rad[k]*dx[i],y+rad[k]*dy[i],0,0,rr,gg,bb,opacity[k]);
    }
    OPEN_DISPS(play->state.gfxCtx);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,24,0);
    for(k=0;k<5;k++)for(i=0;i<4;i++){int j=(i+1)%4;gSP1Quadrangle(OVERLAY_DISP++,k*4+i,k*4+j,(k+1)*4+j,(k+1)*4+i,0);}
    CLOSE_DISPS(play->state.gfxCtx);
}
/* Equilateral triangle, upright, 25% of icon width, fixed. */
static void QM_DrawEquipped(PlayState* play,float x,float y,float size,int alpha,float pulse){
    float base=size*0.25f,w=base*(1.0f+0.65f*pulse);
    float cx=x+base*0.25f,cy=y+base*0.25f;
    float rad=w*0.57735027f;int i,k;
    float scale[3]={1.0f+0.9f/rad,1.0f+0.4f/rad,1.0f};
    static const float dx[]={0,0.8660254f,-0.8660254f},dy[]={-1,0.5f,0.5f};
    Vtx* v=Graph_Alloc(play->state.gfxCtx,9*sizeof(Vtx));
    for(k=0;k<3;k++)for(i=0;i<3;i++){
        int rr=k==2?(i==0?255:240):44,gg=k==2?(i==0?247:177):30,bb=k==2?(i==0?174:38):9;
        if(k==2){gg+=(int)((255-gg)*pulse);bb+=(int)((255-bb)*pulse*0.65f);}
        QM_Vertex(v+k*3+i,cx+dx[i]*rad*scale[k],cy+dy[i]*rad*scale[k],0,0,rr,gg,bb,k==0?0:alpha);
    }
    OPEN_DISPS(play->state.gfxCtx);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,9,0);
    for(k=0;k<2;k++)for(i=0;i<3;i++){int j=(i+1)%3;gSP1Quadrangle(OVERLAY_DISP++,k*3+i,k*3+j,(k+1)*3+j,(k+1)*3+i,0);}
    gSP1Triangle(OVERLAY_DISP++,6,7,8,0);
    CLOSE_DISPS(play->state.gfxCtx);
}
static float qmPageScale=1.0f,qmPageX;
static void QM_PageOrigin(float x,float y){
    Matrix_Translate(qmPageX+qmPageScale*x,qmPageScale*y,0,MTXMODE_NEW);
    Matrix_Scale(qmPageScale,qmPageScale,1,MTXMODE_APPLY);
}
static int qmItemsRear;
extern int QuickMenu_Session(void),QuickMenu_ScrollMode(void);
extern void QuickMenu_RecordPose(Mtx* dest,int key,int session);
extern void QuickMenu_SetPoseTime(u32 now);
extern void QuickMenu_RecordRow(int session,int axis,int cx,int cy,int size,int center,int gap,
                                int count,int wrap,int target,float pos,float speed);
extern void QuickMenu_RecordSlot(int key,float rel);
static Mtx* QM_Pose(PlayState* play,int key){
    Mtx* dest=MATRIX_NEWMTX(play->state.gfxCtx);
    if(!qmItemsRear)QuickMenu_RecordPose(dest,key,QuickMenu_Session());
    return dest;
}
static float qmItemsOpacity=1.0f;
static void QM_DrawIcon(PlayState* play,int item,int slot,float px,float py,float size,int baseSize,int alpha,int selected,int equipped,int fade,int id,float equipPulse){
    int x=0,y=0;int ammo=-1,k,len=0,digits[4],key=-1,bs=QM_CFG("KeySize",12,8,24);
    float bx,by,drawSize,dot,off,pulse=QuickMenu_GetBindFeedback(slot);
    const char* arrows[]={gOcarinaBtnIconCLeftTex,gOcarinaBtnIconCDownTex,gOcarinaBtnIconCRightTex};
    if(item<0 || item>=ARRAY_COUNT(gItemIcons))return;
    fade=(int)(fade*qmItemsOpacity+0.5f);
    if(fade<=0)return;
    alpha=alpha*fade/255;
    /* Use Classic's actual icon canvas at rest. Only the matrix changes
     * as a scroll item moves into the center or the floating bubble. */
    if(bs>baseSize)bs=baseSize;
    /* Stable rank ID allows the engine to interpolate the matrix across
     * original game frames; all overlays share the same translation. */
    FrameInterpolation_RecordOpenChild("QuickMenuIcon",id);
    Matrix_Push();
    QM_PageOrigin(px-160.0f-size*0.5f,120.0f-py+size*0.5f);
    float scale=QM_IconScale(size,baseSize);
    Matrix_Scale(scale,scale,1.0f,MTXMODE_APPLY);
    size=(float)baseSize;
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,QM_Pose(play,2*id),G_MTX_MODELVIEW|G_MTX_LOAD);
    gDPSetAlphaCompare(OVERLAY_DISP++,G_AC_NONE);
    gSPClearGeometryMode(OVERLAY_DISP++,G_CULL_BOTH|G_LIGHTING|G_ZBUFFER|G_FOG);
    gSPSetGeometryMode(OVERLAY_DISP++,G_SHADE|G_SHADING_SMOOTH);
    gDPPipeSync(OVERLAY_DISP++);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,alpha);
    gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
    gDPLoadTextureBlock(OVERLAY_DISP++,gItemIcons[item],G_IM_FMT_RGBA,G_IM_SIZ_32b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    OVERLAY_DISP=QM_Quad(play,OVERLAY_DISP,x,y,size,size,32,32);
    CLOSE_DISPS(play->state.gfxCtx);
    if(selected)QM_DrawDiamond(play,x+size*0.5f,y+size*0.5f,size,fade);
    OPEN_DISPS(play->state.gfxCtx);
    switch(item){case ITEM_STICK:case ITEM_NUT:case ITEM_BOMB:case ITEM_BOW:case ITEM_SLINGSHOT:case ITEM_BOMBCHU:case ITEM_BEAN:ammo=AMMO(item);if(ammo<0)ammo=0;break;}
    gDPPipeSync(OVERLAY_DISP++);gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,fade);
    if(ammo>=0){int ds=QM_CFG("AmmoSize",6,6,12);if(ds>size/2)ds=(int)(size/2);do{digits[len++]=ammo%10;ammo/=10;}while(ammo && len<4);for(k=0;k<len;k++)OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)_gAmmoDigit0Tex[digits[len-k-1]],8,8,x+k*(ds-2),y+size-ds,ds,ds);}
    if(slot>=0)for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(gSaveContext.equips.buttonItems[k+1]!=ITEM_NONE && gSaveContext.equips.cButtonSlots[k]==slot){key=k;break;}
    bx=x+size-bs;by=y+2;
    if(bx<x)bx=x;if(by>y+size-bs)by=y+size-bs;
    drawSize=bs*(1.0f+0.45f*pulse);bx-=(drawSize-bs)*0.5f;by-=(drawSize-bs)*0.5f;
    if(key>=0 && key<3){gDPSetCombineLERP(OVERLAY_DISP++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);gDPSetEnvColor(OVERLAY_DISP++,10,10,10,0);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,50+(int)(150*pulse),fade);OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)arrows[key],16,16,bx,by,drawSize,drawSize);}
    else if(key>=3){float dx,dy;dot=drawSize/3.0f;off=(drawSize-dot)/2.0f;dx=key==5?-off:key==6?off:0;dy=key==3?-off:key==4?off:0;
        gDPSetPrimColor(OVERLAY_DISP++,0,0,150+(int)(105*pulse),150+(int)(105*pulse),150+(int)(105*pulse),fade);
        gDPLoadTextureBlock(OVERLAY_DISP++,gDPadTex,G_IM_FMT_IA,G_IM_SIZ_16b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        OVERLAY_DISP=QM_Quad(play,OVERLAY_DISP,bx,by,drawSize,drawSize,32,32);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,fade);
        OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)gButtonBackgroundTex,32,32,bx+off+dx,by+off+dy,dot,dot);
    }
    CLOSE_DISPS(play->state.gfxCtx);
    if(equipped)QM_DrawEquipped(play,x,y,size,fade,equipPulse);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
/* Main items own the layout. Neither arrow visibility nor its offset
 * participates in capacity, center position, slot coordinates or travel. */
#define QM_ARROW_SLOT 9.0f
#define QM_ICON_MARGIN 7.5f
static float QM_ArmFirst(int size,int center,int gap){
    return (center+size)*0.5f+gap;
}
static float QM_ArmExtent(int size,int center,int gap,int count){
    return QM_ArmFirst(size,center,gap)+(count-1)*(size+gap)+size*0.5f+QM_ICON_MARGIN;
}
static int QM_ArmCapacity(float space,int size,int center,int gap,int limit,int total){
    int count=total<limit?total:limit;
    while(count>0 && QM_ArmExtent(size,center,gap,count)>space)count--;
    return count;
}
/* Arrow clearance is measured beyond the icon texture in its axial direction.
 * Account for the selected diamond and for animated corner overlays. */
static float QM_ArrowClearance(float size,int baseSize,int selected,int equipped,float equipPulse,float bindPulse,int ax,int ay){
    float margin=selected?7.35f:0.0f;
    float overlayScale=size/baseSize;
    if(equipped && (ax<0 || ay<0)){
        float base=size*0.25f,rad=base*(1.0f+0.65f*equipPulse)*0.57735027f;
        float ext=(rad+0.9f*overlayScale)*(ay<0?1.0f:0.8660254f)-base*0.25f;
        if(ext>margin)margin=ext;
    }
    if(bindPulse>0.0f && (ax>0 || ay<0)){
        int bs=QM_CFG("KeySize",12,8,24);
        float ext=fminf((float)size,bs*overlayScale)*0.225f*bindPulse;
        if(ext>margin)margin=ext;
    }
    return margin;
}
/* Allocate a local slot from real free space only. Keep the gap setting if
 * possible; reduce it before scaling the secondary arrow. A full slot
 * includes the outline and complete motion envelope. */
static float QM_FitArrow(float free,int offset,float* actualOffset){
    float usable=free-0.25f;
    if(usable<3.0f)return 0.0f;
    *actualOffset=(float)offset;
    if(*actualOffset>usable-QM_ARROW_SLOT)*actualOffset=usable>QM_ARROW_SLOT?usable-QM_ARROW_SLOT:0.0f;
    usable-=*actualOffset;
    return usable>=QM_ARROW_SLOT?1.0f:usable/QM_ARROW_SLOT;
}
/* Each arm has two independent overflow indicators. The translation is
 * recorded under a stable ID for SoH render interpolation. Arrow body and
 * outline remain fully opaque; only the antialias fringe blends. */
static void QM_DrawOverflow(PlayState* play,int d,int inward,float cx,float cy,int size,float clearance,float free,int offset){
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    int sign=inward?-1:1,ax=dx[d]*sign,ay=dy[d]*sign,i,k;
    float actualOffset=0.0f,fit=QM_FitArrow(free,offset,&actualOffset);
    const float w=5.0f;
    if(fit<=0.0f)return;
    float phase=(QuickMenu_NowMs()%1200u)/1200.0f;
    float pulse=0.5f-0.5f*cosf(phase*6.2831853f),shift=(pulse-0.5f)*2.0f;
    const int alpha=(int)(255.0f*qmItemsOpacity+0.5f);
    if(alpha<=0)return;
    /* The 9-unit slot contains the 5-unit body, 1.4-unit fringe and +/-1 motion. */
    float distance=size*0.5f+clearance+actualOffset+QM_ARROW_SLOT*0.5f*fit;
    Vtx* v=Graph_Alloc(play->state.gfxCtx,12*sizeof(Vtx));
    /* Concave single arrow: tip, upper wing, notch, lower wing.
     * Three outlines with transparent fringe, dark gold border and two facets. */
    static const float u[]={0.5f,-0.5f,-0.20f,-0.5f},t[]={0,-0.62f,0,0.62f};
    cx+=ax*(distance+shift*fit);cy+=ay*(distance+shift*fit);
    for(k=0;k<3;k++)for(i=0;i<4;i++){
        float scale=k==0?1.0f+1.4f/w:k==1?1.0f+0.65f/w:1.0f;
        float along=u[i]*w*scale*fit,across=t[i]*w*scale*fit;
        int r=k==2?255:76,g=k==2?(i==1?244:i==3?162:211):48,b=k==2?(i==1?182:i==3?48:98):17;
        QM_Vertex(v+k*4+i,ax*along-ay*across,ay*along+ax*across,0,0,r,g,b,k==0?0:alpha);
    }
    FrameInterpolation_RecordOpenChild("QuickMenuOverflow",d*2+inward);
    Matrix_Push();QM_PageOrigin(cx-160.0f,120.0f-cy);
    Matrix_Scale(1.0f/16.0f,1.0f/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,12,0);
    for(k=0;k<2;k++)for(i=0;i<4;i++){int j=(i+1)%4;gSP1Quadrangle(OVERLAY_DISP++,k*4+i,k*4+j,(k+1)*4+j,(k+1)*4+i,0);}
    gSP1Triangle(OVERLAY_DISP++,8,9,10,0);gSP1Triangle(OVERLAY_DISP++,8,10,11,0);
    CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
/* Center-scroll rendering: all logical entries are unique. The nearest
 * wrapped copy is chosen only once per item. No scissor clipping: an item
 * is drawn only when its entire texture and overlays fit the screen. */
extern int QuickMenu_WrapMode(void),QuickMenu_ActiveAxis(void);
extern int QuickMenu_AxisCount(int a),QuickMenu_AxisTarget(int a),QuickMenu_AxisEntry(int a,int k,int* d,int* n);
extern float QuickMenu_AxisPosition(int a,u32 now,float* speed);
extern float QuickMenu_Join(float from,float target,float speed,float duration,float t,float* velocity);
static void QM_FixedDiamond(PlayState* play,float cx,float cy,float size,int fade){
    const int nominal=32;
    float scale=(size+12.0f)/(nominal+12.0f);
    fade=(int)(fade*qmItemsOpacity+0.5f);if(fade<=0)return;
    FrameInterpolation_RecordOpenChild("QuickMenuFixedDiamond",0);
    Matrix_Push();QM_PageOrigin(cx-160.0f,120.0f-cy);
    Matrix_Scale(scale/16.0f,scale/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,QM_Pose(play,0),G_MTX_MODELVIEW|G_MTX_LOAD);
    CLOSE_DISPS(play->state.gfxCtx);
    QM_DrawDiamond(play,0,0,nominal,fade);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
extern float QuickMenu_TransferShare(int a,int k,u32 now);
extern float QuickMenu_AxisBlend(u32 now,int* entry);
typedef struct { float offset,scale,stretch,amount; int entry; } QM_Bubble;

/* Independent 2 s phase. Only the static rear snapshot uses a fixed phase. */
static QM_Bubble QM_BubbleState(int a,int entry,float blend,u32 now,int size,int center,int gap){
    float t=a?1.0f-blend:blend;
    float u=t,pulse=sinf(3.14159265f*u);
    float reach=QM_ArmFirst(size,center,gap)*0.7683f;
    float clearance=size*0.99f+1.0f;
    QM_Bubble b;
    if(reach<clearance)reach=clearance;
    reach*=1.0f-0.024f*(1.0f-cosf((now%2000u)*0.00314159265f));
    b.offset=(a?1.0f:-1.0f)*reach*u*(1.0f+0.16f*pulse);
    b.scale=0.8f*(0.1f+0.9f*u+1.12f*u*u*(1.0f-u));
    b.stretch=pulse;b.amount=u;b.entry=entry;
    return b;
}

/* Keep the two
 * 15 degree pointer shoulders and sample the other 330 degrees in 62 steps.
 * Local XY remains fixed throughout the animation. */
enum { QM_RING_EDGES=64 };
static void QM_RingPoint(int i,float* x,float* y){
    /* Mirror the half contour about the pointer axis. */
    static const float half[33][2]={
        {0.000000000f,1.360000000f},
        {0.258819045f,0.965925826f},
        {0.347305253f,0.937752132f},
        {0.432796451f,0.901491671f},
        {0.514555400f,0.857457136f},
        {0.591877047f,0.806028263f},
        {0.664094603f,0.747648553f},
        {0.730585295f,0.682821446f},
        {0.790775737f,0.612105983f},
        {0.844146872f,0.536111983f},
        {0.890238451f,0.455494787f},
        {0.928653000f,0.370949601f},
        {0.959059248f,0.283205507f},
        {0.981194986f,0.193019171f},
        {0.994869323f,0.101168322f},
        {0.999964340f,0.008445041f},
        {0.996436098f,-0.084351066f},
        {0.984315024f,-0.176419766f},
        {0.963705644f,-0.266967099f},
        {0.934785685f,-0.355212223f},
        {0.897804540f,-0.440394152f},
        {0.853081118f,-0.521778312f},
        {0.801001094f,-0.598662882f},
        {0.742013585f,-0.670384844f},
        {0.676627273f,-0.736325698f},
        {0.605406021f,-0.795916798f},
        {0.528964010f,-0.848644257f},
        {0.447960443f,-0.894053377f},
        {0.363093860f,-0.931752568f},
        {0.275096113f,-0.961416730f},
        {0.184726056f,-0.982790051f},
        {0.092763002f,-0.995688217f},
        {0.000000000f,-1.000000000f},
    };
    int mirror=i>QM_RING_EDGES/2;
    int index=mirror?QM_RING_EDGES-i:i;
    *x=mirror?-half[index][0]:half[index][0];
    *y=half[index][1];
}
static void QM_DrawBubble(PlayState* play,int a,int cx,int cy,int size,QM_Bubble b,int fade){
    int i,k,base,alpha=(int)(fade*qmItemsOpacity*b.amount);
    float radius=size*0.70f,sign=a?1.0f:-1.0f;
    float r[5]={0,radius-1.2f,radius-0.45f,radius+0.35f,radius+1.15f};
    Vtx* v;
    if(alpha<=0)return;
    v=Graph_Alloc(play->state.gfxCtx,(QM_RING_EDGES+1)*5*sizeof(Vtx));
    if(!v)return;
    for(i=0;i<=QM_RING_EDGES;i++){
        float x,y,shade;
        QM_RingPoint(i,&x,&y);
        shade=sign*(x+y)*0.70710678f;
        for(k=0;k<5;k++){
            int gold=k==2 || k==3;
            /* 128 local units per HUD pixel for subpixel edge precision. */
            QM_Vertex(&v[i*5+k],x*r[k]*8.0f,y*r[k]*8.0f,0,0,gold?255:8,gold?(int)(226-17*shade):28,
                      gold?(int)(138-35*shade):44,k==4?0:gold?alpha:alpha*9/10);
        }
    }
    FrameInterpolation_RecordOpenChild("QuickMenuMemory",a);
    Matrix_Push();
    QM_PageOrigin(cx+b.offset-160.0f,120.0f-cy+b.offset);
    /* Local +Y points down on screen. Rotate the pointer toward the center. */
    Matrix_RotateZ(a?-0.7853981634f:2.3561944902f,MTXMODE_APPLY);
    Matrix_Scale(b.scale*(1.0f-0.21f*b.stretch)/128.0f,
                 b.scale*(1.0f+0.42f*b.stretch)/128.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,QM_Pose(play,1+a),G_MTX_MODELVIEW|G_MTX_LOAD);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);
    for(base=0;base<QM_RING_EDGES;base+=4){
        gSPVertex(OVERLAY_DISP++,v+base*5,25,0);
        for(i=0;i<20;i+=5){
            gSP1Triangle(OVERLAY_DISP++,i,i+1,i+6,0);
            for(k=1;k<4;k++){
                int j=i+k;
                gSP1Quadrangle(OVERLAY_DISP++,j,j+1,j+6,j+5,0);
            }
        }
    }
    CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
static void QM_DrawScrollAxis(PlayState* play,int a,int active,QM_Bubble bubble,u32 now,int cx,int cy,int left,int right,int size,int center,int gap,int limit,int alpha,int offset){
    int total=QuickMenu_AxisCount(a),target=QuickMenu_AxisTarget(a),wrap=QuickMenu_WrapMode();
    int neg=a==0?3:0,pos=a==0?1:2,k,d,n,side,rank,fade;float sz;
    float speed,p=QuickMenu_AxisPosition(a,now,&speed),space[2],edgePos[2]={0,0};
    int track=qmPageScale==1.0f && active && !qmItemsRear && QuickMenu_IsOpen() && !QuickMenu_MapFocus() && bubble.amount==0.0f;
    int cap[2],visible[2],edgeD[2]={-1,-1},edgeN[2]={-1,-1},edgeSize[2]={0,0},settled[2]={1,1};
    space[0]=a==0?cx-left:cy-4;space[1]=a==0?right-cx:236-cy;
    cap[0]=QM_ArmCapacity(space[0],size,center,gap,limit,total>0?total-1:0);
    cap[1]=QM_ArmCapacity(space[1],size,center,gap,limit,total>0?total-1:0);
    if(total<=0){QuickMenu_SetVisibleCount(neg,0);QuickMenu_SetVisibleCount(pos,0);return;}
    if(wrap){
        /* Use both sides' available space, but never duplicate inventory. */
        while(cap[0]+cap[1]>total-1){if(cap[0]>=cap[1])cap[0]--;else cap[1]--;}
    }
    if(track)QuickMenu_RecordRow(QuickMenu_Session(),a,cx,cy,size,center,gap,total,wrap,target,p,speed);
    visible[0]=wrap?cap[0]:(cap[0]<target?cap[0]:target);
    visible[1]=wrap?cap[1]:(cap[1]<total-1-target?cap[1]:total-1-target);
    QuickMenu_SetVisibleCount(neg,visible[0]);QuickMenu_SetVisibleCount(pos,visible[1]);
    for(k=0;k<total;k++){
        int cycle=0;
        float rel=k-p,dist,axial,x,y,v,edge,room,opacity=1.0f;
        float share=bubble.amount>0.0f?QuickMenu_TransferShare(a,k,now):0.0f;
        if(wrap){
            float mid=(cap[1]-cap[0])*0.5f;
            cycle=(int)floorf((rel-mid)/total+0.5f);
            rel-=cycle*total;
            if(rel<=mid-total*0.5f){rel+=total;cycle--;}
        }
        dist=fabsf(rel);side=rel<0?0:1;
        /* The remembered item stays in its original list. Move its one
         * draw call, including ammo and binding overlays, to the bubble. */
        if(share>0.0f){
            float u=bubble.amount*share,travel=QM_ScrollDistance(rel,size,center,gap);
            float weight=1.0f-u;
            float normal=QM_ScrollSize(dist,size,center);
            sz=normal+(size*0.8f-normal)*u;
            x=cx+bubble.offset*share+(a?0:travel*weight);
            y=cy-bubble.offset*share+(a?travel*weight:0);
            if(QuickMenu_AxisEntry(a,k,&d,&n))
                QM_DrawIcon(play,QuickMenu_GetItem(d,n),QuickMenu_GetSlot(d,n),x,y,sz,size,alpha,0,
                    QuickMenu_IsEquipped(d,n),(int)(255*QuickMenu_GetCenterAnimation()),
                    100+d*64+n+(wrap && cycle%2!=0?32:0),QuickMenu_GetEquipFeedback(d,n));
            continue;
        }
        if(dist>cap[side]+0.999f)continue;
        if(!QuickMenu_AxisEntry(a,k,&d,&n))continue;
        sz=QM_ScrollSize(dist,size,center);
        axial=QM_ScrollDistance(rel,size,center,gap);
        if(dist<0.001f){v=QuickMenu_GetCenterAnimation();}
        else{
            rank=(int)ceilf(dist)-1;if(rank<0)rank=0;if(rank>7)rank=7;
            v=QuickMenu_GetAnimation(side?pos:neg,rank);
            if(v<1.0f)settled[side]=0;
            edge=space[side]-sz*0.5f-QM_ICON_MARGIN;
            axial=(side?1.0f:-1.0f)*(fabsf(axial)+(edge-fabsf(axial))*(1.0f-v));
        }
        x=cx+(a==0?axial:0);y=cy+(a==1?axial:0);
        room=space[side]-fabsf(axial)-sz*0.5f-QM_ICON_MARGIN;
        if(room<0 || x-sz*0.5f-QM_ICON_MARGIN<left || x+sz*0.5f+QM_ICON_MARGIN>right || y-sz*0.5f-QM_ICON_MARGIN<4 || y+sz*0.5f+QM_ICON_MARGIN>236)continue;
        /* Fade only while fully on screen; never draw a partial texture. */
        if(dist>cap[side])opacity=1.0f-(dist-cap[side]);
        /* Fade a short circular list at its seam instead of teleporting
         * an opaque icon across the cross. Different cycle IDs prevent
         * the interpolation engine from sweeping a wrapped icon across it. */
        if(wrap && fabsf(p-target)>0.001f){
            float mid=(cap[1]-cap[0])*0.5f;
            float seam=total*0.5f-fabsf(rel-mid);
            if(seam<0.5f)opacity*=seam>0.0f?seam*2.0f:0.0f;
        }
        if(room<3.0f && dist>0.001f)opacity*=0.5f+room/6.0f;
        fade=(int)(255.0f*opacity*(v*3.0f<1.0f?v*3.0f:1.0f));
        if(fade<=0)continue;
        int id=100+d*64+n+(wrap && cycle%2!=0?32:0);
        QM_DrawIcon(play,QuickMenu_GetItem(d,n),QuickMenu_GetSlot(d,n),x,y,sz,size,
            active && dist<0.5f?255:alpha,0,QuickMenu_IsEquipped(d,n),fade,id,QuickMenu_GetEquipFeedback(d,n));
        if(track && v>=1.0f)QuickMenu_RecordSlot(2*id,rel);
        if(dist>0.001f && fabsf(axial)>=edgePos[side]){
            edgePos[side]=fabsf(axial);edgeD[side]=d;edgeN[side]=n;edgeSize[side]=(int)(sz+0.5f);
        }
    }
    if(!wrap && QuickMenu_IsOpen())for(side=0;side<2;side++){
        int hidden=side?target+cap[1]<total-1:target-cap[0]>0;
        int dir=side?pos:neg,ax=a==0?(side?1:-1):0,ay=a==1?(side?1:-1):0;
        float x,y,clearance,free,at=edgePos[side];
        if(!hidden || !settled[side] || fabsf(p-target)>0.001f)continue;
        if(edgeD[side]<0){
            /* No complete item fits this side: place a small indicator at
             * the outer edge only if it cannot collide with the center. */
            float available=space[side]-center*0.5f-QM_ICON_MARGIN;
            if(available>QM_ARROW_SLOT+0.25f){
                float anchor=space[side]-QM_ARROW_SLOT-0.25f;
                QM_DrawOverflow(play,dir,0,cx+ax*anchor,cy+ay*anchor,0,0,QM_ARROW_SLOT+0.25f,0);
            }
            continue;
        }
        d=edgeD[side];n=edgeN[side];sz=edgeSize[side];
        clearance=QM_ArrowClearance(sz,size,0,QuickMenu_IsEquipped(d,n),QuickMenu_GetEquipFeedback(d,n),QuickMenu_GetBindFeedback(QuickMenu_GetSlot(d,n)),ax,ay);
        free=space[side]-at-sz*0.5f-clearance;
        x=cx+ax*at;y=cy+ay*at;
        QM_DrawOverflow(play,dir,0,x,y,sz,clearance,free,offset);
    }
}
static void QM_DrawCenterScroll(PlayState* play,u32 now,int cx,int cy,int left,int right,int size,int center,int gap,int limit,int alpha,int offset){
    int a=QuickMenu_ActiveAxis();float margin=center*0.5f+QM_ICON_MARGIN;
    /* Main icon, not arrows, determines center safety. */
    if(cx<left+margin)cx=(int)ceilf(left+margin);if(cx>right-margin)cx=(int)floorf(right-margin);
    if(cy<4+margin)cy=(int)ceilf(4+margin);if(cy>236-margin)cy=(int)floorf(236-margin);
    {
        int entry,j;
        float blend=QuickMenu_AxisBlend(now,&entry);
        QM_Bubble bubbles[2];
        for(j=0;j<2;j++){
            bubbles[j]=QM_BubbleState(j,j==a?entry:QuickMenu_AxisTarget(j),blend,qmItemsRear?0:now,size,center,gap);
            if(QuickMenu_AxisCount(j)>0)
                QM_DrawBubble(play,j,cx,cy,size,bubbles[j],(int)(255*QuickMenu_GetCenterAnimation()));
        }
        QM_DrawScrollAxis(play,1-a,0,bubbles[1-a],now,cx,cy,left,right,size,center,gap,limit,alpha,offset);
        QM_DrawScrollAxis(play,a,1,bubbles[a],now,cx,cy,left,right,size,center,gap,limit,alpha,offset);
    }
    if(!qmItemsRear && !QuickMenu_MapFocus())QM_FixedDiamond(play,cx,cy,center,(int)(255.0f*QuickMenu_GetCenterAnimation()));
    QuickMenu_LayoutComplete();Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
/* Classic window and cursor states, reset on new menu session. */
extern int QuickMenu_Session(void),QuickMenu_RepeatMs(void),QuickMenu_ClassicStick(void);
extern u32 QuickMenu_RepeatDeadline(void);
static int qmDrawSession=-1,qmClassicInit,qmClassicTarget[4];
/* Inactive arms retain their scroll windows when the cursor changes arms.
 * Only the settled destinations belong in the rear snapshot cache key. */
void QuickMenu_GetClassicTargets(int targets[4]){
    if(qmDrawSession==QuickMenu_Session() && qmClassicInit)
        memcpy(targets,qmClassicTarget,sizeof(qmClassicTarget));
    else
        memset(targets,0,sizeof(qmClassicTarget));
}
static float qmClassicWindow[4],qmCursorX,qmCursorY,qmCursorSize;
static u32 qmClassicTick;
typedef struct { float from,speed,correction,slope; int target,duration,motion,dir,interval; u32 start; } QM_ClassicTrack;
static QM_ClassicTrack qmClassicTrack[4];
static float QM_ClassicSample(QM_ClassicTrack* a,u32 now,float* speed){
    float elapsed=(float)(u32)(now-a->start),duration=(float)a->duration;
    float t=duration<=0?1.0f:elapsed/duration,inv,p,v=0.0f;
    if(t>1.0f)t=1.0f;inv=1.0f-t;
    if(a->motion==1){
        p=a->from+a->speed*elapsed+a->correction*(1.0f+2.0f*t)*inv*inv+a->slope*duration*t*inv*inv;
        v=a->speed;
        if(t<1.0f && duration>0)v+=a->correction*6.0f*t*(t-1.0f)/duration+a->slope*(1.0f-4.0f*t+3.0f*t*t);
        if((a->speed>0 && p>=a->target)||(a->speed<0 && p<=a->target)){p=(float)a->target;v=0;}
    }else if(a->motion==2){
        p=QuickMenu_Join(a->from,(float)a->target,a->speed,duration,t,&v);
    }else{
        p=a->from+(a->target-a->from)*(1.0f-inv*inv*inv);
        if(t<1.0f && duration>0)v=3.0f*(a->target-a->from)*inv*inv/duration;
    }
    if(speed)*speed=v;return p;
}
static void QM_ClassicSettle(QM_ClassicTrack* a,u32 now,int interval){
    float speed,p=QM_ClassicSample(a,now,&speed),rem=a->target-p;int duration=interval*2;
    if(fabsf(rem)<0.0001f){p=(float)a->target;duration=0;speed=0;}
    a->from=p;a->speed=speed;a->start=now;a->duration=duration;a->motion=2;
}
static float QM_ClassicUpdate(QM_ClassicTrack* a,int target,int held,int interval,u32 now,u32 due,int reset,int last){
    float p,speed;int delta;
    if(reset){memset(a,0,sizeof(*a));a->target=target;a->from=(float)target;a->start=now;return a->from;}
    p=QM_ClassicSample(a,now,&speed);
    if(target!=a->target){
        delta=target>a->target?1:-1;
        if(target>0 && target<last && abs(target-a->target)==1 && held==delta && a->dir==delta){
            if(a->motion!=1 || a->interval!=interval || speed==0.0f){
                float late=(float)(u32)(now-(due-(u32)interval));if(late>interval)late=0;
                a->speed=(float)delta/interval;a->from=target-delta*(1.5f-late/interval);
                a->correction=p-a->from;a->slope=speed-a->speed;a->start=now;a->duration=interval*2;a->motion=1;
            }
        }else{
            a->from=p;a->start=now;a->duration=interval*2;a->speed=speed;
            a->motion=fabsf(speed)>0.000001f?2:0;
        }
        a->target=target;a->dir=delta;a->interval=interval;
    }else if(a->motion==1 && (held!=a->dir || interval!=a->interval))QM_ClassicSettle(a,now,interval);
    if(held!=a->dir)a->dir=0;
    return QM_ClassicSample(a,now,NULL);
}
static float QM_ClassicEase(float from,float to,float dt,float interval){
    float p=1.0f-expf(-dt*4.0f/interval);
    float v=from+(to-from)*p;
    return fabsf(v-to)<0.03f?to:v;
}
static void QM_DrawItems(PlayState* play,int rear,float opacity){
    qmItemsRear=rear;qmItemsOpacity=opacity;
    int d,j,n,start,cap,space,selected=QuickMenu_GetIndex(),dir=QuickMenu_GetDir();
    int size=QM_CFG("IconSize",24,16,36),center=QM_CFG("CenterSize",32,20,48),gap=QM_CFG("Gap",8,4,20),step=size+gap;
    int offset=2;
    u32 now=QuickMenu_NowMs();float dt,interval=(float)QuickMenu_RepeatMs(),cursorX,cursorY,cursorSize;
    int left=OTRGetRectDimensionFromLeftEdge(0)+4,right=OTRGetRectDimensionFromRightEdge(320)-4;
    int cx=QM_CFG("X",160,80,240),cy=QM_CFG("Y",120,80,160),limit=8,alpha=255;
    if(!QuickMenu_IsVisible() || play->pauseCtx.state || play->pauseCtx.debugState || R_PAUSE_MENU_MODE!=0)return;
    if(!rear)QuickMenu_SetPoseTime(now);
    if(QuickMenu_ScrollMode()){
        func_8008A994(&play->interfaceCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
        QM_DrawCenterScroll(play,now,cx,cy,left,right,size,center,gap,limit,alpha,offset);return;
    }
    /* Center safety is based only on main items, never arrow settings. */
    {
        float need[4];
        for(d=0;d<4;d++){
            n=QuickMenu_GetCount(d);
            need[d]=n>0?QM_ArmExtent(size,center,gap,1):center*0.5f+QM_ICON_MARGIN;
        }
        if(cx<left+need[3])cx=(int)ceilf(left+need[3]);
        if(cx>right-need[1])cx=(int)floorf(right-need[1]);
        if(cy<4+need[0])cy=(int)ceilf(4+need[0]);
        if(cy>236-need[2])cy=(int)floorf(236-need[2]);
    }
    func_8008A994(&play->interfaceCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    if(qmDrawSession!=QuickMenu_Session()){
        qmDrawSession=QuickMenu_Session();qmClassicInit=0;qmClassicTick=now;
        for(d=0;d<4;d++){qmClassicWindow[d]=0;qmClassicTarget[d]=0;}
    }
    dt=(float)(u32)(now-qmClassicTick);if(dt>100.0f)dt=100.0f;qmClassicTick=now;
    cursorX=cx;cursorY=cy;cursorSize=center;
    for(d=0;d<4;d++){
        float first,edge;int inner,outer,allArrived=1;
        n=QuickMenu_GetCount(d);space=d==0?cy-4:d==1?right-cx:d==2?236-cy:cx-left;
        cap=QM_ArmCapacity(space,size,center,gap,limit,n);
        QuickMenu_SetVisibleCount(d,cap);if(cap<=0)continue;
        start=qmClassicTarget[d];if(start>n-cap)start=n-cap;if(start<0)start=0;
        if(dir==d){if(selected<start)start=selected;if(selected>=start+cap)start=selected-cap+1;}
        qmClassicTarget[d]=start;
        {int stick=QuickMenu_ClassicStick(),held=dir==d?(stick==d?1:stick==(d+2)%4?-1:0):0;
         qmClassicWindow[d]=QM_ClassicUpdate(&qmClassicTrack[d],start,held,(int)interval,now,QuickMenu_RepeatDeadline(),!qmClassicInit || qmClassicWindow[d]>n-cap,n-cap);}
        if(qmClassicWindow[d]<0)qmClassicWindow[d]=0;
        if(qmClassicWindow[d]>n-cap)qmClassicWindow[d]=(float)(n-cap);
        inner=start>0;outer=start+cap<n;
        first=QM_ArmFirst(size,center,gap);edge=space-size*0.5f-QM_ICON_MARGIN;
        if(fabsf(qmClassicWindow[d]-start)>0.001f)allArrived=0;
        for(j=0;j<n;j++){
            int fade,rank;float rel=j-qmClassicWindow[d],target,off,x,y,v,opacity=1.0f;
            /* Fully drawn icons only. Fade at the inner/outer window ends,
             * never clip a texture or move the main layout for arrows. */
            {int visualStart=(int)floorf(qmClassicWindow[d]+0.5f);
             if(j<visualStart || j>=visualStart+cap)continue;}
            if(rel<0.0f)opacity=1.0f+2.0f*rel;
            if(rel>cap-1.0f)opacity=1.0f-2.0f*(rel-(cap-1));
            if(opacity<=0.0f)continue;
            /* Incoming/outgoing icons cannot enter the central icon area. */
            if(first+rel*step<(center+size)*0.5f+0.25f)continue;
            rank=(int)floorf(rel+0.5f);if(rank<0)rank=0;if(rank>7)rank=7;
            target=first+rel*step;v=QuickMenu_GetAnimation(d,rank);
            if(v<1.0f)allArrived=0;
            off=target+(edge-target)*(1.0f-v);
            x=cx+(d==1?off:d==3?-off:0);y=cy+(d==2?off:d==0?-off:0);
            if(x-size*0.5f-QM_ICON_MARGIN<left || x+size*0.5f+QM_ICON_MARGIN>right || y-size*0.5f-QM_ICON_MARGIN<4 || y+size*0.5f+QM_ICON_MARGIN>236)continue;
            fade=(int)(255.0f*opacity*(v*3.0f<1.0f?v*3.0f:1.0f));
            if(fade<=0)continue;
            QM_DrawIcon(play,QuickMenu_GetItem(d,j),QuickMenu_GetSlot(d,j),x,y,size,size,alpha,0,QuickMenu_IsEquipped(d,j),fade,500+d*32+j,QuickMenu_GetEquipFeedback(d,j));
        }
        if(dir==d){float rel=selected-qmClassicWindow[d],target,v;
            if(rel<0)rel=0;if(rel>cap-1)rel=cap-1;
            target=first+rel*step;v=QuickMenu_GetAnimation(d,(int)floorf(rel+0.5f));
            target+=(edge-target)*(1.0f-v);
            cursorX=cx+(d==1?target:d==3?-target:0);cursorY=cy+(d==2?target:d==0?-target:0);cursorSize=size;
        }
        /* Draw only active slots, anchored to the actual end icon. Both
         * may be present. Wait for the arm to settle so no moving icon
         * passes through a live arrow slot during entry/exit. */
        if(allArrived && QuickMenu_IsOpen())for(j=0;j<2;j++){
            int rank=j?0:cap-1;
            int hidden=j?inner:outer;
            float off=first+rank*step;
            float x=cx+(d==1?off:d==3?-off:0),y=cy+(d==2?off:d==0?-off:0);
            if(hidden){
                int ax=(d==1?1:d==3?-1:0)*(j?-1:1),ay=(d==2?1:d==0?-1:0)*(j?-1:1);
                int idx=start+rank,slot=QuickMenu_GetSlot(d,idx);
                float clearance=QM_ArrowClearance(size,size,dir==d && selected==idx,QuickMenu_IsEquipped(d,idx),
                    QuickMenu_GetEquipFeedback(d,idx),QuickMenu_GetBindFeedback(slot),ax,ay);
                float free;
                if(j){
                    float centerClear=QM_ArrowClearance(center,center,dir<0,QuickMenu_IsCenterEquipped(),
                        QuickMenu_GetCenterEquipFeedback(),QuickMenu_GetBindFeedback(QuickMenu_GetCenterSlot()),-ax,-ay);
                    free=first-size*0.5f-center*0.5f-clearance-centerClear;
                }else free=space-off-size*0.5f-clearance;
                QM_DrawOverflow(play,d,j,x,y,size,clearance,free,offset);
            }
        }
    }
    QM_DrawIcon(play,QuickMenu_GetCenter(),QuickMenu_GetCenterSlot(),cx,cy,center,center,255,0,QuickMenu_IsCenterEquipped(),(int)(255.0f*QuickMenu_GetCenterAnimation()),32,QuickMenu_GetCenterEquipFeedback());
    if(!qmClassicInit){qmCursorX=cursorX;qmCursorY=cursorY;qmCursorSize=cursorSize;qmClassicInit=1;}
    else {qmCursorX=QM_ClassicEase(qmCursorX,cursorX,dt,interval*2.0f);qmCursorY=QM_ClassicEase(qmCursorY,cursorY,dt,interval*2.0f);qmCursorSize=QM_ClassicEase(qmCursorSize,cursorSize,dt,interval*2.0f);}
    if(!qmItemsRear && !QuickMenu_MapFocus())QM_FixedDiamond(play,qmCursorX,qmCursorY,qmCursorSize,(int)(255.0f*QuickMenu_GetCenterAnimation()));
    QuickMenu_LayoutComplete();
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}

/* Cache only the settled classic windows, never an intermediate scroll. */
int QuickMenu_RearItemsSettled(void){
    int d;
    if(QuickMenu_ScrollMode())return 1;
    if(qmDrawSession!=QuickMenu_Session() || !qmClassicInit)return 0;
    for(d=0;d<4;d++)if(fabsf(qmClassicWindow[d]-qmClassicTarget[d])>0.001f)return 0;
    return 1;
}

/* V0.8 native dungeon map resources; same ordering as upstream pause map. */
static void* qmDungeonTexs[] = {
    gDekuTreePauseScreenMapFloor3LeftTex,
    gDekuTreePauseScreenMapFloor3RightTex,
    gDekuTreePauseScreenMapFloor2LeftTex,
    gDekuTreePauseScreenMapFloor2RightTex,
    gDekuTreePauseScreenMapFloor1LeftTex,
    gDekuTreePauseScreenMapFloor1RightTex,
    gDekuTreePauseScreenMapBasement1LeftTex,
    gDekuTreePauseScreenMapBasement1RightTex,
    gDekuTreePauseScreenMapBasement2LeftTex,
    gDekuTreePauseScreenMapBasement2RightTex,
    gDodongosCavernPauseScreenMapFloor2LeftTex,
    gDodongosCavernPauseScreenMapFloor2RightTex,
    gDodongosCavernPauseScreenMapFloor1LeftTex,
    gDodongosCavernPauseScreenMapFloor1RightTex,
    gJabuPauseScreenMapFloor1LeftTex,
    gJabuPauseScreenMapFloor1RightTex,
    gJabuPauseScreenMapBasement1LeftTex,
    gJabuPauseScreenMapBasement1RightTex,
    gForestTemplePauseScreenMapFloor2LeftTex,
    gForestTemplePauseScreenMapFloor2RightTex,
    gForestTemplePauseScreenMapFloor1LeftTex,
    gForestTemplePauseScreenMapFloor1RightTex,
    gForestTemplePauseScreenMapBasement1LeftTex,
    gForestTemplePauseScreenMapBasement1RightTex,
    gForestTemplePauseScreenMapBasement2LeftTex,
    gForestTemplePauseScreenMapBasement2RightTex,
    gFireTemplePauseScreenMapFloor5LeftTex,
    gFireTemplePauseScreenMapFloor5RightTex,
    gFireTemplePauseScreenMapFloor4LeftTex,
    gFireTemplePauseScreenMapFloor4RightTex,
    gFireTemplePauseScreenMapFloor3LeftTex,
    gFireTemplePauseScreenMapFloor3RightTex,
    gFireTemplePauseScreenMapFloor2LeftTex,
    gFireTemplePauseScreenMapFloor2RightTex,
    gFireTemplePauseScreenMapFloor1LeftTex,
    gFireTemplePauseScreenMapFloor1RightTex,
    gWaterTemplePauseScreenMapFloor3LeftTex,
    gWaterTemplePauseScreenMapFloor3RightTex,
    gWaterTemplePauseScreenMapFloor2LeftTex,
    gWaterTemplePauseScreenMapFloor2RightTex,
    gWaterTemplePauseScreenMapFloor1LeftTex,
    gWaterTemplePauseScreenMapFloor1RightTex,
    gWaterTemplePauseScreenMapBasement1LeftTex,
    gWaterTemplePauseScreenMapBasement1RightTex,
    gSpiritTemplePauseScreenMapFloor4LeftTex,
    gSpiritTemplePauseScreenMapFloor4RightTex,
    gSpiritTemplePauseScreenMapFloor3LeftTex,
    gSpiritTemplePauseScreenMapFloor3RightTex,
    gSpiritTemplePauseScreenMapFloor2LeftTex,
    gSpiritTemplePauseScreenMapFloor2RightTex,
    gSpiritTemplePauseScreenMapFloor1LeftTex,
    gSpiritTemplePauseScreenMapFloor1RightTex,
    gShadowTemplePauseScreenMapBasement1LeftTex,
    gShadowTemplePauseScreenMapBasement1RightTex,
    gShadowTemplePauseScreenMapBasement2LeftTex,
    gShadowTemplePauseScreenMapBasement2RightTex,
    gShadowTemplePauseScreenMapBasement3LeftTex,
    gShadowTemplePauseScreenMapBasement3RightTex,
    gShadowTemplePauseScreenMapBasement4LeftTex,
    gShadowTemplePauseScreenMapBasement4RightTex,
    gBottomOfTheWellPauseScreenMapBasement1LeftTex,
    gBottomOfTheWellPauseScreenMapBasement1RightTex,
    gBottomOfTheWellPauseScreenMapBasement2LeftTex,
    gBottomOfTheWellPauseScreenMapBasement2RightTex,
    gBottomOfTheWellPauseScreenMapBasement3LeftTex,
    gBottomOfTheWellPauseScreenMapBasement3RightTex,
    gIceCavernPauseScreenMapFloor1LeftTex,
    gIceCavernPauseScreenMapFloor1RightTex,
};
static void* qmDungeonTitleTexs[] = {
        gPauseDekuTitleENGTex, gPauseDodongoTitleENGTex,   gPauseJabuTitleENGTex,   gPauseForestTitleENGTex,
        gPauseFireTitleENGTex, gPauseWaterTitleENGTex,     gPauseSpiritTitleENGTex, gPauseShadowTitleENGTex,
        gPauseBotWTitleENGTex, gPauseIceCavernTitleENGTex,

        gPauseDekuTitleGERTex, gPauseDodongoTitleGERTex,   gPauseJabuTitleGERTex,   gPauseForestTitleGERTex,
        gPauseFireTitleGERTex, gPauseWaterTitleGERTex,     gPauseSpiritTitleGERTex, gPauseShadowTitleGERTex,
        gPauseBotWTitleGERTex, gPauseIceCavernTitleGERTex,

        gPauseDekuTitleFRATex, gPauseDodongoTitleFRATex,   gPauseJabuTitleFRATex,   gPauseForestTitleFRATex,
        gPauseFireTitleFRATex, gPauseWaterTitleFRATex,     gPauseSpiritTitleFRATex, gPauseShadowTitleFRATex,
        gPauseBotWTitleFRATex, gPauseIceCavernTitleFRATex,

        gPauseDekuTitleJPNTex, gPauseDodongoTitleJPNTex,   gPauseJabuTitleJPNTex,   gPauseForestTitleJPNTex,
        gPauseFireTitleJPNTex, gPauseWaterTitleJPNTex,     gPauseSpiritTitleJPNTex, gPauseShadowTitleJPNTex,
        gPauseBotWTitleJPNTex, gPauseIceCavernTitleJPNTex,
#if QM_HAS_CHINESE_TITLES
        // LANGUAGE_CHI
        gPauseDekuTitleCHITex, gPauseDodongoTitleCHITex,   gPauseJabuTitleCHITex,   gPauseForestTitleCHITex,
        gPauseFireTitleCHITex, gPauseWaterTitleCHITex,     gPauseSpiritTitleCHITex, gPauseShadowTitleCHITex,
        gPauseBotWTitleCHITex, gPauseIceCavernTitleCHITex,
#endif
    };
static void* qmFloorIconTexs[] = {
        gDungeonMapBlankFloorButtonTex, gDungeonMap8FButtonTex, gDungeonMap7FButtonTex, gDungeonMap6FButtonTex,
        gDungeonMap5FButtonTex,         gDungeonMap4FButtonTex, gDungeonMap3FButtonTex, gDungeonMap2FButtonTex,
        gDungeonMap1FButtonTex,         gDungeonMapB1ButtonTex, gDungeonMapB2ButtonTex, gDungeonMapB3ButtonTex,
        gDungeonMapB4ButtonTex,         gDungeonMapB5ButtonTex, gDungeonMapB6ButtonTex, gDungeonMapB7ButtonTex,
        gDungeonMapB8ButtonTex,
    };
static void* qmDungeonItemTexs[] = {
        gQuestIconDungeonBossKeyTex,
        gQuestIconDungeonCompassTex,
        gQuestIconDungeonMapTex,
    };
extern int QuickMenu_MapAvailable(void),QuickMenu_MapFocus(void),QuickMenu_MapFloor(void),QuickMenu_MapSide(void),QuickMenu_MapItem(void),QuickMenu_MapFloorVisible(int f);
extern float QuickMenu_MapFrontAlpha(void);
extern int QuickMenu_PagePose(int id,float* x,float* scale,float* alpha,float* z),QuickMenu_PageFront(void);
extern float QuickMenu_PageTransition(void);
extern PauseMapMarksData gPauseMapMarkDataTable[],gPauseMapMarkDataTableMasterQuest[];
static Gfx* QM_MapSolid(PlayState* play,Gfx* dl,float x,float y,float w,float h,int r,int g,int b,int alpha){
    int i;Vtx* v=Graph_Alloc(play->state.gfxCtx,4*sizeof(Vtx));
    for(i=0;i<4;i++)QM_Vertex(v+i,x+((i==1||i==2)?w:0),y+(i>=2?h:0),0,0,r,g,b,alpha);
    dl=QM_ShapeMode(dl);gSPVertex(dl++,v,4,0);gSP1Quadrangle(dl++,0,1,2,3,0);return dl;
}
/* Original pause-menu four corner textures, fixed size, no floor enlargement. */
static Gfx* QM_MapCursor(PlayState* play,Gfx* dl,float x,float y,float w,float h,int alpha){
    static const void* tex[]={gPauseMenuCursorTopLeftTex,gPauseMenuCursorTopRightTex,
        gPauseMenuCursorBottomLeftTex,gPauseMenuCursorBottomRightTex};
    int i;const float s=h<18.0f?5.25f:7.5f;
    gDPPipeSync(dl++);
    gDPSetCombineLERP(dl++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,
        PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);
    int pulse=128+(int)(127*sinf(QuickMenu_NowMs()*0.006f));
    gDPSetPrimColor(dl++,0,0,120+pulse/2,160+pulse/3,255,alpha);gDPSetEnvColor(dl++,0,0,0,255);
    for(i=0;i<4;i++){
        gDPLoadTextureBlock_4b(dl++,tex[i],G_IM_FMT_IA,16,16,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,x+((i&1)?w-s:0),y+((i&2)?h-s:0),s,s,16,16);
    }
    return dl;
}
/* Port of KaleidoScope_UpdateCursorSize (dungeon floor branch) and
 * KaleidoScope_DrawCursor. Original 16x16 IA4 corners, not solid L shapes.
 * All positions are translated/scaled into QuickMenu's private geometry;
 * the native PauseContext and cursor animation state are never accessed. */
static Gfx* QM_NativeFloorCursor(PlayState* play,Gfx* dl,float x,float y,float scale,int alpha){
    static const void* tex[]={gPauseMenuCursorTopLeftTex,gPauseMenuCursorTopRightTex,
        gPauseMenuCursorBottomLeftTex,gPauseMenuCursorBottomRightTex};
    int i;
    gDPPipeSync(dl++);
    gDPSetCombineLERP(dl++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,
        PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);
    gDPSetPrimColor(dl++,0,0,255,255,255,alpha);gDPSetEnvColor(dl++,0,0,0,255);
    for(i=0;i<4;i++){
        gDPLoadTextureBlock_4b(dl++,tex[i],G_IM_FMT_IA,16,16,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,x+(-6+((i&1)?19:0))*scale,y+(-5+((i&2)?7:0))*scale,16*scale,16*scale,16,16);
    }
    gDPPipeSync(dl++);gDPSetEnvColor(dl++,0,0,0,255);
    return dl;
}
/* Native floor column from z_kaleido_map_PAL.c and D_8082AE98 /
 * D_8082AF14 / D_8082AF50 / D_8082AFCC in z_kaleido_scope_PAL.c.
 * The native coordinates (-88, 50-14*i), Link (-106,49-14*i)
 * and boss (-62,skullFloorIconY) are transformed as one group.
 * Use only QuickMenu selection/visibility and local frame vertices. */
static Gfx* QM_DrawNativeFloors(PlayState* play,Gfx* dl,int m,int f,float x,float originY,float scale,int a,int cursor){
    int i,fid;float yy;
    gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,255,200,a);
    for(i=0;i<8;i++){
        if(i==f || !QuickMenu_MapFloorVisible(i))continue;
        fid=gMapData->floorID[m][i];if(fid<=0 || fid>=ARRAY_COUNT(qmFloorIconTexs))continue;
        yy=originY-(50-14*i)*scale;
        gDPLoadTextureBlock(dl++,qmFloorIconTexs[fid],G_IM_FMT_IA,G_IM_SIZ_8b,24,16,0,G_TX_WRAP|G_TX_NOMIRROR,G_TX_WRAP|G_TX_NOMIRROR,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,x,yy,24*scale,16*scale,24,16);
    }
    fid=gMapData->floorID[m][f];
    if(QuickMenu_MapFloorVisible(f) && fid>0 && fid<ARRAY_COUNT(qmFloorIconTexs)){
        gDPPipeSync(dl++);gDPSetPrimColor(dl++,0,0,150,150,255,a);
        gDPLoadTextureBlock(dl++,qmFloorIconTexs[fid],G_IM_FMT_IA,G_IM_SIZ_8b,24,16,0,G_TX_WRAP|G_TX_NOMIRROR,G_TX_WRAP|G_TX_NOMIRROR,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        /* z_kaleido_map_PAL.c: after anchoring the cursor to the unexpanded
         * floor quad, the native floor focus moves left/top by 2 and
         * right/bottom by 4. Preserve the original 24x16 texture coordinates.
         * The rear snapshot and item-column focus retain the base geometry. */
        yy=originY-(50-14*f)*scale;
        if(cursor){
            dl=QM_Quad(play,dl,x-2*scale,yy-2*scale,30*scale,22*scale,24,16);
        }else{
            dl=QM_Quad(play,dl,x,yy,24*scale,16*scale,24,16);
        }
    }
    gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,255,255,a);
    i=VREG(30);
    if(i>=0 && i<8 && gMapData->floorID[m][i]){
        gDPLoadTextureBlock(dl++,gDungeonMapLinkHeadTex,G_IM_FMT_RGBA,G_IM_SIZ_16b,16,16,0,G_TX_WRAP|G_TX_NOMIRROR,G_TX_WRAP|G_TX_NOMIRROR,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,x-18*scale,originY-(49-14*i)*scale,16*scale,16*scale,16,16);
    }
    if(CHECK_DUNGEON_ITEM(DUNGEON_COMPASS,m) && gMapData->skullFloorIconY[m]!=-99){
        gDPLoadTextureBlock(dl++,gDungeonMapSkullTex,G_IM_FMT_RGBA,G_IM_SIZ_16b,16,16,0,G_TX_WRAP|G_TX_NOMIRROR,G_TX_WRAP|G_TX_NOMIRROR,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,x+26*scale,originY-gMapData->skullFloorIconY[m]*scale,16*scale,16*scale,16,16);
    }
    if(cursor && QuickMenu_MapFloorVisible(f) && fid>0 && fid<ARRAY_COUNT(qmFloorIconTexs))
        dl=QM_NativeFloorCursor(play,dl,x,originY-(50-14*f)*scale,scale,a);
    return dl;
}
extern u8 gAreaGsFlags[];
/* Native pulse: z_kaleido_map_PAL.c, 20 integer steps per phase.
 * Keep a private TLUT for every phase. Use the native tracked room index
 * directly, without registering mutable replacement textures. Index 0 is
 * reserved for transparent pixels; index 14 is the native pulse slot.
 * Rear snapshots use a separate stable TLUT and never advance the pulse. */
static u8 qmPulsePalettes[40][32],qmRearPalette[32];
static int qmPulseIndex,qmPulseSession=-1;
static int QM_IsRoomPaletteIndex(int index){return index>0 && index<14;}
static void QM_BuildPulsePalettes(const u8* base,int roomIndex){
    static const int targets[2][3]={{0,80/8,255/8},{0,200/8,140/8}};
    int r=0,g=200/8,b=140/8,stage,timer,i=0;
    memcpy(qmRearPalette,base,32);
    for(stage=0;stage<2;stage++)for(timer=20;timer>0;timer--,i++){
        int rgba16;
        r-=(r-targets[stage][0])/timer;
        g-=(g-targets[stage][1])/timer;
        b-=(b-targets[stage][2])/timer;
        rgba16=((r&31)<<11)|((g&31)<<6)|((b&31)<<1)|1;
        memcpy(qmPulsePalettes[i],base,32);
        if(QM_IsRoomPaletteIndex(roomIndex)){
            qmPulsePalettes[i][2*roomIndex]=(u8)(rgba16>>8);
            qmPulsePalettes[i][2*roomIndex+1]=(u8)rgba16;
        }
    }
    if(QM_IsRoomPaletteIndex(roomIndex)){
        qmRearPalette[2*roomIndex]=qmPulsePalettes[0][2*roomIndex];
        qmRearPalette[2*roomIndex+1]=qmPulsePalettes[0][2*roomIndex+1];
    }
}
static int QM_MapPalette(PlayState* play,int m,int f,u8* palette){
    int i,room,k;memset(palette,0,32);
    if(CHECK_DUNGEON_ITEM(DUNGEON_MAP,m))palette[31]=1;
    for(i=0;i<gMapData->maxPaletteCount[m] && i<14;i++){
        room=gMapData->paletteRoom[m][f][i];
        if(room<0 || room>=32 || !(gSaveContext.sceneFlags[m].rooms & gBitFlags[room]))continue;
        k=gMapData->roomPalette[m][room];if(!QM_IsRoomPaletteIndex(k))continue;
        palette[2*k]=2;palette[2*k+1]=0xBF;
    }
    if(f==VREG(30) && play->interfaceCtx.mapRoomNum>=0 &&
       play->sceneNum>=SCENE_DEKU_TREE && play->sceneNum<=SCENE_TREASURE_BOX_SHOP){
        /* Map_SetPaletteData tracks the native room palette before map-room
         * remapping. Re-deriving it from mapRoomNum can select a different
         * room or an unused zero entry (transparent background). */
        k=play->interfaceCtx.mapPaletteIndex;
        if(QM_IsRoomPaletteIndex(k) && palette[2*k]==2 && palette[2*k+1]==0xBF)return k;
    }
    return -1;
}
/* Native pause owns the mutable replacements. Release tracked registrations
 * before native buffers are reused/freed and when native pause closes; QM
 * entry is a defensive fallback for unusual pause exits. Preserve original
 * OTR/HD lookup, and keep QM TLUT and selection independent. */
static int qmMapTextureIndex=-1, qmMapTextureAlt=-1;
static u8 qmNativeMapRegistered[ARRAY_COUNT(qmDungeonTexs)];
static u8 qmLastPalette[32];
static int qmLastPulseRoom=-2;
void QuickMenu_RecordNativeMapTexture(const char* name){
    int i;if(!name)return;
    for(i=0;i<ARRAY_COUNT(qmDungeonTexs);i++)if(strcmp(name,(const char*)qmDungeonTexs[i])==0){qmNativeMapRegistered[i]=1;break;}
}
void QuickMenu_ClearNativeMapTextures(void){
    int i;
    for(i=0;i<ARRAY_COUNT(qmDungeonTexs);i++)if(qmNativeMapRegistered[i]){
        qmNativeMapRegistered[i]=0;
        Gfx_UnregisterBlendedTexture((const char*)qmDungeonTexs[i]);
        Gfx_TextureCacheDelete((const u8*)qmDungeonTexs[i]);
    }
    qmMapTextureIndex=-1;qmMapTextureAlt=-1;
}
static int QM_ShowChest(PlayState* play,int flag){
    /* As in the native pause map, boss scenes have their own chest flags
     * and cannot report the parent dungeon's opened chests. */
    if(play->sceneNum>=SCENE_DEKU_TREE_BOSS && play->sceneNum<=SCENE_SHADOW_TEMPLE_BOSS)return 0;
    return flag<0 || !Flags_GetTreasure(play,flag);
}
/* Opt-in diagnostics only. Avoid synchronous disk I/O during normal draws. */
#if defined(QUICKMENU_MAP_TRACE)
static void QM_MapTrace(const char* stage,int m,int f,int lang,int idx,int rear){
    static int session=-1, count=0;
    int current=QuickMenu_Session();
    if(session!=current){session=current;count=0;}
    if(count++>=180)return;
    FILE* fp=fopen("QuickMenu-map-debug.log","a");
    if(fp){fprintf(fp,"session=%d stage=%s map=%d floor=%d lang=%d idx=%d rear=%d\n",current,stage,m,f,lang,idx,rear);fflush(fp);fclose(fp);}
}
#else
#define QM_MapTrace(...) ((void)0)
#endif
extern int QuickMenu_MusicEnabled(void),QuickMenu_MusicFront(void),QuickMenu_Song(void);
extern int QuickMenu_SongWidth(void),QuickMenu_KeyAlpha(int i);
extern int QuickMenu_Learned(int i),QuickMenu_SongKeys(int* keys);
extern void* QuickMenu_SongTitle(int song);
extern int QuickMenu_SongPlaying(void);
extern float QuickMenu_KeyScale(int i);
/* 1600x900 reference layout, in the same 240-high HUD space as the item page.
 * The staff artwork is inset to 90% within that layout. The page itself
 * scales once more as a unit, including the title, cursor and playback row. */
static float QM_StaffX(float x){return (x-640.0f)*0.24f;}
static float QM_StaffY(float y){return y*0.24f-51.2f;}
static float QM_NoteX(int i){return (i%6-2.5f)*38.64f;}
static float QM_NoteY(int i){return QM_StaffY(94+152*(i/6))-7.47f;}

/* @SCORE_ART@ */
/* Sample the inner 62 pixels of each tile. Adjacent tiles share the
 * filtering border and the same edge coordinates, even during scaling. */
static Gfx* QM_ScoreArt(PlayState* play,Gfx* dl,u8* pixels,int cols,int rows,
                        float left,float top,float w,float h,int alpha,int gold){
    Vtx* v=Graph_Alloc(play->state.gfxCtx,cols*rows*4*sizeof(Vtx));
    gDPPipeSync(dl++);
    gDPSetTextureFilter(dl++,G_TF_BILERP);
    gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,gold?223:249,gold?150:229,alpha);
    for(int i=0;i<cols*rows;i++,v+=4){
        for(int k=0;k<4;k++){
            int u=(k==1 || k==2),t=k>=2;
            QM_Vertex(v+k,left+w*(i%cols+u)/cols,top+h*(i/cols+t)/rows,
                      (1+62*u)*32,(1+62*t)*32,255,255,255,255);
        }
        gDPLoadTextureBlock(dl++,pixels+i*4096,G_IM_FMT_IA,G_IM_SIZ_8b,64,64,0,
            G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPVertex(dl++,v,4,0);
        gSP1Quadrangle(dl++,0,1,2,3,0);
    }
    return dl;
}
static Gfx* QM_DrawStaff(PlayState* play,Gfx* dl,int pageAlpha){
    static const int stops[][5]={
        /* x, red, green, blue, opacity */
        {0,255,220,136,0},{57,255,233,172,100},{145,250,220,152,94},
        {277,233,190,121,80},{668,255,241,189,100},{1008,236,189,125,80},
        {1115,246,210,148,91},{1210,255,232,170,100},{1260,255,220,136,0}
    };
    enum { COUNT=ARRAY_COUNT(stops), ROW=2*COUNT+4 };
    int alpha=(pageAlpha*70+50)/100;
    Vtx* v=Graph_Alloc(play->state.gfxCtx,5*ROW*sizeof(Vtx));
    dl=QM_ShapeMode(dl);
    for(int row=0;row<5;row++,v+=ROW){
        float y=QM_StaffY(18+76*row);
        for(int j=0;j<COUNT;j++){
            const int* s=stops[j];
            float half=0.588f*(s[0]<145?s[0]:s[0]>1115?1260-s[0]:145)/145;
            for(int side=0;side<2;side++)
                QM_Vertex(v+2*j+side,QM_StaffX(s[0]),y+(side?half:-half),0,0,
                          s[1],s[2],s[3],alpha*s[4]/100);
        }
        int k=2*COUNT;
        QM_Vertex(v+k,QM_StaffX(1218),y,0,0,255,228,161,alpha);
        QM_Vertex(v+k+1,QM_StaffX(1228),y-1.2f,0,0,255,228,161,alpha);
        QM_Vertex(v+k+2,QM_StaffX(1238),y,0,0,255,228,161,alpha);
        QM_Vertex(v+k+3,QM_StaffX(1228),y+1.2f,0,0,255,228,161,alpha);
        gSPVertex(dl++,v,ROW,0);
        for(int j=0;j<k-2;j+=2)gSP1Quadrangle(dl++,j,j+1,j+3,j+2,0);
        gSP1Quadrangle(dl++,k,k+1,k+2,k+3,0);
    }
    return QM_ScoreArt(play,dl,qmClefTiles,2,6,QM_StaffX(0),QM_StaffY(0),128*.24f,340*.24f,alpha,1);
}
static Gfx* QM_ScoreTitle(PlayState* play,Gfx* dl,int song,int alpha){
#if QM_HAS_CHINESE_TITLES
    /* All CN titles use the same baked Noto Sans CJK SC face and outline.
     * One 64x64 IA8 tile per character, in QuickMenu selection order. */
    if(gSaveContext.language==LANGUAGE_CHI){
        static const u8 first[]={0,6,11,16,20,23,27,33,40,45,50,55,60};
        if(song<0 || song>=12 || alpha<=0)return dl;
        int count=first[song+1]-first[song];
        float width=count*15.0f;
        return QM_ScoreArt(play,dl,qmTitlesTiles+4096*first[song],count,1,
                           -width*.5f,-78, width,15,alpha,0);
    }
#endif
    void* tex=QuickMenu_SongTitle(song);
    if(!tex || alpha<=0)return dl;
    gDPPipeSync(dl++);
    gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,249,229,alpha);
    gDPLoadTextureBlock_4b(dl++,tex,G_IM_FMT_IA,128,16,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    return QM_Quad(play,dl,-60,-78,120,15,128,16);
}
static void QM_DrawScore(PlayState* play,int rear,float opacity){
    static const void* icons[]={gOcarinaBtnIconATex,gOcarinaBtnIconCDownTex,gOcarinaBtnIconCRightTex,
                                gOcarinaBtnIconCLeftTex,gOcarinaBtnIconCUpTex};
    static const int colors[][3]={{119,230,74},{244,76,40},{78,145,255},{255,172,32},{218,91,213},{255,230,83}};
    int i,j,a=(int)(255*(rear?1.0f:QuickMenu_MapFrontAlpha())*opacity+0.5f),keys[8],n;
    float x,y,scale=0.81f;
    Gfx* dl;
    if(!QuickMenu_MusicEnabled() || a<=0)return;

    func_8008A994(&play->interfaceCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    FrameInterpolation_RecordOpenChild("QuickMenuScore",rear);
    Matrix_Push();QM_PageOrigin(0,0);
    Matrix_Scale(scale/16.0f,scale/16.0f,1,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);dl=OVERLAY_DISP;
    gSPMatrix(dl++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    gDPSetAlphaCompare(dl++,G_AC_NONE);gDPSetTextureLUT(dl++,G_TT_NONE);
    dl=QM_DrawStaff(play,dl,a);
    static int current=-1,previous=-1,session=-1;
    static u32 changed;
    int song=QuickMenu_Song();
    float mix=1.0f;
    if(!rear){
        u32 now=QuickMenu_NowMs();
        if(session!=QuickMenu_Session() || current<0 || !QuickMenu_Learned(current)){
            session=QuickMenu_Session();current=song;previous=-1;
        }else if(current!=song){
            previous=current;current=song;changed=now;
        }
        if(previous>=0 && QuickMenu_Learned(previous)){
            mix=(float)(u32)(now-changed)/155.0f;
            if(mix>=1){mix=1;previous=-1;}
            else mix=mix*mix*(3-2*mix);
        }
        if(mix<1)dl=QM_ScoreTitle(play,dl,previous,(int)(a*(1-mix)));
        dl=QM_ScoreTitle(play,dl,song,(int)(a*mix));
        OVERLAY_DISP=dl;
        QM_DrawDiamond(play,QM_NoteX(song),QM_NoteY(song),29,a);
        dl=OVERLAY_DISP;
    }
    for(i=0;i<12;i++){
        if(!QuickMenu_Learned(i))continue;
        float focus=rear?0:(i==song?mix:(i==previous?1-mix:0));
        int alpha=(!rear && QuickMenu_SongPlaying() && i!=song)?a*34/100:a;
        const int* rgb=colors[i%6];
        float size=20.0f*(1+.26f*focus);
        float height=size*(172.0f/135.0f);
        float light=rear?1.0f:.84f+.16f*focus;
        /* Anchor the note head to line four or two while it grows. */
        x=QM_NoteX(i);y=QM_NoteY(i)-1.87f*focus;
        gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(dl++,0,0,(int)((i<6?235:rgb[0])*light),(int)((i<6?235:rgb[1])*light),(int)((i<6?235:rgb[2])*light),alpha);
        dl=QM_IA8(play,dl,(void*)gSongNoteTex,16,24,x-size/2,y-height/2,size,height);
    }
    n=QuickMenu_SongKeys(keys);
    for(i=0;i<n;i++){
        j=keys[i];
        if(j<0 || j>=5)continue;
        x=(i-(QuickMenu_SongWidth()-1)*0.5f)*(97.0f/3.75f);

        gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(dl++,0,0,j?255:64,j?225:140,j?48:255,a*QuickMenu_KeyAlpha(i)/255);
        float side=(74.0f/3.75f)*QuickMenu_KeyScale(i);
        dl=QM_IA8(play,dl,(void*)icons[j],16,16,x-side/2,(220.0f/3.75f)-side/2,side,side);
    }
    OVERLAY_DISP=dl;CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QM_DrawDungeon(PlayState* play,int rear,float opacity){
    int m=gSaveContext.mapIndex,f=QuickMenu_MapFloor(),i,j,idx,lang=gSaveContext.language;
    int a=(int)(255.0f*(rear?1.0f:QuickMenu_MapFrontAlpha())*opacity+0.5f);
    const float floorScale=22.0f/24.0f;
    float scale=110*0.01f;
    float x=160,y=120,mapX=-43.0f,mapY=-43.0f;
    float left=OTRGetRectDimensionFromLeftEdge(0)+4,right=OTRGetRectDimensionFromRightEdge(320)-4;
    Gfx* dl;u8* palette;u8 basePalette[32];int pulseRoom;PauseMapMarkData* marks;
    if(!QuickMenu_MapAvailable() || m<0 || m>=10 || f<0 || f>=8 || !gMapData || a<=0)return;
    QM_MapTrace("validated",m,f,lang,-1,rear);
    idx=gMapData->dgnMinimapTexIndexBase[m]+gMapData->floorTexIndexOffset[m][f];
    if(idx<0 || idx+1>=ARRAY_COUNT(qmDungeonTexs))return;
    if(lang<0 || lang>=ARRAY_COUNT(qmDungeonTitleTexs)/10)lang=0;

    if(x<left+87*scale)x=left+87*scale;if(x>right-87*scale)x=right-87*scale;
    if(y<4+76*scale)y=4+76*scale;if(y>236-76*scale)y=236-76*scale;
    QM_MapTrace("setup",m,f,lang,idx,rear);
    func_8008A994(&play->interfaceCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    FrameInterpolation_RecordOpenChild("QuickMenuDungeon",0);
    Matrix_Push();QM_PageOrigin(x-160.0f,120.0f-y);Matrix_Scale(scale/16.0f,scale/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);dl=OVERLAY_DISP;
    gSPMatrix(dl++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    gDPSetAlphaCompare(dl++,G_AC_NONE);
    gDPSetTextureLUT(dl++,G_TT_NONE);
    /* Only the map viewport has a tint; independent opacity, no outer panel. */
    dl=QM_MapSolid(play,dl,mapX-1,mapY-1,98,87,10,16,22,a*48/100);
    gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,255,255,a);
    /* Title and completion emblem float just above the map viewport. */
    QM_MapTrace("title",m,f,lang,idx,rear);
    dl=QM_IA8(play,dl,qmDungeonTitleTexs[m+10*lang],96,16,mapX+96-76,mapY-16,76,12.6667f);
    if(GET_GS_FLAGS(m)==gAreaGsFlags[m]){
        gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);gDPSetPrimColor(dl++,0,0,255,255,255,a);
        gDPLoadTextureBlock(dl++,gQuestIconGoldSkulltulaTex,G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        dl=QM_Quad(play,dl,mapX-1,mapY-18,15,15,24,24);
    }
    QM_MapTrace("palette",m,f,lang,idx,rear);
    pulseRoom=QM_MapPalette(play,m,f,basePalette);
    /* Rebuild only when underlying map data changes, never per pulse phase.
     * Keep the existing display-list cache invalidation for context changes.
     * Stable, distinct TLUT addresses follow the native renderer's scheme. */
    if(qmMapTextureIndex!=idx || qmMapTextureAlt!=ResourceMgr_IsAltAssetsEnabled() ||
       qmLastPulseRoom!=pulseRoom || memcmp(qmLastPalette,basePalette,32)!=0){
        gDPPipeSync(dl++);
        gSPInvalidateTexCache(dl++,NULL);
        qmMapTextureIndex=idx;qmMapTextureAlt=ResourceMgr_IsAltAssetsEnabled();
        qmLastPulseRoom=pulseRoom;memcpy(qmLastPalette,basePalette,32);
        QM_BuildPulsePalettes(basePalette,pulseRoom);
    }
    if(qmPulseSession!=QuickMenu_Session()){
        qmPulseSession=QuickMenu_Session();qmPulseIndex=0;
    }
    palette=rear?qmRearPalette:qmPulsePalettes[qmPulseIndex];
    if(!rear)qmPulseIndex=(qmPulseIndex+1)%40;
    gDPPipeSync(dl++);gDPSetTextureFilter(dl++,G_TF_POINT);gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);gDPSetPrimColor(dl++,0,0,255,255,255,a);
    QM_MapTrace("tlut",m,f,lang,idx,rear);
    gDPLoadTLUT_pal16(dl++,0,palette);gDPSetTextureLUT(dl++,G_TT_RGBA16);
    for(i=0;i<2;i++){
        int mirror=CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"),0)!=0;Vtx* v=Graph_Alloc(play->state.gfxCtx,4*sizeof(Vtx));
        float xx=mapX+(mirror?1-i:i)*48;int u0=mirror?48*32:0,u1=mirror?0:48*32;
        gDPLoadTextureBlock_4b(dl++,qmDungeonTexs[idx+i],G_IM_FMT_CI,48,85,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        QM_Vertex(v,xx,mapY,u0,0,255,255,255,255);QM_Vertex(v+1,xx+48,mapY,u1,0,255,255,255,255);
        QM_Vertex(v+2,xx+48,mapY+85,u1,85*32,255,255,255,255);QM_Vertex(v+3,xx,mapY+85,u0,85*32,255,255,255,255);
        gSPVertex(dl++,v,4,0);gSP1Quadrangle(dl++,0,1,2,3,0);
    }
    gDPPipeSync(dl++);gDPSetTextureLUT(dl++,G_TT_NONE);gDPSetTextureFilter(dl++,G_TF_BILERP);
    QM_MapTrace("marks",m,f,lang,idx,rear);
    if(CHECK_DUNGEON_ITEM(DUNGEON_COMPASS,m)){
        marks=(ResourceMgr_IsGameMasterQuest()?gPauseMapMarkDataTableMasterQuest:gPauseMapMarkDataTable)[idx>>1];
        for(i=0;i<3 && marks[i].markType!=PAUSE_MAP_MARK_NONE;i++)for(j=0;j<marks[i].count && j<12;j++){
            PauseMapMarkPoint* pt=&marks[i].points[j];float xx=pt->x,yy=7.0f-pt->y;
            if(CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"),0))xx=97.0f-xx;
            if(xx<0 || xx>96 || yy<0 || yy>85)continue;
            if(xx<4)xx=4;if(xx>92)xx=92;if(yy<4)yy=4;if(yy>81)yy=81;
            if(marks[i].markType==PAUSE_MAP_MARK_CHEST){
                if(!QM_ShowChest(play,pt->chestFlag))continue;
                gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);gDPSetPrimColor(dl++,0,0,255,255,255,a);
                gDPLoadTextureBlock(dl++,gMapChestIconTex,G_IM_FMT_RGBA,G_IM_SIZ_16b,8,8,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
                dl=QM_Quad(play,dl,mapX+xx-4,mapY+yy-4,8,8,8,8);
            }else if(marks[i].markType==PAUSE_MAP_MARK_BOSS){
                gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);gDPSetPrimColor(dl++,0,0,255,255,255,a);
                dl=QM_IA8(play,dl,(void*)gMapBossIconTex,8,8,mapX+xx-4,mapY+yy-4,8,8);
            }
        }
    }
    for(i=0;i<3;i++){
        int item=2-i;float yy=-35+i*25.0f;
        if(CHECK_DUNGEON_ITEM(item,m)){
            gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);gDPSetPrimColor(dl++,0,0,255,255,255,a);
            gDPLoadTextureBlock(dl++,qmDungeonItemTexs[item],G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
            dl=QM_Quad(play,dl,58,yy+1,22,22,24,24);
        }
        if(!rear && QuickMenu_MapFocus() && QuickMenu_MapSide() && QuickMenu_MapItem()==i)dl=QM_MapCursor(play,dl,58,yy+1,22,22,a);
    }
    /* Keep native floor art and cursor above the map; rear remains cursor-free.
     * Compact the column toward the map by 7 native units (screenshot comparison). */
    QM_MapTrace("floors",m,f,lang,idx,rear);
    dl=QM_DrawNativeFloors(play,dl,m,f,mapX-45*floorScale,mapY+28*floorScale,floorScale,a,
        !rear && QuickMenu_MapFocus() && !QuickMenu_MapSide());
    QM_MapTrace("submit",m,f,lang,idx,rear);
    OVERLAY_DISP=dl;CLOSE_DISPS(play->state.gfxCtx);Matrix_Pop();FrameInterpolation_RecordCloseChild();Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    QM_MapTrace("complete",m,f,lang,idx,rear);
}
/* @PAGES@ */

#undef QM_MapTrace
#undef QM_ARROW_SLOT
#undef QM_ICON_MARGIN
#undef QM_CFG
