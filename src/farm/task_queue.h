#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

class TaskQueue {
  public:
    explicit TaskQueue(int count);

    bool take(int& id, int& attempt);
    bool complete(int id);
    void giveBack(int id, int attempt);

    int done() const;
    int total() const;
    bool finished() const;

  private:
    enum class State { Waiting, Taken, Done };

    bool exists(int id) const;

    mutable std::mutex _mutex;
    std::condition_variable _changed;
    std::deque<int> _waiting;
    std::vector<State> _states;
    std::vector<int> _attempts;
    int _doneCount = 0;
};
