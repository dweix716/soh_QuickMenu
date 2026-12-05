#include <math.h>
extern int QuickMenu_GetItem(int d,int n),QuickMenu_GetCount(int d),QuickMenu_IsOpen(void),QuickMenu_GetDir(void),QuickMenu_GetIndex(void),QuickMenu_GetCenter(void),QuickMenu_GetSlot(int d,int n),QuickMenu_GetCenterSlot(void);
extern int QuickMenu_IsVisible(void);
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
static void QM_DrawEquipped(PlayState* play,float x,float y,int size,int alpha,float pulse){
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
static void QM_DrawIcon(PlayState* play,int item,int slot,float px,float py,int size,int alpha,int selected,int equipped,int fade,int id,float equipPulse){
    int x=0,y=0;int ammo=-1,k,len=0,digits[4],key=-1,bs=QM_CFG("KeySize",12,8,24);
    float bx,by,drawSize,dot,off,pulse=QuickMenu_GetBindFeedback(slot);
    const char* arrows[]={gOcarinaBtnIconCLeftTex,gOcarinaBtnIconCDownTex,gOcarinaBtnIconCRightTex};
    if(item<0 || item>=ARRAY_COUNT(gItemIcons))return;
    alpha=alpha*fade/255;
    if(bs>size)bs=size;
    /* Stable rank ID allows the engine to interpolate the matrix across
     * original game frames; all overlays share the same translation. */
    FrameInterpolation_RecordOpenChild("QuickMenuIcon",id);
    Matrix_Push();
    Matrix_Translate(px-160.0f-size*0.5f,120.0f-py+size*0.5f,0.0f,MTXMODE_NEW);
    Matrix_Scale(1.0f/16.0f,1.0f/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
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
    if(ammo>=0){int ds=QM_CFG("AmmoSize",8,6,12);if(ds>size/2)ds=size/2;do{digits[len++]=ammo%10;ammo/=10;}while(ammo && len<4);for(k=0;k<len;k++)OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)_gAmmoDigit0Tex[digits[len-k-1]],8,8,x+QM_CFG("AmmoX",0,0,4)+k*(ds-2),y+size-ds-QM_CFG("AmmoY",0,0,4),ds,ds);}
    if(slot>=0)for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(gSaveContext.equips.buttonItems[k+1]!=ITEM_NONE && gSaveContext.equips.cButtonSlots[k]==slot){key=k;break;}
    bx=x+size-bs-QM_CFG("KeyX",0,0,8);by=y+QM_CFG("KeyY",0,0,8);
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
/* Fixed axial activity slot, tightened to free capacity: the arrow body
 * remains 7px wide, but its travel range and reserved slot are smaller.
 * The slot never scales with icons. A reduced clearance still protects the
 * largest selection frame while allowing more visible icons per arm.
 * Capacity is independent of scroll position: test every possible hidden
 * end combination for a candidate count before accepting that count. */
#define QM_ARROW_SLOT 9.0f
#define QM_ICON_MARGIN 5.0f
static float QM_ArmFirst(int size,int center,int gap,int offset,int inner){
    float g=(float)gap,required=2.0f*QM_ICON_MARGIN+QM_ARROW_SLOT+offset;
    if(inner && g<required)g=required;
    return (center+size)*0.5f+g;
}
static float QM_ArmExtent(int size,int center,int gap,int offset,int count,int inner,int outer){
    return QM_ArmFirst(size,center,gap,offset,inner)+(count-1)*(size+gap)
        +size*0.5f+QM_ICON_MARGIN+(outer?QM_ARROW_SLOT+offset:0.0f);
}
static float QM_WorstExtent(int size,int center,int gap,int offset,int count,int total){
    int hidden=total-count;
    float a=QM_ArmExtent(size,center,gap,offset,count,hidden>0,hidden>1);
    float b=QM_ArmExtent(size,center,gap,offset,count,0,hidden>0);
    return a>b?a:b;
}
static int QM_ArmCapacity(float space,int size,int center,int gap,int offset,int limit,int total){
    int count=total<limit?total:limit;
    while(count>0 && QM_WorstExtent(size,center,gap,offset,count,total)>space)count--;
    return count;
}
/* Each arm has two independent overflow indicators. The translation is
 * recorded under a stable ID for SoH render interpolation. Arrow body and
 * outline remain fully opaque; only the antialias fringe blends. */
static void QM_DrawOverflow(PlayState* play,int d,int inward,float cx,float cy,int size,int offset){
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    int sign=inward?-1:1,ax=dx[d]*sign,ay=dy[d]*sign,i,k;
    const float w=7.0f;
    float phase=(QuickMenu_NowMs()%1200u)/1200.0f;
    float pulse=0.5f-0.5f*cosf(phase*6.2831853f),shift=(pulse-0.5f)*2.0f;
    const int alpha=255;
    /* Leave room for the outline and a tighter +/-1 pixel motion. Offset is the
     * minimum gap from the icon or its selection frame. */
    float distance=size*0.5f+QM_ICON_MARGIN+offset+QM_ARROW_SLOT*0.5f;
    Vtx* v=Graph_Alloc(play->state.gfxCtx,12*sizeof(Vtx));
    /* Concave single arrow: tip, upper wing, notch, lower wing.
     * Three outlines with transparent fringe, dark gold border and two facets. */
    static const float u[]={0.5f,-0.5f,-0.20f,-0.5f},t[]={0,-0.62f,0,0.62f};
    cx+=ax*(distance+shift);cy+=ay*(distance+shift);
    for(k=0;k<3;k++)for(i=0;i<4;i++){
        float scale=k==0?1.0f+1.4f/w:k==1?1.0f+0.65f/w:1.0f;
        float along=u[i]*w*scale,across=t[i]*w*scale;
        int r=k==2?255:76,g=k==2?(i==1?244:i==3?162:211):48,b=k==2?(i==1?182:i==3?48:98):17;
        QM_Vertex(v+k*4+i,ax*along-ay*across,ay*along+ax*across,0,0,r,g,b,k==0?0:alpha);
    }
    FrameInterpolation_RecordOpenChild("QuickMenuOverflow",d*2+inward);
    Matrix_Push();Matrix_Translate(cx-160.0f,120.0f-cy,0.0f,MTXMODE_NEW);
    Matrix_Scale(1.0f/16.0f,1.0f/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,12,0);
    for(k=0;k<2;k++)for(i=0;i<4;i++){int j=(i+1)%4;gSP1Quadrangle(OVERLAY_DISP++,k*4+i,k*4+j,(k+1)*4+j,(k+1)*4+i,0);}
    gSP1Triangle(OVERLAY_DISP++,8,9,10,0);gSP1Triangle(OVERLAY_DISP++,8,10,11,0);
    CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
static void QuickMenu_Draw(PlayState* play){
    int d,j,n,start,cap,space,selected=QuickMenu_GetIndex(),dir=QuickMenu_GetDir();
    int size=QM_CFG("IconSize",24,16,36),center=QM_CFG("CenterSize",32,20,48),gap=QM_CFG("Gap",8,4,20),step=size+gap;
    int offset=QM_CFG("ArrowOffset",2,0,8);
    int left=OTRGetRectDimensionFromLeftEdge(0)+4,right=OTRGetRectDimensionFromRightEdge(320)-4;
    int cx=QM_CFG("X",160,80,240),cy=QM_CFG("Y",120,80,160),limit=QM_CFG("Count",5,3,8),alpha=QM_CFG("Alpha",180,60,255);
    if(!QuickMenu_IsVisible())return;
    /* Clamp center only from settings and inventory, never selection.
     * Reserve enough space for at least one icon and all possible arrows.
     * At maximum settings the effective offset may be limited to fit. */
    {
        float need[4];
        /* Extremely large icons and maximum offset may not fit even one
         * item plus both fixed slots in 240 HUD units. Saturate the gap
         * (not icon/arrow sizes) only as needed to keep both sides usable. */
        for(;;){
            for(d=0;d<4;d++){
                n=QuickMenu_GetCount(d);
                need[d]=n>0?QM_WorstExtent(size,center,gap,offset,1,n):center*0.5f+QM_ICON_MARGIN;
            }
            if(offset<=0 || (ceilf(left+need[3])<=floorf(right-need[1]) &&
                             ceilf(4+need[0])<=floorf(236-need[2])))break;
            offset--;
        }
        if(cx<left+need[3])cx=(int)ceilf(left+need[3]);
        if(cx>right-need[1])cx=(int)floorf(right-need[1]);
        if(cy<4+need[0])cy=(int)ceilf(4+need[0]);
        if(cy>236-need[2])cy=(int)floorf(236-need[2]);
    }
    func_8008A994(&play->interfaceCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    for(d=0;d<4;d++){
        float first,edge;int inner,outer,allArrived=1;
        n=QuickMenu_GetCount(d);space=d==0?cy-4:d==1?right-cx:d==2?236-cy:cx-left;
        cap=QM_ArmCapacity(space,size,center,gap,offset,limit,n);
        QuickMenu_SetVisibleCount(d,cap);if(cap<=0)continue;
        start=dir==d && selected>=cap?selected-cap+1:0;
        inner=start>0;outer=start+cap<n;
        first=QM_ArmFirst(size,center,gap,offset,inner);
        edge=space-size*0.5f-QM_ICON_MARGIN-(outer?QM_ARROW_SLOT+offset:0.0f);
        for(j=0;j<cap;j++){
            int fade;float target=first+j*step,off,x,y;
            float v=QuickMenu_GetAnimation(d,j);

            /* Start just inside the safe screen edge: full icon and overlays
             * always fit. Nearest slot travels furthest; fade in from zero. */
            if(v<1.0f)allArrived=0;
            off=target+(edge-target)*(1.0f-v);
            x=cx+(d==1?off:d==3?-off:0);y=cy+(d==2?off:d==0?-off:0);
            if(x-size*0.5f-QM_ICON_MARGIN<left || x+size*0.5f+QM_ICON_MARGIN>right || y-size*0.5f-QM_ICON_MARGIN<4 || y+size*0.5f+QM_ICON_MARGIN>236)continue;
            fade=(int)(255.0f*(v*3.0f<1.0f?v*3.0f:1.0f));
            QM_DrawIcon(play,QuickMenu_GetItem(d,start+j),QuickMenu_GetSlot(d,start+j),x,y,size,dir==d && selected==start+j?255:alpha,dir==d && selected==start+j,QuickMenu_IsEquipped(d,start+j),fade,d*8+j,QuickMenu_GetEquipFeedback(d,start+j));
        }
        /* Draw only active slots, anchored to the actual end icon. Both
         * may be present. Wait for the arm to settle so no moving icon
         * passes through a live arrow slot during entry/exit. */
        if(allArrived && QuickMenu_IsOpen())for(j=0;j<2;j++){
            int rank=j?0:cap-1;
            int hidden=j?inner:outer;
            float off=first+rank*step;
            float x=cx+(d==1?off:d==3?-off:0),y=cy+(d==2?off:d==0?-off:0);
            if(hidden)QM_DrawOverflow(play,d,j,x,y,size,offset);
        }
    }
    QM_DrawIcon(play,QuickMenu_GetCenter(),QuickMenu_GetCenterSlot(),cx,cy,center,255,dir<0,QuickMenu_IsCenterEquipped(),(int)(255.0f*QuickMenu_GetCenterAnimation()),32,QuickMenu_GetCenterEquipFeedback());
    QuickMenu_LayoutComplete();
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
#undef QM_ARROW_SLOT
#undef QM_ICON_MARGIN
#undef QM_CFG
