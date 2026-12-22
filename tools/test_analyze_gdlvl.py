import base64,gzip,unittest,plistlib
from analyze_gdlvl import LevelError,analyze,decode,parse_record

def fixture():
    rows=["1,1,2,10,3,20,57,3","1,1,2,10,3,20,57,3","1,1,2,10,3,20,6,90,57,3","1,8,2,10,3,20,57,3","1,1007,2,50,3,10,51,4","1,1049,2,60,3,10,51,7"]
    inner="header;"+";".join(rows)+";"
    k4=base64.urlsafe_b64encode(gzip.compress(inner.encode())).decode().rstrip("=")
    return base64.urlsafe_b64encode(gzip.compress(plistlib.dumps({"k2":"Fixture","k4":k4})))

class Tests(unittest.TestCase):
    def test_required_properties(self):
        self.assertEqual(parse_record("1,1,2,3,3,4"),{1:"1",2:"3",3:"4"})
        with self.assertRaises(ValueError):parse_record("1,1,2,3")
    def test_nested_decode(self):
        name,level=decode(fixture());self.assertEqual(name,"Fixture");self.assertIn("1,1049",level)
    def test_invalid_container(self):
        with self.assertRaises(LevelError):decode(b"invalid")
    def test_duplicates_not_mutated(self):
        name,level=decode(fixture());r=analyze(name,level)
        self.assertEqual(r["objects"],6);self.assertEqual(r["exact_duplicates"],1)
        self.assertEqual(r["priority_ids"][0]["count"],3)
        self.assertFalse(r["safety"]["deduplication_applied"])
        self.assertFalse(r["safety"]["safe_to_remove_duplicates"])
    def test_semantic_key_order(self):
        r=analyze("Fixture","header;1,1,2,10,3,20,57,3;1,1,57,3,3,20,2,10;")
        self.assertEqual(r["exact_duplicates"],0);self.assertEqual(r["semantic_duplicates"],1)
    def test_trigger_target_not_membership(self):
        r=analyze("Fixture","header;1,1,2,10,3,20,57,3;1,1007,2,50,3,10,51,4;")
        self.assertEqual(r["group3_memberships"],1);self.assertEqual(r["trigger_target_group3_key51"],0)
        self.assertEqual(r["trigger_targets_key51"]["1007"],{"4":1})
if __name__=="__main__":unittest.main()
