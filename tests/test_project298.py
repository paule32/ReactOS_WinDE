"""Large hardfiles and cooperative file transfer."""
import _repo  # Set up project imports for direct test execution.
import test_project297 as base
from test_project297 import ROOT
import unittest
class Project298(unittest.TestCase):
 def test_hdf256(self):
  base.Project297().run_host('adf298',[ROOT/'src/userland/amiga/adf.c'])
 def test_carrier256(self):
  k=ROOT/'src/kernel/userland';a=ROOT/'src/userland/amiga'
  base.Project297().run_host('hdf298_carrier',[*sorted(k.glob('*.c')),ROOT/'src/native/fat32.c',a/'adf.c',a/'tools.c'],['-DREDE_DOS_HOST'])
