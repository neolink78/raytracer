#include "farm/task_queue.h"

TaskQueue::TaskQueue(int count) : _states(count, State::Waiting), _attempts(count, 0) {
    for (int id = 0; id < count; id++) {
        _waiting.push_back(id);
    }
}

bool TaskQueue::take(int& id, int& attempt) {
    std::unique_lock<std::mutex> lock(_mutex);
    while (true) {
        while (!_waiting.empty() && _states[_waiting.front()] == State::Done) {
            _waiting.pop_front();
        }
        if (!_waiting.empty()) {
            id = _waiting.front();
            _waiting.pop_front();
            _states[id] = State::Taken;
            _attempts[id]++;
            attempt = _attempts[id];
            return true;
        }
        if (_doneCount == static_cast<int>(_states.size())) {
            return false;
        }
        _changed.wait(lock);
    }
}

bool TaskQueue::complete(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (!exists(id) || _states[id] == State::Done) {
        return false;
    }
    _states[id] = State::Done;
    _doneCount++;
    if (_doneCount == static_cast<int>(_states.size())) {
        _changed.notify_all();
    }
    return true;
}

void TaskQueue::giveBack(int id, int attempt) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (!exists(id) || _states[id] != State::Taken || attempt != _attempts[id]) {
        return;
    }
    _states[id] = State::Waiting;
    _waiting.push_front(id);
    _changed.notify_one();
}

int TaskQueue::done() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _doneCount;
}

int TaskQueue::total() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return static_cast<int>(_states.size());
}

bool TaskQueue::finished() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _doneCount == static_cast<int>(_states.size());
}

bool TaskQueue::exists(int id) const { return id >= 0 && id < static_cast<int>(_states.size()); }
