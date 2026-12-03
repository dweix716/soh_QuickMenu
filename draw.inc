extern int QuickMenu_GetItem(int d,int n),QuickMenu_GetCount(int d),QuickMenu_IsOpen(void),QuickMenu_GetDir(void),QuickMenu_GetIndex(void),QuickMenu_GetCenter(void),QuickMenu_GetSlot(int d,int n),QuickMenu_GetCenterSlot(void);
extern int QuickMenu_IsVisible(void);
extern void QuickMenu_SetVisibleCount(int d,int count);
extern float QuickMenu_GetAnimation(int d,int rank),QuickMenu_GetCenterAnimation(void);
extern int QuickMenu_IsEquipped(int d,int n),QuickMenu_IsCenterEquipped(void);
static int QM_Setting(const char* name,int def,int lo,int hi){int v=CVarGetInteger(name,def);return v<lo?lo:v>hi?hi:v;}
#define QM_CFG(n,d,l,h) QM_Setting(CVAR_ENHANCEMENT("QuickMenu." n),d,l,h)
/* Diamond drawn behind the icon's corner overlays, in HUD coordinates. */
static void QM_DrawDiamond(PlayState* play,int x,int y,int size,int alpha){
    int r=(size+1)/2+2,dy,dx;
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetCombineMode(OVERLAY_DISP++,G_CC_PRIMITIVE,G_CC_PRIMITIVE);
    gDPSetPrimColor(OVERLAY_DISP++,0,0,255,235,145,alpha);
    for(dy=-r;dy<=r;dy++){
        dx=r-(dy<0?-dy:dy);
        gSPWideTextureRectangle(OVERLAY_DISP++,(x-dx)*4,(y+dy)*4,(x-dx+2)*4,(y+dy+1)*4,G_TX_RENDERTILE,0,0,1024,1024);
        if(dx>0)gSPWideTextureRectangle(OVERLAY_DISP++,(x+dx-1)*4,(y+dy)*4,(x+dx+1)*4,(y+dy+1)*4,G_TX_RENDERTILE,0,0,1024,1024);
    }
    CLOSE_DISPS(play->state.gfxCtx);
}
/* Gold upward triangle below the equipped icon, scaled to available gap. */
static void QM_DrawEquipped(PlayState* play,int x,int y,int height,int alpha){
    int row;
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetCombineMode(OVERLAY_DISP++,G_CC_PRIMITIVE,G_CC_PRIMITIVE);
    gDPSetPrimColor(OVERLAY_DISP++,0,0,255,207,60,alpha);
    for(row=0;row<height;row++)
        gSPWideTextureRectangle(OVERLAY_DISP++,(x-row)*4,(y+row)*4,(x+row+1)*4,(y+row+1)*4,G_TX_RENDERTILE,0,0,1024,1024);
    CLOSE_DISPS(play->state.gfxCtx);
}
static void QM_DrawIcon(PlayState* play,int item,int slot,int x,int y,int size,int alpha,int selected,int equipped,int fade){
    int ammo=-1,k,len=0,digits[4],key=-1,bx,by,bs=QM_CFG("KeySize",12,8,24),dot,off;
    const char* arrows[]={gOcarinaBtnIconCLeftTex,gOcarinaBtnIconCDownTex,gOcarinaBtnIconCRightTex};
    if(item<0 || item>=ARRAY_COUNT(gItemIcons) || fade<=0)return;
    alpha=alpha*fade/255;
    if(bs>size)bs=size;
    x-=size/2;y-=size/2;
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,alpha);
    gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
    gDPLoadTextureBlock(OVERLAY_DISP++,gItemIcons[item],G_IM_FMT_RGBA,G_IM_SIZ_32b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    gSPWideTextureRectangle(OVERLAY_DISP++,x*4,y*4,(x+size)*4,(y+size)*4,G_TX_RENDERTILE,0,0,(32<<10)/size,(32<<10)/size);
    CLOSE_DISPS(play->state.gfxCtx);
    if(selected)QM_DrawDiamond(play,x+size/2,y+size/2,size,fade);
    OPEN_DISPS(play->state.gfxCtx);
    switch(item){case ITEM_STICK:case ITEM_NUT:case ITEM_BOMB:case ITEM_BOW:case ITEM_SLINGSHOT:case ITEM_BOMBCHU:case ITEM_BEAN:ammo=AMMO(item);if(ammo<0)ammo=0;break;}
    gDPPipeSync(OVERLAY_DISP++);gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,fade);
    if(ammo>=0){int ds=QM_CFG("AmmoSize",8,6,12);if(ds>size/2)ds=size/2;do{digits[len++]=ammo%10;ammo/=10;}while(ammo && len<4);for(k=0;k<len;k++)OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)_gAmmoDigit0Tex[digits[len-k-1]],8,8,x+QM_CFG("AmmoX",0,0,4)+k*(ds-2),y+size-ds-QM_CFG("AmmoY",0,0,4),ds,ds,(8<<10)/ds,(8<<10)/ds);}
    if(slot>=0)for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(gSaveContext.equips.buttonItems[k+1]!=ITEM_NONE && gSaveContext.equips.cButtonSlots[k]==slot){key=k;break;}
    bx=x+size-bs-QM_CFG("KeyX",0,0,8);by=y+QM_CFG("KeyY",0,0,8);
    if(bx<x)bx=x;if(by>y+size-bs)by=y+size-bs;
    if(key>=0 && key<3){gDPSetCombineLERP(OVERLAY_DISP++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);gDPSetEnvColor(OVERLAY_DISP++,10,10,10,0);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,50,fade);OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)arrows[key],16,16,bx,by,bs,bs,(16<<10)/bs,(16<<10)/bs);}
    else if(key>=3){int dx,dy;dot=bs/3;off=(bs-dot)/2;dx=key==5?-off:key==6?off:0;dy=key==3?-off:key==4?off:0;
        gDPSetPrimColor(OVERLAY_DISP++,0,0,150,150,150,fade);
        gDPLoadTextureBlock(OVERLAY_DISP++,gDPadTex,G_IM_FMT_IA,G_IM_SIZ_16b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPWideTextureRectangle(OVERLAY_DISP++,bx*4,by*4,(bx+bs)*4,(by+bs)*4,G_TX_RENDERTILE,0,0,(32<<10)/bs,(32<<10)/bs);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,fade);
        OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)gButtonBackgroundTex,32,32,bx+off+dx,by+off+dy,dot,dot,(32<<10)/dot,(32<<10)/dot);
    }
    CLOSE_DISPS(play->state.gfxCtx);
    if(equipped){int gap=QM_CFG("Gap",8,4,20);int height=gap-1;if(height>5)height=5;QM_DrawEquipped(play,x+size/2,y+size+1,height,fade);}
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
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    for(d=0;d<4;d++){
        n=QuickMenu_GetCount(d);space=d==0?cy-4:d==1?right-cx:d==2?236-cy:cx-left;
        cap=space<first+(size+1)/2+7?0:1+(space-first-(size+1)/2-7)/step;
        if(cap>limit)cap=limit;if(cap>n)cap=n;QuickMenu_SetVisibleCount(d,cap);if(cap<=0)continue;
        start=dir==d && selected>=cap?selected-cap+1:0;
        for(j=0;j<cap;j++){
            int target=first+j*step,off,x,y,edge,fade;
            float v=QuickMenu_GetAnimation(d,j);
            if(v<=0)continue;
            /* Start just inside the safe screen edge: full icon and overlays
             * always fit. Nearest slot travels furthest; fade in from zero. */
            edge=space-(size+1)/2-7;
            off=target+(int)((edge-target)*(1.0f-v)+0.5f);
            x=cx+(d==1?off:d==3?-off:0);y=cy+(d==2?off:d==0?-off:0);
            if(x-(size+1)/2-4<left || x+(size+1)/2+4>right || y-(size+1)/2-4<4 || y+(size+1)/2+7>236)continue;
            fade=(int)(255.0f*(v*3.0f<1.0f?v*3.0f:1.0f));
            QM_DrawIcon(play,QuickMenu_GetItem(d,start+j),QuickMenu_GetSlot(d,start+j),x,y,size,dir==d && selected==start+j?255:alpha,dir==d && selected==start+j,QuickMenu_IsEquipped(d,start+j),fade);
        }
    }
    QM_DrawIcon(play,QuickMenu_GetCenter(),QuickMenu_GetCenterSlot(),cx,cy,center,255,dir<0,QuickMenu_IsCenterEquipped(),(int)(255.0f*QuickMenu_GetCenterAnimation()));
}
#undef QM_CFG
