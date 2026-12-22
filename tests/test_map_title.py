from pathlib import Path
import unittest
SOURCE=(Path(__file__).resolve().parents[1]/'draw.inc').read_text()
class MapTitle(unittest.TestCase):
    def test_no_unverified_chinese_texture(self):
        self.assertNotIn('TitleCHITex', SOURCE)
    def test_explicit_language_mapping(self):
        for lang,index in [('GER',1),('FRA',2),('JPN',3)]:
            self.assertIn(f'case LANGUAGE_{lang}: lang={index}; break;', SOURCE)
        self.assertIn('default: lang=0; break;', SOURCE)
