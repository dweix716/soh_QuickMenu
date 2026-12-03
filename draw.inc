extern int QuickMenu_GetItem(int index);
extern int QuickMenu_GetCount(void);
extern int QuickMenu_GetIndex(void);
static void QuickMenu_Draw(PlayState* play) {
    int count=QuickMenu_GetCount(), selected=QuickMenu_GetIndex(), n, i, start;
    if(!count) return;
    n=count<5?count:5; start=selected-2;
    if(start<0) start=0; if(start>count-n) start=count-n;
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    OPEN_DISPS(play->state.gfxCtx);
    for(i=0;i<n;i++) {
        int index=start+i,item=QuickMenu_GetItem(index),size=index==selected?40:32;
        int x=160+(2*i-n+1)*25-size/2, y=192-size/2, ammo=-1, k, len=0, digits[4];
        if(item<0 || item>=ARRAY_COUNT(gItemIcons)) continue;
        gDPPipeSync(OVERLAY_DISP++);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,index==selected?255:180);
        gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
        gDPLoadTextureBlock(OVERLAY_DISP++,gItemIcons[item],G_IM_FMT_RGBA,G_IM_SIZ_32b,32,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPWideTextureRectangle(OVERLAY_DISP++,x<<2,y<<2,(x+size)<<2,(y+size)<<2,G_TX_RENDERTILE,0,0,(32<<10)/size,(32<<10)/size);
        switch(item) {case ITEM_STICK: case ITEM_NUT: case ITEM_BOMB: case ITEM_BOW: case ITEM_SLINGSHOT: case ITEM_BOMBCHU: case ITEM_BEAN: ammo=AMMO(item); if(ammo<0) ammo=0; break;}
        if(ammo<0) continue;
        do {digits[len++]=ammo%10;ammo/=10;} while(ammo && len<4);
        gDPPipeSync(OVERLAY_DISP++);
        gDPSetCombineMode(OVERLAY_DISP++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(OVERLAY_DISP++,0,0,255,255,255,255);
        for(k=0;k<len;k++) OVERLAY_DISP=Gfx_TextureIA8(OVERLAY_DISP,(void*)_gAmmoDigit0Tex[digits[len-k-1]],8,8,x+k*6,y+size-7,8,8,1<<10,1<<10);
    }
    CLOSE_DISPS(play->state.gfxCtx);
}
