import ast
from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'apply.py').read_text(encoding='utf-8')

class MusicBindingTest(unittest.TestCase):
    def test_default_and_migration(self):
        tree = ast.parse(SOURCE)
        tuples = [node for node in ast.walk(tree) if isinstance(node, ast.Tuple)
                  and len(node.elts) == 2 and all(isinstance(x, ast.Constant) and isinstance(x.value, str) for x in node.elts)]
        seed = next(node.elts[1].value for node in tuples if 'QuickMenuThreeBindingsV1' in node.elts[1].value and 'SDLControllerAxis' in node.elts[1].value)
        self.assertIn('const int masks[] = { 0x01000000, 0x02000000, 0x04000000 }', seed)
        self.assertIn('int axis=3+i', seed)
        self.assertIn('CVarSetInteger((base+".Bitmask").c_str(),masks[i])', seed)
        self.assertIn('CVarSetString(oldIds.c_str(), "")', seed)
        self.assertIn('if (!CVarGetInteger("gSettings.QuickMenuThreeBindingsV1", 0))', seed)

    def test_editor_and_mask(self):
        self.assertIn('BTN_QUICKMENU_MUSIC ((CONTROLLERBUTTONS_T)0x04000000)', SOURCE)
        self.assertIn('DrawButtonLine("Toggle Sheet Music", portIndex, BTN_QUICKMENU_MUSIC)', SOURCE)
        self.assertIn('addButtonName(BTN_QUICKMENU_MUSIC, "Toggle Sheet Music")', SOURCE)

if __name__ == '__main__':
    unittest.main()
