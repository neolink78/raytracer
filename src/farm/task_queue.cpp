#include "farm/task_queue.h"

TaskQueue::TaskQueue(int count) : _done(count, false) {
    for (int id = 0; id < count; id++) {
        _waiting.push_back(id);
    }
}

bool TaskQueue::take(int& id) {
    std::unique_lock<std::mutex> lock(_mutex);
    int count = static_cast<int>(_done.size());
    _changed.wait(lock, [&] { return !_waiting.empty() || _doneCount == count; });
    if (_waiting.empty()) {
        return false;
    }
    id = _waiting.front();
    _waiting.pop_front();
    return true;
}

bool TaskQueue::complete(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (!exists(id) || _done[id]) {
        return false;
    }
    _done[id] = true;
    _doneCount++;
    if (_doneCount == static_cast<int>(_done.size())) {
        _changed.notify_all();
    }
    return true;
}

void TaskQueue::giveBack(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (!exists(id) || _done[id]) {
        return;
    }
    _waiting.push_front(id);
    _changed.notify_one();
}

int TaskQueue::done() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _doneCount;
}

int TaskQueue::total() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return static_cast<int>(_done.size());
}

bool TaskQueue::finished() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _doneCount == static_cast<int>(_done.size());
}

bool TaskQueue::exists(int id) const { return id >= 0 && id < static_cast<int>(_done.size()); }
