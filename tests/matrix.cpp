#include "../Source/Matrix.h"
#include <cassert>
int main() {
    vox::Matrix m;
    m.reset(100);
    m.paint(80,-1,0);
    m.paint(50,200,3);
    for (int b : {1,2,4}) m.paint(0,40,b);
    m.paint(1,1,0);
    assert(m.regions.size()==2 && m.regions.front().start==0 && m.regions.back().end==100);
    m.undoLast();
    assert(m.regions.size()==1);
    m.redoLast();
    assert(m.regions.back().brush==3);
    m.undoLast();
    m.paint(33,44,0);
    assert(m.redo.empty());
    m.reset(0);
    assert(m.regions.empty());
    auto p=vox::envelope(101,2,3,[](int c,int i){return c && i==100 ? -0.7f : 0.f;});
    assert(p[0]==0 && p[1]==0 && p[2]==0.7f);
}
