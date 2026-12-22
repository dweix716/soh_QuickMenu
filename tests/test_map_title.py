from pathlib import Path
import unittest
SOURCE=(Path(__file__).resolve().parents[1]/'draw.inc').read_text()
class MapTitle(unittest.TestCase):
    def test_chinese_title_restored(self):
        self.assertIn('gPauseDekuTitleCHITex', SOURCE)
        self.assertIn('#if QM_HAS_CHINESE_TITLES', SOURCE)
    def test_map_trace(self):
        for stage in ('validated','setup','title','palette','tlut','marks','floors','submit','complete'):
            self.assertIn(f'QM_MapTrace("{stage}"', SOURCE)
