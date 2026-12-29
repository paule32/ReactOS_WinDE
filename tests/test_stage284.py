"""Deterministic tests of the exact PE controller without a wall clock or network."""
import _repo  # Set up project imports for direct test execution.
from pathlib import Path
import subprocess
import tempfile
import unittest


HARNESS = r"""
#include <stdint.h>
#include <assert.h>
typedef unsigned char byte;
#include "flow284.h"

static void pacing(void)
{
    flow=(flow284){0};
    progress284(0,800);
    assert(flow.total==0 && ready284(0));
    start284(1);
    assert(ready284(1) && batch284()==24);
    begin284(1);
    blocked284(3);
    assert(flow.level==0);
    blocked284(4);
    assert(flow.level==1 && batch284()==16);
    blocked284(7);
    assert(flow.level==2 && batch284()==10);
    progress284(8,512);
    blocked284(14);
    assert(flow.level==2);
    blocked284(20);
    assert(flow.level==3 && batch284()==6);
    complete284(20); /* More pending stripes. */
    assert(!ready284(99) && !flow.frames);
    flow.sealed=1;
    complete284(20);
    complete284(20);
    assert(flow.frames==1 && !ready284(20) && ready284(21));
    for(unsigned i=1;i<=12;i++){
        unsigned t=flow.deadline;
        assert(ready284(t));
        begin284(t);
        flow.sealed=1;
        complete284(t+1);
        assert(flow.level==3-i/4 && !ready284(t+1));
    }
    unsigned t=flow.deadline;
    begin284(t);
    flow.sealed=1;
    complete284(t+6);
    assert(flow.level==2);
    for(unsigned i=0;i<8;i++){
        t=flow.deadline;
        begin284(t);
        flow.sealed=1;
        complete284(t+4);
        assert(flow.level==(i<3?2:1));
    }
    assert(ready284(t+204) && flow.level==0);
}
static void accounting(void)
{
    flow=(flow284){0};
    unsigned t=UINT32_MAX-40;
    start284(t);
    for(unsigned i=0;i<5;i++){
        unsigned now=t+i*20;
        begin284(now);
        payload284(1024,256);
        payload284(1024,1024);
        progress284(now,1350);
        flow.sealed=1;
        complete284(now);
    }
    sample284(t+99);
    assert(flow.report.bytesLo==0);
    sample284(t+100);
    assert(flow.report.bytesLo==6750 && flow.report.perSecond==6750);
    assert(flow.report.saved10==375 && flow.report.fps10==50);
    sample284(t+200);
    assert(!flow.report.fps10 && !flow.report.perSecond && flow.report.saved10==375);
    flow.total=UINT32_MAX-2;
    progress284(t+201,500);
    sample284(t+325);
    assert(flow.report.bytesHi==1 && flow.report.bytesLo==497 && flow.report.perSecond==400);
    assert(saving284(0,0)==0 && saving284(128,128)==0);
    assert(saving284(UINT64_C(1)<<42,UINT64_C(1)<<39)==875);
    start284(UINT32_MAX);
    assert(!flow.total && !flow.raw && !flow.report.bytesLo);
    begin284(UINT32_MAX);
    flow.sealed=1;
    complete284(0);
    assert(!ready284(0) && ready284(1));
}
int main(void){pacing();accounting();return 0;}
"""


class FlowTests(unittest.TestCase):
    def test_controller(self):
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work)/'flow284'
            include = Path(__file__).resolve().parents[1]/'src/userland/rdp278'
            subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror',
                            '-I',str(include),'-x','c','-','-o',str(exe)],
                           input=HARNESS,text=True,check=True)
            subprocess.run([str(exe)],check=True)


if __name__ == '__main__':
    unittest.main()
