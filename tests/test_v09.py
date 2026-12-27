"""Check V0.9 wiring and run the C decision helpers without game assets."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
MENU = (ROOT / "quickmenu.inc").read_text(encoding="utf-8")
DRAW = (ROOT / "draw.inc").read_text(encoding="utf-8")
CC = shutil.which(os.environ.get("CC", "cc"))


def function(source, name):
    """Read a multiline file-scope C function ending at column zero."""
    start = source.index(" " + name + "(")
    start = source.rindex("\n", 0, start) + 1
    return source[start:source.index("\n}", start) + 2]


class QuickMenuRegression(unittest.TestCase):
    def test_build_version(self):
        version = re.search(r"QuickMenu ([vV][\d.]+):", MENU).group(1)
        for script in ("build-cn.ps1", "build-en.ps1"):
            self.assertIn(f"$version = '{version}'", (ROOT / script).read_text(encoding="utf-8"))
        self.assertIn(f'QuickMenu {version}"', (ROOT / "apply.py").read_text(encoding="utf-8"))

    def test_no_ui_releases_menu_after_sampling_buttons(self):
        tick = function(MENU, "QM_Tick")
        guard = tick.index("GameInteractor_NoUIActive()")
        self.assertLess(tick.index("qmPreviousR3=r3"), guard)
        self.assertIn("QM_ClearAnimation()", tick[guard:tick.index("QM_Animate()")])
        self.assertIn("QM_AudioPause(0)", function(MENU, "QM_ClearAnimation"))

    def test_map_return_discards_early_confirmation_edges(self):
        tick = function(MENU, "QM_Tick")
        guard = tick.index("if(!qmReady || QM_Turning())")
        self.assertLess(guard, tick.index("BTN_B"))
        self.assertLess(guard, tick.index("QM_AxisMove("))
        self.assertLess(guard, tick.index("QM_Confirm("))
        self.assertIn("QuickMenu_PageReady()", MENU.split("int QuickMenu_CanConfirm(void){",1)[1].split("}",1)[0])

    def test_helpers_used_by_draw_and_input(self):
        self.assertIn("QM_EquipmentItem(", function(MENU, "QM_Refresh"))
        self.assertIn("QM_EquipmentItem(", function(MENU, "QM_Confirm"))
        self.assertIn("!QM_ShowChest(play,pt->chestFlag)", function(DRAW, "QM_DrawDungeon"))
        self.assertIn("QuickMenu_GetClassicTargets(k->classicTargets)", function(MENU, "QM_BuildBlurKey"))

    @unittest.skipUnless(CC, "requires a GCC-compatible C compiler")
    def test_equipment_chest_and_window_states(self):
        source = r"""
#include <assert.h>
#include <string.h>
enum { ITEM_SWORD_KOKIRI=59, ITEM_SWORD_BGS=61, ITEM_SWORD_KNIFE=85,
       SCENE_DEKU_TREE_BOSS=17, SCENE_SHADOW_TEMPLE_BOSS=24 };
typedef struct { int sceneNum; } PlayState;
static struct { int bgsFlag; } gSaveContext;
static int broken;
#define CHECK_OWNED_EQUIP_ALT(t, s) broken
#define Flags_GetTreasure(p, flag) ((flag)==3)
static int qmDrawSession=1, qmClassicInit=1, qmClassicTarget[4]={0,2,0,1};
int QuickMenu_Session(void){return 1;}
"""
        source += function(MENU, "QM_EquipmentItem") + "\n"
        source += function(DRAW, "QM_ShowChest") + "\n"
        source += function(DRAW, "QuickMenu_GetClassicTargets") + "\n"
        source += r"""
int main(void){
    int key[4], next[4];
    PlayState play={0};
    assert(QM_EquipmentItem(0,3)==ITEM_SWORD_BGS);
    broken=1;
    assert(QM_EquipmentItem(0,3)==ITEM_SWORD_KNIFE);
    gSaveContext.bgsFlag=1;
    assert(QM_EquipmentItem(0,3)==ITEM_SWORD_BGS);
    assert(QM_ShowChest(&play,2) && !QM_ShowChest(&play,3));
    for(play.sceneNum=17;play.sceneNum<=24;play.sceneNum++)
        assert(!QM_ShowChest(&play,2) && !QM_ShowChest(&play,3));
    QuickMenu_GetClassicTargets(key);
    qmClassicTarget[1]=0;
    QuickMenu_GetClassicTargets(next);
    assert(key[1]==2 && next[1]==0 && next[3]==1);
    qmDrawSession=0;
    QuickMenu_GetClassicTargets(next);
    assert(!next[0] && !next[1] && !next[2] && !next[3]);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "check.c"
            path.write_text(source, encoding="utf-8")
            exe = path.with_suffix(".exe")
            subprocess.run([CC, "-std=c11", str(path), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
