import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "voice_profiles"))
from profile_validator import ProfileValidationError, validate_profile_metadata

class VoiceProfileMetadataTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        self.pid = "0123456789abcdef0123456789abcdef"
        self.meta = {"id": self.pid, "label": "My voice", "created_at": "2026-12-31T00:00:00Z",
                     "engine": "silma", "engine_version": "candidate", "consent": True}

    def test_valid_consent_metadata(self):
        self.assertEqual(validate_profile_metadata(self.root, self.pid, self.meta), self.root.resolve() / self.pid)

    def test_missing_consent_rejected(self):
        m = dict(self.meta); del m["consent"]
        with self.assertRaises(ProfileValidationError):
            validate_profile_metadata(self.root, self.pid, m)

    def test_false_consent_rejected(self):
        m = dict(self.meta); m["consent"] = False
        with self.assertRaises(ProfileValidationError):
            validate_profile_metadata(self.root, self.pid, m)

    def test_unknown_engine_rejected(self):
        m = dict(self.meta); m["engine"] = "unreviewed"
        with self.assertRaises(ProfileValidationError):
            validate_profile_metadata(self.root, self.pid, m)

    def test_profile_id_mismatch_rejected(self):
        m = dict(self.meta); m["id"] = "f" * 32
        with self.assertRaises(ProfileValidationError):
            validate_profile_metadata(self.root, self.pid, m)

    def test_unsafe_id_rejected(self):
        with self.assertRaises(ProfileValidationError):
            validate_profile_metadata(self.root, "../escape", self.meta)

if __name__ == "__main__":
    unittest.main()
