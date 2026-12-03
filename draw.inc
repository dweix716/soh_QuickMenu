extern int QuickMenu_GetItem(int d,int n),QuickMenu_GetCount(int d),QuickMenu_IsOpen(void),QuickMenu_GetDir(void),QuickMenu_GetIndex(void),QuickMenu_GetCenter(void);
static int QM_Setting(const char* name,int def,int lo,int hi){int v=CVarGetInteger(name,def);return v<lo?lo:v>hi?hi:v;}
#define QM_CFG(n,d,l,h) QM_Setting(CVAR_ENHANCEMENT("QuickMenu." n),d,l,h)
static void QM_DrawIcon(PlayState* play,int item,int x,int y,int size,int alpha){
    int ammo=-1,k,len=0,digits[4],key=-1,bx,by,bs=12;
    const char* arrows[]={gEmptyCLeftArrowTex,gEmptyCDownArrowTex,gEmptyCRightArrowTex};
    if(item<0 || item>=ARRAY_COUNT(gItemIcons))return;
    x-=size/2;y-=size/2;
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,alpha);
    gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
    gDPLoadTextureBlock(OVERLAY_DISP++,gItemIcons[item],G_IM_FMT_RGBA,G_IM_SIZ_32b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    gSPWideTextureRectangle(OVERLAY_DISP++,x*4,y*4,(x+size)*4,(y+size)*4,G_TX_RENDERTILE,0,0,(32<<10)/size,(32<<10)/size);
    switch(item){case ITEM_STICK:case ITEM_NUT:case ITEM_BOMB:case ITEM_BOW:case ITEM_SLINGSHOT:case ITEM_BOMBCHU:case ITEM_BEAN:ammo=AMMO(item);if(ammo<0)ammo=0;break;}
    gDPPipeSync(OVERLAY_DISP++);gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,255);
    if(ammo>=0){int ds=QM_CFG("AmmoSize",8,6,12);if(ds>size/2)ds=size/2;do{digits[len++]=ammo%10;ammo/=10;}while(ammo && len<4);for(k=0;k<len;k++)OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)_gAmmoDigit0Tex[digits[len-k-1]],8,8,x+QM_CFG("AmmoX",0,0,4)+k*(ds-2),y+size-ds-QM_CFG("AmmoY",0,0,4),ds,ds,(8<<10)/ds,(8<<10)/ds);}
    if(item<ITEM_SWORD_KOKIRI)for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(gSaveContext.equips.buttonItems[k+1]==item){key=k;break;}
    bx=x+size-bs;by=y;
    if(key>=0 && key<3){gDPSetPrimColor(OVERLAY_DISP++,0,0,255,210,40,255);OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)arrows[key],32,32,bx,by,bs,bs,(32<<10)/bs,(32<<10)/bs);}
    else if(key>=3){int dx=key==5?-4:key==6?4:0,dy=key==3?-4:key==4?4:0;
        gDPSetPrimColor(OVERLAY_DISP++,0,0,150,150,150,255);
        gDPLoadTextureBlock(OVERLAY_DISP++,gDPadTex,G_IM_FMT_IA,G_IM_SIZ_16b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPWideTextureRectangle(OVERLAY_DISP++,bx*4,by*4,(bx+bs)*4,(by+bs)*4,G_TX_RENDERTILE,0,0,(32<<10)/bs,(32<<10)/bs);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,255);
        OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)gButtonBackgroundTex,32,32,bx+4+dx,by+4+dy,4,4,8<<10,8<<10);
    }
    CLOSE_DISPS(play->state.gfxCtx);
}
static void QuickMenu_Draw(PlayState* play){
    int d,j,n,start,cap,space,selected=QuickMenu_GetIndex(),dir=QuickMenu_GetDir();
    int size=QM_CFG("IconSize",24,16,36),center=QM_CFG("CenterSize",32,20,48),gap=QM_CFG("Gap",8,4,20),step=size+gap,first=(center+size+1)/2+gap;
    int left=OTRGetRectDimensionFromLeftEdge(0)+4,right=OTRGetRectDimensionFromRightEdge(320)-4;
    int cx=QM_CFG("X",160,80,240),cy=QM_CFG("Y",120,80,160),limit=QM_CFG("Count",5,3,8),alpha=QM_CFG("Alpha",180,60,255);
    if(!QuickMenu_IsOpen())return;
    /* Conservative center clamp leaves room for at least one full icon per direction. */
    if(cx<left+first+size/2)cx=left+first+size/2;if(cx>right-first-size/2)cx=right-first-size/2;
    if(cy<4+first+size/2)cy=4+first+size/2;if(cy>236-first-size/2)cy=236-first-size/2;
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    for(d=0;d<4;d++){
        n=QuickMenu_GetCount(d);space=d==0?cy-4:d==1?right-cx:d==2?236-cy:cx-left;
        cap=space<first+(size+1)/2?0:1+(space-first-(size+1)/2)/step;
        if(cap>limit)cap=limit;if(cap>n)cap=n;if(cap<=0)continue;
        start=dir==d && selected>=cap?selected-cap+1:0;
        for(j=0;j<cap;j++){int off=first+j*step;QM_DrawIcon(play,QuickMenu_GetItem(d,start+j),cx+(d==1?off:d==3?-off:0),cy+(d==2?off:d==0?-off:0),size,dir==d && selected==start+j?255:alpha);}
    }
    QM_DrawIcon(play,QuickMenu_GetCenter(),cx,cy,center,255);
}
#undef QM_CFG
