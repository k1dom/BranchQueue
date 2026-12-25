#include "core.hpp"

#include <iostream>
#include <numeric>
int main() {
    TaskGraph graph;
    std::vector<int> values;
    int sum=0, maximum=0;
    auto input=graph.add([&]{ values={3,5,9}; });
    auto a=graph.add([&]{ sum=std::accumulate(values.begin(),values.end(),0); });
    auto b=graph.add([&]{ maximum=*std::max_element(values.begin(),values.end()); });
    auto report=graph.add([&]{ std::cout<<"sum="<<sum<<" max="<<maximum<<'\n'; });
    graph.before(input,a);
    graph.before(input,b);
    graph.before(a,report);
    graph.before(b,report);
    graph.run(2);
}
