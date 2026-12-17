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

#include "arguments.h"
#include "vmEntry.h"

#include <algorithm>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

// Predefined value that denotes successful operation
const Error Error::OK(NULL);

// Extra buffer space for expanding file pattern
const size_t EXTRA_BUF_SIZE = 512;

static const Multiplier NANOS[] = {
    {'n', 1}, {'u', 1000}, {'m', 1000000}, {'s', 1000000000}, {0, 0}};
static const Multiplier BYTES[] = {
    {'b', 1}, {'k', 1024}, {'m', 1048576}, {'g', 1073741824}, {0, 0}};
static const Multiplier SECONDS[] = {
    {'s', 1}, {'m', 60}, {'h', 3600}, {'d', 86400}, {0, 0}};
static const Multiplier UNIVERSAL[] = {
    {'n', 1}, {'u', 1000}, {'m', 1000000},    {'s', 1000000000},
    {'b', 1}, {'k', 1024}, {'g', 1073741824}, {0, 0}};

// Simulate switch statement over string hashes
#define SWITCH(arg)                                                            \
  if (0)

#define CASE(s)                                                                \
  }                                                                            \
  else if (strcasecmp(arg, s) == 0) {

#define DEFAULT()                                                              \
  }                                                                            \
  else {

// Parses agent arguments.
// The format of the string is:
//     arg[,arg...]
// where arg is one of the following options:
//     start              - start profiling
//     resume             - start or resume profiling without resetting
//     collected data stop               - stop profiling check              -
//     check if the specified profiling event is available status             -
//     print profiling status (inactive / running for X seconds) list - show the
//     list of available profiling events version[=full]     - display the agent
//     version event=EVENT        - which event to trace (cpu, wall,
//     cache-misses, etc.) cpu[=INTERVAL]     - enable CPU profiling with the
//     specified sampling interval wall[=INTERVAL]    - enable wall-clock
//     profiling with the specified sampling interval walltpt=THREADS    -
//     sample THREADS threads per tick in wall-clock profiling
//     memory[=BYTES[:[a|[l|L[:RATIO]]]]]
//                        - memory profiling with suggested interval in bytes
//                        - 'a'=record allocation,'l'=record liveness,'L'=record
//                        liveness and heap usage
//                        - RATIO is a floating point number between 0.01
//                        and 1.0 to subsample live samples
//                        - eg. 'memory=1048576:a:L:0.1' to sample every 1MB
//                        with allocation, liveness and heap usage tracking,
//                          and keep the liveness track of 10% of the allocation
//                          samples
//     generations        - track surviving generations
//     referencechains[=BOOL[:hops=N][:budget=N][:ttl=N][:framecap=N][:pausetarget=N][:painbudget=N][:firstpassbudget=N]]
//                        - (off by default) tag/BFS-walk live-heap
//                          samples' referrer chains back toward a GC root.
//                          pausetarget=N (ms) is the pause-time-SLO ceiling
//                          the engine's pacing controller adapts the effective
//                          budget/cadence toward. painbudget=N (percent)
//                          bounds how much
//                          wall-clock time a *restarted* search (one begun
//                          after a prior search already completed/abandoned)
//                          may spend on average (the restarted-search pain budget).
//                          firstpassbudget=N overrides just the search's
//                          one-shot, root-seeded first pass's edge budget
//                          (default 0 - the engine auto-scales it from
//                          budget=N instead) since that pass alone
//                          decides which GC roots ever enter the frontier at
//                          all, unlike every later pass's cheap, incremental
//                          per-node expansion.
//                          Sub-options are placeholders pending future tuning
//     lightweight[=BOOL] - enable lightweight profiling - events without
//     stacktraces (default: true)
//     remotesym[=BOOL]   - enable remote symbolication for native frames
//                          (stores build-id and PC offset instead of symbol names)
//     jfr                - dump events in Java
//     Flight Recorder format interval=N         - sampling interval in ns
//     (default: 10'000'000, i.e. 10 ms) jstackdepth=N      - maximum Java stack
//     depth (default: 2048) safemode=BITS      - disable stack recovery
//     techniques (default: 0, i.e. everything enabled) file=FILENAME      -
//     output file name for dumping log=FILENAME       - log warnings and errors
//     to the given dedicated stream loglevel=LEVEL     - logging level: TRACE,
//     DEBUG, INFO, WARN, ERROR, or NONE filter=FILTER      - thread filter
//     cstack=MODE        - how to collect C stack frames in addition to Java
//     stack
//                          MODE is 'fp', 'dwarf', 'lbr', 'vm' or 'no'
//     allocstack=MODE    - how allocation/live-heap samples capture their Java
//                          stack: 'vm' (VM stack walker, the default on HotSpot
//                          with cstack=vm/vmx), 'jvmti' (GetStackTrace) or
//                          'verify' (vm, cross-checked against GetStackTrace);
//                          either way the stacks are Java-only, also with vmx
//     allkernel          - include only kernel-mode events
//     alluser            - include only user-mode events
//

// Parses the y/yes,t/true,1 vs n/no,f/false,0 boolean convention. A NULL value
// (bare option, no '=') enables the flag, matching the documented no-value-means-
// enable convention shared by every boolean option in this file. Returns false
// (leaving out untouched) when a non-NULL value matches none of the above, so the
// caller can raise "Invalid <option> value" instead of coercing garbage to a
// default. Takes out by reference since every caller passes a real bool.
static bool parseBoolOption(const char *value, bool &out) {
  if (value == nullptr) {
    out = true;
    return true;
  }
  if (strcmp(value, "y") == 0 || strcmp(value, "yes") == 0 ||
      strcmp(value, "t") == 0 || strcmp(value, "true") == 0 ||
      strcmp(value, "1") == 0) {
    out = true;
    return true;
  }
  if (strcmp(value, "n") == 0 || strcmp(value, "no") == 0 ||
      strcmp(value, "f") == 0 || strcmp(value, "false") == 0 ||
      strcmp(value, "0") == 0) {
    out = false;
    return true;
  }
  return false;
}

Error Arguments::parse(const char *args) {
  if (args == NULL) {
    return Error::OK;
  }

  size_t len = strlen(args);
  if (_buf != NULL) {
    free(_buf);
  }
  _buf = (char *)malloc(len + EXTRA_BUF_SIZE + 1);
  if (_buf == NULL) {
    return Error("Not enough memory to parse arguments");
  }
  char *args_copy = strcpy(_buf + EXTRA_BUF_SIZE, args);

  const char *msg = NULL;

  for (char *arg = strtok(args_copy, ","); arg != NULL;
       arg = strtok(NULL, ",")) {
    char *value = strchr(arg, '=');
    if (value != NULL)
      *value++ = 0;

    SWITCH(arg) {
      // Actions
      CASE("start")
      _action = ACTION_START;

      CASE("resume")
      _action = ACTION_RESUME;

      CASE("stop")
      _action = ACTION_STOP;

      CASE("check")
      _action = ACTION_CHECK;

      CASE("status")
      _action = ACTION_STATUS;

      CASE("list")
      _action = ACTION_LIST;

      CASE("version")
      _action = ACTION_VERSION;

      CASE("jfr")
      if (value != NULL) {
        _jfr_options = (int)strtol(value, NULL, 0);
      }

      CASE("cpu")
      _cpu = value == NULL ? 0 : parseUnits(value, NANOS);
      if (_cpu < 0) {
        msg = "cpu must be >= 0";
      }
      // vtable_target: resolve vtable/itable stub receiver classes in CPU traces.
      // Signal handler stores the raw receiver VMSymbol* in a BCI_VTABLE_RECEIVER*
      // frame (no lock, no map lookup, no allocation). Resolution happens at dump
      // time via SafeAccess-protected reads in Lookup::resolveVTableReceiver,
      // which is crash-safe against concurrent class unloading. _class_map only
      // grows with classes actually sampled during the chunk.
      _features.vtable_target = 1;

      CASE("wall")
      if (value == NULL) {
        _wall = 0;
      } else {
        if (value[0] == '~') {
          _wall_collapsing = true;
          _wall = parseUnits(value + 1, NANOS);
        } else {
          _wall = parseUnits(value, NANOS);
        }
      }
      if (_wall < 0) {
        msg = "wall must be >= 0";
      }

      CASE("walltpt")
      if (value == NULL || (_wall_threads_per_tick = atoi(value)) <= 0) {
        msg = "walltpt must be > 0";
      }

      CASE("event")
      if (value == NULL || value[0] == 0) {
        msg = "event must not be empty";
      } else if (strcmp(value, EVENT_ALLOC) == 0) {
        if (_memory < 0)
          _memory = 0;
      } else if (_event != NULL) {
        msg = "Duplicate event argument";
      } else {
        _event = value;
      }

      CASE("memory")
      char *config = value ? strchr(value, ':') : nullptr;
      char *ratio = nullptr;
      if (config) {
        *(config++) = 0; // terminate the 'value' string and update the pointer
                         // to the 'config' section
        ratio = strchr(config, ':');
        if (ratio) {
          *(ratio++) = 0; // terminate the preceding 'config' string and update
                          // the pointer to the 'ratio' section
        }
      }
      _memory =
          value == nullptr ? DEFAULT_ALLOC_INTERVAL : parseUnits(value, BYTES);
      if (_memory >= 0) {
        if (config) {
          if (strchr(config, 'a')) {
            _record_allocations = true;
          }
          if (strchr(config, 'l')) {
            _record_liveness = true;
          } else if (strchr(config, 'L')) {
            _record_liveness = true;
            _record_heap_usage = true;
          }
          if (_record_liveness && ratio) { // live-sample ratio is only
                                           // applicable when tracking liveness
            char *endptr;
            _live_samples_ratio =
                std::max(std::min(strtod(ratio, &endptr), 1.0),
                         0.01); // subsample at least 1% but not more than 100%
          }
        } else {
          // enable both allocations and liveness tracking
          _record_allocations = true;
          _record_liveness = true;
        }
      }

      CASE("generations")
      if (!parseBoolOption(value, _gc_generations)) {
        msg = "Invalid generations value";
      }
      if (_gc_generations && _memory <= 0) {
        _memory =
            4 * 1024 *
            1024; // very conservative sampling interval to reduce overhead
      }

      CASE("interval")
      if (value == NULL || (_interval = parseUnits(value, UNIVERSAL)) <= 0) {
        msg = "Invalid interval";
      }

      CASE("jstackdepth")
      if (value == NULL || (_jstackdepth = atoi(value)) <= 0) {
        msg = "jstackdepth must be > 0";
      }

      CASE("fjmethodid")
      if (value != nullptr) {
        if (strcmp(value, "false") == 0) {
          _force_jmethodID = false;
          _lazy_jmethodID = false;
        } else if (strcmp(value, "true") == 0) {
          _force_jmethodID = true;
          _lazy_jmethodID = false;
        } else if (strcmp(value, "lazy") == 0) {
          _force_jmethodID = false;
          _lazy_jmethodID = true;
        } else {
          msg = "Invalid jmethodID creation value";
        }
      }

      CASE("safemode")
      _safe_mode = value == NULL ? INT_MAX : (int)strtol(value, NULL, 0);

      CASE("file")
      if (value == NULL || value[0] == 0) {
        msg = "file must not be empty";
      }
      _file = value;

      CASE("log")
      _log = value == NULL || value[0] == 0 ? NULL : value;

      CASE("loglevel")
      if (value == NULL || value[0] == 0) {
        msg = "loglevel must not be empty";
      }
      _loglevel = value;

      // Filters
      CASE("filter")
      _filter = value == NULL ? "" : value;

      CASE("allkernel")
      _ring = RING_KERNEL;

      CASE("alluser")
      _ring = RING_USER;

      CASE("cstack")
      if (value != NULL) {
        if (strcmp(value, "fp") == 0) {
          _cstack = CSTACK_FP;
        } else if (strcmp(value, "dwarf") == 0) {
          _cstack = CSTACK_DWARF;
        } else if (strcmp(value, "lbr") == 0) {
          _cstack = CSTACK_LBR;
        } else if (strcmp(value, "vm") == 0) {
          _cstack = CSTACK_VM;
        } else if (strcmp(value, "vmx") == 0) {
          // cstack=vmx is a shorthand for cstack=vm,features=mixed; carrier-frame
          // unwinding is enabled automatically since vmx already traverses entry frames
          _cstack = CSTACK_VM;
          _features.mixed = 1;
          _features.carrier_frames = 1;
        } else if (strcmp(value, "no") == 0) {
          _cstack = CSTACK_NO;
        } else {
          msg = "Invalid cstack value";
        }
      }

      CASE("allocstack")
      if (value != NULL && strcmp(value, "vm") == 0) {
        _alloc_stack = ALLOCSTACK_VM;
      } else if (value != NULL && strcmp(value, "jvmti") == 0) {
        _alloc_stack = ALLOCSTACK_JVMTI;
      } else if (value != NULL && strcmp(value, "verify") == 0) {
        _alloc_stack = ALLOCSTACK_VERIFY;
      } else {
        msg = "Invalid allocstack value";
      }

      CASE("attributes")
      if (value != NULL) {
        std::string input(value);
        std::size_t start = 0;
        std::size_t end;
        while ((end = input.find(";", start)) != std::string::npos) {
          _context_attributes.push_back(input.substr(start, end - start));
          start = end + 1;
        }
        _context_attributes.push_back(input.substr(start));
      }

      CASE("lightweight")
      if (value != NULL && !parseBoolOption(value, _lightweight)) {
        msg = "Invalid lightweight value";
      }

      CASE("mcleanup")
      // No value means enable.
      if (!parseBoolOption(value, _enable_method_cleanup)) {
        msg = "Invalid mcleanup value";
      }

      CASE("remotesym")
      // No value means enable.
      if (!parseBoolOption(value, _remote_symbolication)) {
        msg = "Invalid remotesym value";
      }

      CASE("jvmtistacks")
      if (!parseBoolOption(value, _jvmtistacks)) {
        msg = "Invalid jvmtistacks value";
      }

      CASE("wallprecheck")
      // No value means enable.
      if (!parseBoolOption(value, _wall_precheck)) {
        msg = "Invalid wallprecheck value";
      }

      CASE("vparkrate")
      // Eligible virtual-thread park TaskBlocks recorded per second at weight 1 before 1-in-N
      // sampling starts; 0 disables the limit.
      if (value == NULL) {
        msg = "vparkrate requires a number of events per second";
      } else {
        char *end;
        errno = 0;
        long rate = strtol(value, &end, 10);
        if (errno != 0 || end == value || *end != 0 || rate < 0 || rate > INT_MAX) {
          msg = "vparkrate must be an integer in 0..INT_MAX";
        } else {
          _virtual_park_rate = rate;
        }
      }

      CASE("wallsampler")
      if (value != NULL) {
          if (strcasecmp(value, "jvmti") == 0) {
              _wallclock_sampler = JVMTI;
          } else if (strcasecmp(value, "asgct") == 0) {
              _wallclock_sampler = ASGCT;
          } else {
              msg = "Invalid wallsampler value";
          }
      }

      CASE("nosanity")
      // A bare 'nosanity' with no value skips the checks.
      if (!parseBoolOption(value, _skip_sanity_checks)) {
        msg = "Invalid nosanity value";
      }

      CASE("nativemem")
      _nativemem = value == NULL ? 0 : parseUnits(value, BYTES);
      if (_nativemem < 0) {
        msg = "nativemem must be >= 0";
      }

      CASE("arenawarn")
      if (value == NULL) {
        msg = "arenawarn requires a percent";
      } else {
        char *end;
        errno = 0;
        long percent = strtol(value, &end, 10);
        if (errno != 0 || end == value || *end != 0 || percent < 0 || percent > 100) {
          msg = "arenawarn must be a number in 0..100";
        } else {
          _arena_warn_percent = (int)percent;
        }
      }

      CASE("natsock")
      if (value != NULL) {
        _nativesocket_interval = parseUnits(value, NANOS);
        if (_nativesocket_interval < 0) {
          msg = "natsock interval must be >= 0";
        } else {
          _nativesocket = true;
        }
      } else {
        _nativesocket = true;
      }

      CASE("referencechains")
      {
        // Sub-options are colon-delimited key=value pairs after the boolean,
        // e.g. "referencechains=true:hops=64:budget=2000". Parsed manually
        // (not via strtok) because the outer arg loop above is itself mid
        // strtok(..., ",") over the same buffer - a nested strtok call would
        // clobber its saved state.
        char *config = value ? strchr(value, ':') : nullptr;
        if (config) {
          *(config++) = 0;
        }
        // A bare 'referencechains' with no value means enable.
        if (!parseBoolOption(value, _reference_chains)) {
          msg = "Invalid referencechains value";
        }
        char *cursor = config;
        while (cursor != NULL) {
          char *next = strchr(cursor, ':');
          if (next) {
            *(next++) = 0;
          }
          char *eq = strchr(cursor, '=');
          if (eq) {
            *(eq++) = 0;
            // Floor every sub-option (and ceiling-clamp hops/budget/framecap)
            // here: a negative hops value would wrap to ~4e9 as u32 and
            // silently disable the hop cap, a negative budget truncates every
            // pass to nothing, and unbounded values flow straight into loop
            // bounds or the frontier table's allocation. One validation boundary
            // for all sub-options instead of scattered downstream clamps.
            if (strcasecmp(cursor, "hops") == 0) {
              _reference_chains_hop_cap =
                  std::min(std::max(atoi(eq), 1), MAX_REFERENCE_CHAINS_HOP_CAP);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_HOP_CAP;
            } else if (strcasecmp(cursor, "budget") == 0) {
              _reference_chains_budget =
                  std::min(std::max(atoi(eq), 1), MAX_REFERENCE_CHAINS_BUDGET);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_BUDGET;
            } else if (strcasecmp(cursor, "ttl") == 0) {
              _reference_chains_ttl_ms = std::max(atol(eq), 0L);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_TTL;
            } else if (strcasecmp(cursor, "framecap") == 0) {
              _reference_chains_frontier_cap = std::min(
                  std::max(atoi(eq), 1), MAX_REFERENCE_CHAINS_FRONTIER_CAP);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_FRONTIER_CAP;
            } else if (strcasecmp(cursor, "pausetarget") == 0) {
              _reference_chains_pause_target_ms = std::max(atol(eq), 0L);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_PAUSE_TARGET;
            } else if (strcasecmp(cursor, "painbudget") == 0) {
              _reference_chains_pain_budget_percent =
                  std::min(std::max(atoi(eq), 0), 100);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_PAIN_BUDGET;
            } else if (strcasecmp(cursor, "firstpassbudget") == 0) {
              _reference_chains_first_pass_budget = std::min(
                  std::max(atoi(eq), 0), MAX_REFERENCE_CHAINS_FIRST_PASS_BUDGET);
              _reference_chains_tuned_mask |= REF_CHAINS_TUNED_FIRST_PASS_BUDGET;
            } else {
              _unknown_args.push_back(cursor);
            }
          } else if (*cursor != 0) {
            _unknown_args.push_back(cursor);
          }
          cursor = next;
        }
      }

      DEFAULT()
      _unknown_args.push_back(arg);
    }
  }

  // Return error only after parsing all arguments, when 'log' is already set
  if (msg != NULL) {
    return Error(msg);
  }

  if (_event == NULL && _cpu < 0 && _wall < 0 && _memory < 0 && _nativemem < 0) {
    _event = EVENT_CPU;
  }

  if (VM::isOpenJ9()) {
    if (_cstack == CSTACK_FP) {
      // J9 is compiled without FP
      //   switch to DWARF for better results
      _cstack = CSTACK_DWARF;
    }
  }

  return Error::OK;
}

const char *Arguments::file() {
  if (_file != NULL && strchr(_file, '%') != NULL) {
    return expandFilePattern(_file);
  }
  return _file;
}

// Expands the following patterns:
//   %p       process id
//   %t       timestamp (yyyyMMdd-hhmmss)
//   %n{MAX}  sequence number
//   %{ENV}   environment variable
const char *Arguments::expandFilePattern(const char *pattern) {
  char *ptr = _buf;
  char *end = _buf + EXTRA_BUF_SIZE - 1;

  while (ptr < end && *pattern != 0) {
    char c = *pattern++;
    if (c == '%') {
      c = *pattern++;
      if (c == 0) {
        break;
      } else if (c == 'p') {
        ptr += snprintf(ptr, end - ptr, "%d", getpid());
        continue;
      } else if (c == 't') {
        time_t timestamp = time(NULL);
        struct tm t;
        localtime_r(&timestamp, &t);
        ptr += snprintf(ptr, end - ptr, "%d%02d%02d-%02d%02d%02d",
                        t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour,
                        t.tm_min, t.tm_sec);
        continue;
      } else if (c == '{') {
        char env_key[128];
        const char *p = strchr(pattern, '}');
        if (p != NULL && p - pattern < static_cast<int>(sizeof(env_key))) {
          memcpy(env_key, pattern, p - pattern);
          env_key[p - pattern] = 0;
          const char *env_value = getenv(env_key);
          if (env_value != NULL) {
            ptr += snprintf(ptr, end - ptr, "%s", env_value);
            pattern = p + 1;
            continue;
          }
        }
      }
    }
    *ptr++ = c;
  }

  *(ptr < end ? ptr : end) = 0;
  return _buf;
}

long Arguments::parseUnits(const char *str, const Multiplier *multipliers) {
  char *end;
  errno = 0;
  long result = strtol(str, &end, 0);
  if (errno == ERANGE) {
    return -1;
  }

  char c = *end;
  if (c == 0) {
    return result;
  }
  if (c >= 'A' && c <= 'Z') {
    c += 'a' - 'A';
  }

  for (const Multiplier *m = multipliers; m->symbol; m++) {
    if (c == m->symbol) {
      if (m->multiplier != 1 && (result > LONG_MAX / m->multiplier || result < LONG_MIN / m->multiplier)) {
        return -1;
      }
      return result * m->multiplier;
    }
  }

  return -1;
}

Arguments::~Arguments() {
  if (_buf != NULL) {
    free(_buf);
    _buf = NULL;
  }
}

void Arguments::save(Arguments &other) {
  other = *this;
  other._buf = NULL;
  other._shared = true;
}
