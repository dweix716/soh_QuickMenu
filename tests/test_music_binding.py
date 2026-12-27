import ast
from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'apply.py').read_text(encoding='utf-8')

class MusicBindingTest(unittest.TestCase):
    def test_default_and_migration(self):
        tree = ast.parse(SOURCE)
        tuples = [node for node in ast.walk(tree) if isinstance(node, ast.Tuple)
                  and len(node.elts) == 2 and all(isinstance(x, ast.Constant) and isinstance(x.value, str) for x in node.elts)]
        seed = next(node.elts[1].value for node in tuples if 'SDLControllerButton' in node.elts[1].value and 'QuickMenuMusicBindingInitialized' in node.elts[1].value)
        self.assertIn('SDLControllerButton").c_str(), 4', seed)
        self.assertIn('67108864ButtonMappingIds', seed)
        self.assertIn('if (std::string(CVarGetString(ids, "")).empty())', seed)
        self.assertNotIn('CVarSetInteger("gSettings.QuickMenuNativeBindingsInitialized"', seed.split("// Initialize only the new binding")[1])

    def test_editor_and_mask(self):
        self.assertIn('BTN_QUICKMENU_MUSIC ((CONTROLLERBUTTONS_T)0x04000000)', SOURCE)
        self.assertIn('DrawButtonLine("Toggle Music", portIndex, BTN_QUICKMENU_MUSIC)', SOURCE)
        self.assertIn('addButtonName(BTN_QUICKMENU_MUSIC, "Toggle Music")', SOURCE)

if __name__ == '__main__':
    unittest.main()
