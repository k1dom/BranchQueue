#pragma once

#include <algorithm>
#include <condition_variable>
#include <exception>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

class TaskGraph {
    struct Node {
        std::function<void()> fn;
        std::vector<size_t> next;
        size_t degree=0;
    };
    std::vector<Node> nodes;

    void validate(std::vector<size_t> degree,std::vector<size_t> ready) const {
        for (size_t i=0; i<ready.size(); ++i)
            for (auto v : nodes[ready[i]].next)
                if (--degree[v]==0) ready.push_back(v);
        if (ready.size()!=nodes.size()) throw std::logic_error("dependency cycle");
    }
public:
    size_t add(std::function<void()> task) {
        nodes.push_back({std::move(task),{},0});
        return nodes.size()-1;
    }
    void before(size_t a,size_t b) {
        auto& target=nodes.at(b);
        nodes.at(a).next.push_back(b);
        ++target.degree;
    }
    void run(size_t workers) const {
        if (!workers) throw std::invalid_argument("zero workers");
        std::vector<size_t> degree, ready;
        ready.reserve(nodes.size());
        for (const auto& node : nodes) {
            if (!node.degree) ready.push_back(degree.size());
            degree.push_back(node.degree);
        }
        validate(degree,ready);

        std::mutex mutex;
        std::condition_variable cv;
        size_t head=0, remaining=nodes.size();
        std::exception_ptr error;
        auto worker=[&] {
            std::unique_lock lock(mutex);
            for (;;) {
                cv.wait(lock,[&]{ return error || !remaining || head<ready.size(); });
                if (error || !remaining) return;
                auto id=ready[head++];
                lock.unlock();
                try {
                    nodes[id].fn();
                } catch (...) {
                    lock.lock();
                    if (!error) error=std::current_exception();
                    cv.notify_all();
                    return;
                }
                lock.lock();
                --remaining;
                for (auto v : nodes[id].next)
                    if (--degree[v]==0) ready.push_back(v);
                cv.notify_all();
            }
        };
        // Join before reading the exception or destroying shared scheduler state.
        {
            std::vector<std::jthread> pool;
            for (size_t i=0; i<std::min(workers,nodes.size()); ++i)
                pool.emplace_back(worker);
        }
        if (error) std::rethrow_exception(error);
    }
};
