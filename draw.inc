extern int QuickMenu_GetItem(int d,int n),QuickMenu_GetCount(int d),QuickMenu_IsOpen(void),QuickMenu_GetDir(void),QuickMenu_GetIndex(void),QuickMenu_GetCenter(void),QuickMenu_GetSlot(int d,int n),QuickMenu_GetCenterSlot(void);
extern int QuickMenu_IsVisible(void);
extern u32 QuickMenu_NowMs(void);
extern void QuickMenu_SetVisibleCount(int d,int count);
extern float QuickMenu_GetAnimation(int d,int rank),QuickMenu_GetCenterAnimation(void);
extern int QuickMenu_IsEquipped(int d,int n),QuickMenu_IsCenterEquipped(void);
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
static Gfx* QM_IA8(PlayState* play,Gfx* dl,void* tex,int tw,int th,float x,float y,int w,int h){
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
    int i,k;float r=size*0.5f+2.0f+QM_CFG("FrameInset",0,-2,4),w=QM_CFG("FrameWidth",15,5,30)*0.1f*1.41421356f;
    float rad[6]={r+1.35f,r+0.8f,r,r-w,r-w-0.55f,r-w-1.1f};
    int opacity[6]={0,alpha*55/100,alpha,alpha,alpha*40/100,0};
    Vtx* v=Graph_Alloc(play->state.gfxCtx,24*sizeof(Vtx));
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    alpha=alpha*QM_CFG("FrameOpacity",100,20,100)/100;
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
/* Equilateral triangle, upright, 20% of icon width by default. */
static void QM_DrawEquipped(PlayState* play,float x,float y,int size,int alpha){
    float w=size*QM_CFG("MarkerSize",20,10,35)*0.01f;
    float cx=x+w*0.25f+QM_CFG("MarkerX",0,-8,8),cy=y+w*0.25f+QM_CFG("MarkerY",0,-8,8);
    float rad=w*0.57735027f;int i,k;
    float scale[3]={1.0f+0.9f/rad,1.0f+0.4f/rad,1.0f};
    static const float dx[]={0,0.8660254f,-0.8660254f},dy[]={-1,0.5f,0.5f};
    Vtx* v=Graph_Alloc(play->state.gfxCtx,9*sizeof(Vtx));
    for(k=0;k<3;k++)for(i=0;i<3;i++){
        int rr=k==2?(i==0?255:240):44,gg=k==2?(i==0?247:177):30,bb=k==2?(i==0?174:38):9;
        QM_Vertex(v+k*3+i,cx+dx[i]*rad*scale[k],cy+dy[i]*rad*scale[k],0,0,rr,gg,bb,k==0?0:alpha);
    }
    OPEN_DISPS(play->state.gfxCtx);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,9,0);
    for(k=0;k<2;k++)for(i=0;i<3;i++){int j=(i+1)%3;gSP1Quadrangle(OVERLAY_DISP++,k*3+i,k*3+j,(k+1)*3+j,(k+1)*3+i,0);}
    gSP1Triangle(OVERLAY_DISP++,6,7,8,0);
    CLOSE_DISPS(play->state.gfxCtx);
}
static void QM_DrawIcon(PlayState* play,int item,int slot,float px,float py,int size,int alpha,int selected,int equipped,int fade,int id){
    int x=0,y=0;int ammo=-1,k,len=0,digits[4],key=-1,bx,by,bs=QM_CFG("KeySize",12,8,24),dot,off;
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
    if(key>=0 && key<3){gDPSetCombineLERP(OVERLAY_DISP++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);gDPSetEnvColor(OVERLAY_DISP++,10,10,10,0);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,50,fade);OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)arrows[key],16,16,bx,by,bs,bs);}
    else if(key>=3){int dx,dy;dot=bs/3;off=(bs-dot)/2;dx=key==5?-off:key==6?off:0;dy=key==3?-off:key==4?off:0;
        gDPSetPrimColor(OVERLAY_DISP++,0,0,150,150,150,fade);
        gDPLoadTextureBlock(OVERLAY_DISP++,gDPadTex,G_IM_FMT_IA,G_IM_SIZ_16b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        OVERLAY_DISP=QM_Quad(play,OVERLAY_DISP,bx,by,bs,bs,32,32);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,fade);
        OVERLAY_DISP=QM_IA8(play,OVERLAY_DISP,(void*)gButtonBackgroundTex,32,32,bx+off+dx,by+off+dy,dot,dot);
    }
    CLOSE_DISPS(play->state.gfxCtx);
    if(equipped)QM_DrawEquipped(play,x,y,size,fade);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
/* Each arm has two independent overflow indicators. The translation is
 * recorded under a stable ID for SoH render interpolation. Fade is sampled
 * at the native update rate, like the icon alpha in V0.5.1. */
