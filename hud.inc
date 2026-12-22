/* Draw-only HUD action override. Use the native action texture resolver and
 * the original A-button half-turn, leaving InterfaceContext's live action,
 * texture slots, alpha, positions and gameplay hooks untouched. */
extern int QuickMenu_IsOpen(void), QuickMenu_IsVisible(void);
extern int QuickMenu_MapFocus(void), QuickMenu_MapAvailable(void);
extern int QuickMenu_GetCenter(void), QuickMenu_Session(void);
extern float QuickMenu_MapBlend(void);

enum { QM_HUD_GAME, QM_HUD_DECIDE, QM_HUD_BLANK };
typedef struct {
    int shown, target, phase, session, wasOpen, showReturn;
    float angle;
} QM_HudState;
static QM_HudState qmHud;

static void QM_HudStep(QM_HudState* s, int target, float frames) {
    /* Match Interface_Update: turn the old face 90 degrees, replace the
     * texture, then turn the new face from -90 degrees to zero. */
    if (target != s->target) {
        s->target = target;
        s->phase = 1;
        s->angle = 0.0f;
        return;
    }
    if (!s->phase) return;
    if (frames <= 0.0f) frames = 1.0f;
    s->angle += 31400.0f / frames;
    if (s->phase == 1 && s->angle >= 15700.0f) {
        s->angle = -15700.0f;
        s->shown = s->target;
        s->phase = 2;
    } else if (s->phase == 2 && s->angle >= 0.0f) {
        s->angle = 0.0f;
        s->phase = 0;
    }
}

static void QM_HudPrepare(PlayState* play, int fullUi) {
    int open = QuickMenu_IsOpen();
    int session = QuickMenu_Session();
    int target = QM_HUD_GAME;
    if (!fullUi || GameInteractor_NoUIActive() || play->pauseCtx.state || play->pauseCtx.debugState ||
        (qmHud.wasOpen && !open && !QuickMenu_IsVisible()) ||
        (session != qmHud.session && !open)) {
        qmHud = (QM_HudState){0};
        qmHud.session = session;
        return;
    }
    if (session != qmHud.session) {
        qmHud = (QM_HudState){0};
        qmHud.session = session;
    }
    qmHud.wasOpen = open;
    qmHud.showReturn = open;
    if (open) {
        target = (QuickMenu_MapFocus() ||
                  (QuickMenu_MapAvailable() && QuickMenu_MapBlend() >= 0.5f) ||
                  QuickMenu_GetCenter() < 0) ? QM_HUD_BLANK : QM_HUD_DECIDE;
    }
    QM_HudStep(&qmHud, target, WREG(5));
}

static float QM_HudAngle(InterfaceContext* interfaceCtx) {
    return (qmHud.phase || qmHud.shown != QM_HUD_GAME) ? qmHud.angle : interfaceCtx->unk_1F4;
}

static void* QM_HudATexture(void* nativeTexture) {
    if (qmHud.shown == QM_HUD_GAME) return nativeTexture;
    /* Slots 4 and 5 are private to QuickMenu, separate from native slots. */
    return Interface_ActionLabelTexture(qmHud.shown == QM_HUD_DECIDE ? DO_ACTION_DECIDE : DO_ACTION_NONE, 4);
}

static void* QM_HudBTexture(void* nativeTexture) {
    return qmHud.showReturn ? Interface_ActionLabelTexture(DO_ACTION_RETURN, 5) : nativeTexture;
}
