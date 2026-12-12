"""Regression checks for the QuickMenu room palette source contract.
Run: python tests/test_map_palette.py
This is a source-level regression check, not a game/renderer test.
"""
from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / "draw.inc").read_text()

class MapPaletteContract(unittest.TestCase):
    def test_native_room_index(self):
        self.assertIn("k=play->interfaceCtx.mapPaletteIndex;", SOURCE)
        self.assertNotIn("gMapData->roomPalette[m][play->interfaceCtx.mapRoomNum]", SOURCE)
    def test_reserved_indices(self):
        self.assertIn("return index>0 && index<14;", SOURCE)
        self.assertEqual(SOURCE.count("if(QM_IsRoomPaletteIndex(roomIndex))"), 2)
        self.assertIn("if(!QM_IsRoomPaletteIndex(k))continue;", SOURCE)
    def test_only_visited_room_on_current_floor(self):
        self.assertIn("if(f==VREG(30)", SOURCE)
        self.assertIn("palette[2*k]==2 && palette[2*k+1]==0xBF", SOURCE)
    def test_background_and_rear_preserved(self):
        self.assertIn('98,87,10,16,22,a*QM_CFG("MapOpacity",48,0,100)/100', SOURCE)
        self.assertIn("palette=rear?qmRearPalette:qmPulsePalettes[qmPulseIndex];", SOURCE)

if __name__ == "__main__":
    unittest.main()