static void QM_DrawOverflow(PlayState* play,int d,int inward,float cx,float cy,int size,int fade){
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    int sign=inward?-1:1,ax=dx[d]*sign,ay=dy[d]*sign,i,j;
    int opacity=QM_CFG("ArrowOpacity",80,0,100);
    float w=QM_CFG("ArrowSize",7,4,12),offset=QM_CFG("ArrowOffset",3,0,8);
    float phase=(QuickMenu_NowMs()%1000u)/1000.0f;
    /* Continuous outward motion, reset while transparent. */
    float shift=(phase-0.5f)*4.0f;
    float pulse=1.0f-(phase<0.5f?1.0f-2.0f*phase:2.0f*phase-1.0f);
    int alpha=(int)(fade*opacity*0.01f*pulse);
    float cross=size*0.5f+w*0.5f+offset;
    Vtx* v=Graph_Alloc(play->state.gfxCtx,12*sizeof(Vtx));
    static const float u[]={0.5f,-0.5f,-0.5f},t[]={0,-0.5f,0.5f};
    if(d==1 || d==3)cy+=inward?cross:-cross;else cx+=inward?cross:-cross;
    cx+=ax*shift;cy+=ay*shift;
    /* Two small arrowheads, with a directional brightness gradient. */
    for(i=0;i<2;i++)for(j=0;j<3;j++){
        float along=u[j]*w+(i?0.42f:-0.42f)*w,across=t[j]*w;
        QM_Vertex(v+i*3+j,ax*along-ay*across,ay*along+ax*across,0,0,255,224,142,i?alpha:alpha*65/100);
        QM_Vertex(v+6+i*3+j,ax*along*1.10f-ay*across*1.20f,ay*along*1.10f+ax*across*1.20f,0,0,35,27,12,alpha*55/100);
    }
    FrameInterpolation_RecordOpenChild("QuickMenuOverflow",d*2+inward);
    Matrix_Push();Matrix_Translate(cx-160.0f,120.0f-cy,0.0f,MTXMODE_NEW);
    Matrix_Scale(1.0f/16.0f,1.0f/16.0f,1.0f,MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(OVERLAY_DISP++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    OVERLAY_DISP=QM_ShapeMode(OVERLAY_DISP);gSPVertex(OVERLAY_DISP++,v,12,0);
    gSP1Triangle(OVERLAY_DISP++,6,7,8,0);gSP1Triangle(OVERLAY_DISP++,9,10,11,0);
    gSP1Triangle(OVERLAY_DISP++,0,1,2,0);gSP1Triangle(OVERLAY_DISP++,3,4,5,0);
    CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();
}
static void QuickMenu_Draw(PlayState* play){
    int d,j,n,start,cap,space,selected=QuickMenu_GetIndex(),dir=QuickMenu_GetDir();
    int size=QM_CFG("IconSize",24,16,36),center=QM_CFG("CenterSize",32,20,48),gap=QM_CFG("Gap",8,4,20),step=size+gap,first=(center+size+1)/2+gap;
    int left=OTRGetRectDimensionFromLeftEdge(0)+4,right=OTRGetRectDimensionFromRightEdge(320)-4;
    int cx=QM_CFG("X",160,80,240),cy=QM_CFG("Y",120,80,160),limit=QM_CFG("Count",5,3,8),alpha=QM_CFG("Alpha",180,60,255);
    if(!QuickMenu_IsVisible())return;
    /* Conservative center clamp leaves room for at least one full icon per direction. */
    if(cx<left+first+(size+1)/2+7)cx=left+first+(size+1)/2+7;
    if(cx>right-first-(size+1)/2-7)cx=right-first-(size+1)/2-7;
    if(cy<4+first+(size+1)/2+7)cy=4+first+(size+1)/2+7;
    if(cy>236-first-(size+1)/2-7)cy=236-first-(size+1)/2-7;
    func_8008A994(&play->interfaceCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    for(d=0;d<4;d++){
        n=QuickMenu_GetCount(d);space=d==0?cy-4:d==1?right-cx:d==2?236-cy:cx-left;
        cap=space<first+(size+1)/2+7?0:1+(space-first-(size+1)/2-7)/step;
        if(cap>limit)cap=limit;if(cap>n)cap=n;QuickMenu_SetVisibleCount(d,cap);if(cap<=0)continue;
        start=dir==d && selected>=cap?selected-cap+1:0;
        for(j=0;j<cap;j++){
            int target=first+j*step,edge,fade;float off,x,y;
            float v=QuickMenu_GetAnimation(d,j);

            /* Start just inside the safe screen edge: full icon and overlays
             * always fit. Nearest slot travels furthest; fade in from zero. */
            edge=space-(size+1)/2-7;
            off=target+(edge-target)*(1.0f-v);
            x=cx+(d==1?off:d==3?-off:0);y=cy+(d==2?off:d==0?-off:0);
            if(x-(size+1)/2-4<left || x+(size+1)/2+4>right || y-(size+1)/2-4<4 || y+(size+1)/2+7>236)continue;
            fade=(int)(255.0f*(v*3.0f<1.0f?v*3.0f:1.0f));
            QM_DrawIcon(play,QuickMenu_GetItem(d,start+j),QuickMenu_GetSlot(d,start+j),x,y,size,dir==d && selected==start+j?255:alpha,dir==d && selected==start+j,QuickMenu_IsEquipped(d,start+j),fade,d*8+j);
        }
        /* Outer and inner hidden ranges are independent, including when
         * both exist in the same arm. Anchor at the visible end slots. */
        for(j=0;j<2;j++){
            int rank=j?0:cap-1;
            int hidden=j?start>0:start+cap<n;
            float v=QuickMenu_GetAnimation(d,rank);
            float off=first+rank*step+(space-(size+1)/2-7-first-rank*step)*(1.0f-v);
            float x=cx+(d==1?off:d==3?-off:0),y=cy+(d==2?off:d==0?-off:0);
            if(hidden && v>0.0f)QM_DrawOverflow(play,d,j,x,y,size,(int)(255.0f*v));
        }
    }
    QM_DrawIcon(play,QuickMenu_GetCenter(),QuickMenu_GetCenterSlot(),cx,cy,center,255,dir<0,QuickMenu_IsCenterEquipped(),(int)(255.0f*QuickMenu_GetCenterAnimation()),32);
    QuickMenu_LayoutComplete();
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
#undef QM_CFG
