#include "core.hpp"
#include <stdexcept>
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while(false)

#include <atomic>
#include <barrier>
int main() {
    TaskGraph graph;
    graph.run(1);
    bool rejected=false;
    try { graph.run(0); } catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected);
    std::barrier gate(2);
    int start=0, left=0, right=0, result=0;
    auto root=graph.add([&]{ ++start; });
    auto a=graph.add([&]{ gate.arrive_and_wait(); left=start; });
    auto b=graph.add([&]{ gate.arrive_and_wait(); right=start*2; });
    auto sink=graph.add([&]{ result=left+right; });
    graph.before(root,a);
    graph.before(root,b);
    graph.before(a,sink);
    graph.before(b,sink);
    for (int i=1;i<=20;++i) {
        graph.run(2);
        CHECK(result==3*i);
    }
    graph.before(sink,root);
    rejected=false;
    try { graph.run(2); } catch (const std::logic_error&) { rejected=true; }
    CHECK(rejected && start==20);

    TaskGraph fail;
    auto bad=fail.add([]{ throw 42; });
    bool ran=false;
    fail.before(bad,fail.add([&]{ ran=true; }));
    int code=0;
    try { fail.run(2); } catch (int e) { code=e; }
    CHECK(code==42 && !ran);

    TaskGraph wide;
    std::atomic<int> count=0;
    auto final_id=wide.add([&]{ CHECK(count==1000); });
    for (int i=0;i<1000;++i) wide.before(wide.add([&]{ ++count; }),final_id);
    wide.run(8);
    CHECK(count==1000);
}
