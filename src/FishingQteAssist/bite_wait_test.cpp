#include "bite_wait.h"
#include <cassert>
int main() {
    BiteWait w; int a,b;
    assert(!w.Ready(&a,true,1000));
    assert(!w.Ready(&a,true,30999));
    assert(w.Ready(&a,true,31000));
    w.spent=true;
    assert(!w.Ready(&a,true,45000));
    assert(!w.Ready(&a,false,45001));
    assert(!w.Ready(&a,true,45002));
    assert(!w.Ready(&b,true,75002));
    assert(w.Ready(&b,true,105002));
}
