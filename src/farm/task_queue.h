#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

class TaskQueue {
  public:
    explicit TaskQueue(int count);

    bool take(int& id);
    bool complete(int id);
    void giveBack(int id);

    int done() const;
    int total() const;
    bool finished() const;

  private:
    bool exists(int id) const;

    mutable std::mutex _mutex;
    std::condition_variable _changed;
    std::deque<int> _waiting;
    std::vector<bool> _done;
    int _doneCount = 0;
};
