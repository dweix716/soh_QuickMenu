/* Included by z_play.c, after its includes. */
extern int QuickMenu_R3Down(void);
static int qmOpen, qmPreviousR3, qmIndex, qmDir, qmRepeat, qmCount, qmMoved;
static struct { int item, slot, type, value; } qmEntries[40];
static void QM_Add(int item, int slot, int type, int value) {
    if (qmCount >= 40) return;
    qmEntries[qmCount].item=item; qmEntries[qmCount].slot=slot;
    qmEntries[qmCount].type=type; qmEntries[qmCount++].value=value;
}
static void QM_Refresh(void) {
    int t,v,s,item; qmCount=0;
    for(t=0;t<4;t++) for(v=1;v<=3;v++) {
        if(CHECK_OWNED_EQUIP(t,v-1) && CHECK_AGE_REQ_EQUIP(t,v))
            QM_Add(ITEM_SWORD_KOKIRI+t*3+v-1,-1,t,v);
    }
    for(s=0;s<18;s++) {
        item=gSaveContext.inventory.items[s];
        if(item==ITEM_NONE || item==ITEM_OCARINA_FAIRY || item==ITEM_OCARINA_TIME ||
           item==ITEM_ARROW_FIRE || item==ITEM_ARROW_ICE || item==ITEM_ARROW_LIGHT || item>ITEM_NAYRUS_LOVE) continue;
        if(CHECK_AGE_REQ_SLOT(s)) QM_Add(item,s,-1,0);
    }
    if(qmIndex>=qmCount) qmIndex=0;
}
static void QM_Equip(PlayState* play) {
    int i, item, slot, type, value;
    if(!qmCount || !qmMoved) return;
    item=qmEntries[qmIndex].item; slot=qmEntries[qmIndex].slot;
    type=qmEntries[qmIndex].type; value=qmEntries[qmIndex].value;
    if(type>=0) {
        Inventory_ChangeEquipment(type,value);
        if(type==EQUIP_TYPE_SWORD) {
            if(item==ITEM_SWORD_BGS && !gSaveContext.bgsFlag && CHECK_OWNED_EQUIP_ALT(EQUIP_TYPE_SWORD,EQUIP_INV_SWORD_BROKENGIANTKNIFE)) item=ITEM_SWORD_KNIFE;
            gSaveContext.equips.buttonItems[0]=item;
            gSaveContext.infTable[29]=0;
            Interface_LoadItemIcon1(play,0);
        }
        Player_SetEquipmentData(play,GET_PLAYER(play));
    } else {
        /* C-right is the provisional destination. Swap existing assignments. */
        for(i=0;i<ARRAY_COUNT(gSaveContext.equips.cButtonSlots);i++) {
            if(i!=2 && gSaveContext.equips.cButtonSlots[i]==slot) {
                gSaveContext.equips.buttonItems[i+1]=gSaveContext.equips.buttonItems[3];
                gSaveContext.equips.cButtonSlots[i]=gSaveContext.equips.buttonItems[3]==ITEM_NONE?SLOT_NONE:gSaveContext.equips.cButtonSlots[2];
                if(gSaveContext.equips.buttonItems[i+1]!=ITEM_NONE) Interface_LoadItemIcon2(play,i+1);
                break;
            }
        }
        gSaveContext.equips.buttonItems[3]=item;
        gSaveContext.equips.cButtonSlots[2]=slot;
        Interface_LoadItemIcon1(play,3);
    }
}
static int QM_Tick(PlayState* play) {
    int r3=QuickMenu_R3Down(), edge=r3&&!qmPreviousR3, dir=0;
    Input* in=&play->state.input[0]; Player* p=GET_PLAYER(play);
    qmPreviousR3=r3;
    if(!p || gSaveContext.gameMode!=GAMEMODE_NORMAL || play->pauseCtx.state || play->pauseCtx.debugState ||
       play->msgCtx.msgMode!=MSGMODE_NONE || Play_InCsMode(play) || play->transitionTrigger!=TRANS_TRIGGER_OFF ||
       play->transitionMode!=TRANS_MODE_OFF || play->gameOverCtx.state!=GAMEOVER_INACTIVE ||
       (p->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) ||
       (p->stateFlags1 & (PLAYER_STATE1_DEAD|PLAYER_STATE1_GETTING_ITEM|PLAYER_STATE1_START_CHANGING_HELD_ITEM))) {
        qmOpen=0; return 0;
    }
    if(edge) {
        if(qmOpen) { QM_Refresh(); QM_Equip(play); qmOpen=0; return 1; }
        QM_Refresh(); if(!qmCount) return 0;
        qmOpen=1; qmIndex=0; qmDir=0; qmRepeat=0; qmMoved=0; return 1;
    }
    if(!qmOpen) return 0;
    QM_Refresh(); if(!qmCount) {qmOpen=0;return 0;}
    if((in->cur.button & BTN_DLEFT) || in->cur.stick_x < -35) dir=-1;
    if((in->cur.button & BTN_DRIGHT) || in->cur.stick_x > 35) dir=1;
    if(dir && (dir!=qmDir || --qmRepeat<=0)) {
        qmIndex=(qmIndex+qmCount+dir)%qmCount; qmMoved=1; qmRepeat=(dir!=qmDir)?7:3;
    }
    if(!dir) qmRepeat=0;
    qmDir=dir; return 1;
}
int QuickMenu_GetItem(int index) { return qmOpen && index>=0 && index<qmCount ? qmEntries[index].item : -1; }
int QuickMenu_GetCount(void) { return qmOpen?qmCount:0; }
int QuickMenu_GetIndex(void) { return qmIndex; }
