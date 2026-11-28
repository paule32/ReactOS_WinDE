import unittest
from regression import matrix

class RegressionTests(unittest.TestCase):
    def test_matrix(self):
        rows = list(matrix(range(1,26)))
        self.assertEqual(len(rows),72)
        self.assertEqual(len(set(rows)),len(rows))
        self.assertIn((17,'pagefault',None),rows)
        self.assertIn((18,'fault',None),rows)
        self.assertEqual([r[2] for r in rows if r[2]], [12,16,32])
    def test_stage1(self):
        self.assertEqual(list(matrix([1])),[(1,'',None)])
