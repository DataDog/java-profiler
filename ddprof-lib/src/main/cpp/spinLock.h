/*
 * Copyright 2017 Andrei Pangin
 * Copyright 2026, Datadog, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _SPINLOCK_H
#define _SPINLOCK_H

#include "arch.h"
#include <cassert>

// Cannot use regular mutexes inside signal handler.
// This lock is based on CAS busy loop. GCC atomic builtins imply full barrier.
// Aligned to cache line size (64 bytes) to prevent false sharing between SpinLock instances
class alignas(DEFAULT_CACHE_LINE_SIZE) SpinLock {
private:
  //  0 - unlocked
  //  1 - exclusive lock
  // <0 - shared lock
  volatile int _lock;
  char _padding[DEFAULT_CACHE_LINE_SIZE - sizeof(_lock)];
public:
  explicit constexpr SpinLock(int initial_state = 0) : _lock(initial_state), _padding() {
    static_assert(sizeof(SpinLock) == DEFAULT_CACHE_LINE_SIZE);
  }
  // Non-copyable
  SpinLock(const SpinLock&) = delete;
  SpinLock& operator=(const SpinLock&) = delete;

  void reset() { __atomic_store_n(&_lock, 0, __ATOMIC_RELAXED); }

  bool tryLock() { return __sync_bool_compare_and_swap(&_lock, 0, 1); }

  void lock() {
    while (!tryLock()) {
      spinPause();
    }
  }

  void unlock() {
    assert(__atomic_load_n(&_lock, __ATOMIC_RELAXED) == 1);
    __sync_fetch_and_sub(&_lock, 1);
  }

  // Spin budget for bounded shared acquisition in signal handlers.
  // Bounds the number of CAS-retry iterations under reader contention;
  // does NOT bound wall-clock latency (CAS stall time is hardware-dependent).
  static constexpr int DEFAULT_SHARED_SPIN_BUDGET = 256;
  // Passed as max_spins to OptionalSharedLockGuard: fail only while an
  // exclusive lock is held, and keep retrying under reader contention
  // (tryLockShared() without a budget).
  static constexpr int NO_SPIN_BUDGET = -1;

  bool tryLockShared() {
    // Spins while no exclusive lock is held and the CAS to acquire a shared
    // lock fails (due to concurrent reader contention). Returns false ONLY when
    // an exclusive lock is observed (_lock > 0); never returns false spuriously.
    int value;
    while ((value = __atomic_load_n(&_lock, __ATOMIC_ACQUIRE)) <= 0) {
      if (__sync_bool_compare_and_swap(&_lock, value, value - 1)) {
        return true;
      }
      spinPause();
    }
    return false;
  }

  // Bounded variant for signal-handler paths. Returns false when an exclusive
  // lock is observed OR the spin budget is exhausted under reader contention.
  bool tryLockShared(int max_spins) {
    int value;
    int spins = 0;
    while ((value = __atomic_load_n(&_lock, __ATOMIC_ACQUIRE)) <= 0) {
      if (__sync_bool_compare_and_swap(&_lock, value, value - 1)) {
        return true;
      }
      if (++spins >= max_spins) {
        return false;
      }
      spinPause();
    }
    return false;
  }

  void lockShared() {
    int value;
    while ((value = __atomic_load_n(&_lock, __ATOMIC_ACQUIRE)) > 0 ||
           !__sync_bool_compare_and_swap(&_lock, value, value - 1)) {
      spinPause();
    }
  }

  void unlockShared() {
    assert(__atomic_load_n(&_lock, __ATOMIC_RELAXED) < 0);
    __sync_fetch_and_add(&_lock, 1);
  }
};

// RAII guard classes for automatic lock management
class SharedLockGuard {
private:
  SpinLock* _lock;
public:
  explicit SharedLockGuard(SpinLock* lock) : _lock(lock) {
    _lock->lockShared();
  }
  ~SharedLockGuard() {
    _lock->unlockShared();
  }
  // Non-copyable and non-movable
  SharedLockGuard(const SharedLockGuard&) = delete;
  SharedLockGuard& operator=(const SharedLockGuard&) = delete;
  SharedLockGuard(SharedLockGuard&&) = delete;
  SharedLockGuard& operator=(SharedLockGuard&&) = delete;
};

// Acquires a shared lock with a bounded CAS-retry budget. Returns without
// acquiring (ownsLock() == false) when an exclusive lock is observed or
// the spin budget is exhausted under reader contention. With
// SpinLock::NO_SPIN_BUDGET it fails only when an exclusive lock is observed.
// Safe to use in signal-handler paths.
class OptionalSharedLockGuard {
  SpinLock* _lock;
public:
  explicit OptionalSharedLockGuard(
      SpinLock* lock, int max_spins = SpinLock::DEFAULT_SHARED_SPIN_BUDGET)
      : _lock(lock) {
    bool acquired = max_spins == SpinLock::NO_SPIN_BUDGET
                        ? _lock->tryLockShared()
                        : _lock->tryLockShared(max_spins);
    if (!acquired) {
      _lock = nullptr;
    }
  }
  ~OptionalSharedLockGuard() {
    if (_lock != nullptr) {
      _lock->unlockShared();
    }
  }
  bool ownsLock() const { return _lock != nullptr; }

  // Non-copyable and non-movable
  OptionalSharedLockGuard(const OptionalSharedLockGuard&) = delete;
  OptionalSharedLockGuard& operator=(const OptionalSharedLockGuard&) = delete;
  OptionalSharedLockGuard(OptionalSharedLockGuard&&) = delete;
  OptionalSharedLockGuard& operator=(OptionalSharedLockGuard&&) = delete;
};

// Takes the exclusive lock with a single tryLock(): never waits, so it fails
// (ownsLock() == false) while any shared or exclusive holder is present.
class OptionalExclusiveLockGuard {
  SpinLock* _lock;
public:
  explicit OptionalExclusiveLockGuard(SpinLock* lock)
      : _lock(lock->tryLock() ? lock : nullptr) {}
  ~OptionalExclusiveLockGuard() {
    if (_lock != nullptr) {
      _lock->unlock();
    }
  }
  bool ownsLock() const { return _lock != nullptr; }

  // Non-copyable and non-movable
  OptionalExclusiveLockGuard(const OptionalExclusiveLockGuard&) = delete;
  OptionalExclusiveLockGuard& operator=(const OptionalExclusiveLockGuard&) = delete;
  OptionalExclusiveLockGuard(OptionalExclusiveLockGuard&&) = delete;
  OptionalExclusiveLockGuard& operator=(OptionalExclusiveLockGuard&&) = delete;
};

class ExclusiveLockGuard {
private:
  SpinLock* _lock;
public:
  explicit ExclusiveLockGuard(SpinLock* lock) : _lock(lock) {
    _lock->lock();
  }
  ~ExclusiveLockGuard() {
    _lock->unlock();
  }
  // Non-copyable and non-movable
  ExclusiveLockGuard(const ExclusiveLockGuard&) = delete;
  ExclusiveLockGuard& operator=(const ExclusiveLockGuard&) = delete;
  ExclusiveLockGuard(ExclusiveLockGuard&&) = delete;
  ExclusiveLockGuard& operator=(ExclusiveLockGuard&&) = delete;
};

#endif // _SPINLOCK_H
