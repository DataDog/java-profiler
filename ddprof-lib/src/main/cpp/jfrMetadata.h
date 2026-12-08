/*
 * Copyright 2020 Andrei Pangin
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

#ifndef _JFRMETADATA_H
#define _JFRMETADATA_H

#include <map>
#include <stdio.h>
#include <string>
#include <vector>

// Pool type ids sit above every id in a JDK JFR chunk (JDK 8 numbers its pool types from 20):
// jdk.jfr shares one pool per type id across chunks, so a shared id feeds our values to the JDK
// type's factory. Reference simple types only as pool fields: jdk.jfr resolves inline ones by hash order.
constexpr int JFR_POOL_TYPE_BASE = 1 << 20;

enum JfrType {
  T_METADATA = 0,
  T_CPOOL = 1,

  T_BOOLEAN = 4,
  T_CHAR = 5,
  T_FLOAT = 6,
  T_DOUBLE = 7,
  T_BYTE = 8,
  T_SHORT = 9,
  T_INT = 10,
  T_LONG = 11,

  T_STRING = JFR_POOL_TYPE_BASE + 0,
  T_CLASS = JFR_POOL_TYPE_BASE + 1,
  T_THREAD = JFR_POOL_TYPE_BASE + 2,
  T_CLASS_LOADER = JFR_POOL_TYPE_BASE + 3,
  T_FRAME_TYPE = JFR_POOL_TYPE_BASE + 4,
  T_THREAD_STATE = JFR_POOL_TYPE_BASE + 5,
  T_STACK_TRACE = JFR_POOL_TYPE_BASE + 6,
  T_STACK_FRAME = JFR_POOL_TYPE_BASE + 7,
  T_METHOD = JFR_POOL_TYPE_BASE + 8,
  T_PACKAGE = JFR_POOL_TYPE_BASE + 9,
  T_SYMBOL = JFR_POOL_TYPE_BASE + 10,
  T_LOG_LEVEL = JFR_POOL_TYPE_BASE + 11,
  T_ATTRIBUTE_VALUE = JFR_POOL_TYPE_BASE + 12,
  T_EXECUTION_MODE = JFR_POOL_TYPE_BASE + 13,

  T_EVENT = 100,
  T_EXECUTION_SAMPLE = 101,
  T_METHOD_SAMPLE = 102,
  T_ALLOC = 103,
  // <empty slot> = 104,
  T_HEAP_LIVE_OBJECT = 105,
  T_MONITOR_ENTER = 106,
  T_THREAD_PARK = 107,
  T_CPU_LOAD = 108,
  T_ACTIVE_RECORDING = 109,
  T_ACTIVE_SETTING = 110,
  T_OS_INFORMATION = 111,
  T_CPU_INFORMATION = 112,
  T_CPU_TSC = 113,
  T_JVM_INFORMATION = 114,
  T_INITIAL_SYSTEM_PROPERTY = 115,
  T_NATIVE_LIBRARY = 116,
  T_LOG = 117,
  T_WALLCLOCK_SAMPLE_EPOCH = 118,
  T_ENDPOINT = 119,
  T_DATADOG_SETTING = 120,
  T_HEAP_USAGE = 121,
  T_DATADOG_PROFILER_CONFIG = 122,
  T_QUEUE_TIME = 123,
  T_DATADOG_CLASSREF_CACHE = 124,
  T_DATADOG_COUNTER = 125,
  T_UNWIND_FAILURE = 126,
  T_MALLOC = 127,
  T_NATIVE_SOCKET = 128,
  // Reporting surface for the reference-chain engine - a reconstructed
  // referrer-type chain, and a
  // distinct event for a search abandoned before reaching a target (design
  // doc's "no silent truncation" requirement), see jfrMetadata.cpp.
  T_REFERENCE_CHAIN = 129,
  T_REFERENCE_CHAIN_ABANDONED = 130,
  // glibc malloc arena detector, see mallocArenaEvents.h.
  T_MALLOC_ARENA_WARNING = 131,
  T_MALLOC_ARENA_STATS = 132,
  T_TASK_BLOCK = 133,
  // 136 is reserved for datadog.LogicalWait.
  T_LOGICAL_TASK = 134,
  T_LOGICAL_EDGE = 135,
  T_ANNOTATION = 200,
  T_LABEL = 201,
  T_CATEGORY = 202,
  T_TIMESTAMP = 203,
  T_TIMESPAN = 204,
  T_DATA_AMOUNT = 205,
  T_MEMORY_ADDRESS = 206,
  T_UNSIGNED = 207,
  T_PERCENTAGE = 208
};

class Attribute {
public:
  int _key;
  int _value;

  Attribute(int key, int value) : _key(key), _value(value) {}
};

class Element {
protected:
  static std::map<std::string, int> _string_map;
  static std::vector<std::string> _strings;

  static int getId(const char *s) {
    std::string str(s);
    int id = _string_map[str];
    if (id == 0) {
      id = _string_map[str] = _string_map.size();
      _strings.push_back(str);
    }
    return id - 1;
  }

public:
  const int _name;
  std::vector<Attribute> _attributes;
  std::vector<const Element *> _children;

  Element(const char *name) : _name(getId(name)), _attributes(), _children() {}

  virtual ~Element() = default;

  Element &attribute(const char *key, const char *value) {
    _attributes.push_back(Attribute(getId(key), getId(value)));
    return *this;
  }

  Element &attribute(const char *key, JfrType value) {
    char value_str[16];
    snprintf(value_str, sizeof(value_str), "%i", value);
    return attribute(key, value_str);
  }

  Element &operator<<(const Element &child) {
    if (!const_cast<Element &>(child).is_nofield()) {
      _children.push_back(&child);
    }
    return *this;
  }

  Element &operator||(const std::vector<std::string> &customAttributes) {
    for (auto name : customAttributes) {
      Element *child = new Element("field");
      child->attribute("name", name.c_str());
      child->attribute("class", T_ATTRIBUTE_VALUE);
      child->attribute("constantPool", "true");
      _children.push_back(child);
    }
    return *this;
  }

  virtual const bool is_nofield() { return false; }
};

class NoField : public Element {
public:
  NoField(const char *name) : Element(name) {}

  virtual const bool is_nofield() { return true; }
};

class JfrMetadata : Element {
private:
  static JfrMetadata _root;
  static bool _initialized;
  // Track NoField instances allocated during initialize() for cleanup in reset()
  static std::vector<NoField *> _nofields;

  enum FieldFlags {
    F_CPOOL = 0x1,
    F_ARRAY = 0x2,
    F_UNSIGNED = 0x4,
    F_BYTES = 0x8,
    F_TIME_TICKS = 0x10,
    F_TIME_MILLIS = 0x20,
    F_DURATION_TICKS = 0x40,
    F_DURATION_NANOS = 0x80,
    F_DURATION_MILLIS = 0x100,
    F_ADDRESS = 0x200,
    F_PERCENTAGE = 0x400,
  };

  static Element &element(const char *name) { return *new Element(name); }

  static Element &type(const char *name, JfrType id, const char *label = NULL,
                       bool simple = false) {
    Element &e = element("class");
    e.attribute("name", name);
    e.attribute("id", id);
    if (simple) {
      e.attribute("simpleType", "true");
    } else if (id < JFR_POOL_TYPE_BASE) { // pool types have no supertype
      if (id > T_ANNOTATION) {
        e.attribute("superType", "java.lang.annotation.Annotation");
      } else if (id > T_EVENT) {
        e.attribute("superType", "jdk.jfr.Event");
      }
    }
    if (label != NULL) {
      e << annotation(T_LABEL, label);
    }
    return e;
  }

  static Element &field(const char *name, JfrType type,
                        const char *label = NULL, int flags = 0,
                        bool condition = true) {
    if (!condition) {
      NoField *nf = new NoField(name);
      _nofields.push_back(nf); // Track for cleanup in reset()
      return *nf;
    }
    Element &e = element("field");
    e.attribute("name", name);
    e.attribute("class", type);
    if (flags & F_CPOOL) {
      e.attribute("constantPool", "true");
    }
    if (flags & F_ARRAY) {
      e.attribute("dimension", "1");
    }
    if (label != NULL) {
      e << annotation(T_LABEL, label);
    }
    if (flags & F_UNSIGNED) {
      e << annotation(T_UNSIGNED);
    } else if (flags & F_BYTES) {
      e << annotation(T_UNSIGNED) << annotation(T_DATA_AMOUNT, "BYTES");
    } else if (flags & F_TIME_TICKS) {
      e << annotation(T_TIMESTAMP, "TICKS");
    } else if (flags & F_TIME_MILLIS) {
      e << annotation(T_TIMESTAMP, "MILLISECONDS_SINCE_EPOCH");
    } else if (flags & F_DURATION_TICKS) {
      e << annotation(T_TIMESPAN, "TICKS");
    } else if (flags & F_DURATION_NANOS) {
      e << annotation(T_TIMESPAN, "NANOSECONDS");
    } else if (flags & F_DURATION_MILLIS) {
      e << annotation(T_TIMESPAN, "MILLISECONDS");
    } else if (flags & F_ADDRESS) {
      e << annotation(T_UNSIGNED) << annotation(T_MEMORY_ADDRESS);
    } else if (flags & F_PERCENTAGE) {
      e << annotation(T_PERCENTAGE);
    }
    return e;
  }

  static Element &annotation(JfrType type, const char *value = NULL) {
    Element &e = element("annotation");
    e.attribute("class", type);
    if (value != NULL) {
      e.attribute("value", value);
    }
    return e;
  }

  static Element &category(const char *value0, const char *value1 = NULL) {
    Element &e = annotation(T_CATEGORY);
    e.attribute("value-0", value0);
    if (value1 != NULL) {
      e.attribute("value-1", value1);
    }
    return e;
  }

public:
  JfrMetadata();

  // Initialize the JFR metadata tree with standard types and optional context attributes.
  // PRECONDITION: Must be called with Profiler::_state_lock held.
  //               reset() must be called before each initialize() to clean up the prior tree.
  static void initialize(const std::vector<std::string> &contextAttributes);

  // Reset and deallocate the JFR metadata tree.
  // PRECONDITION: Must be called with Profiler::_state_lock held.
  //               Must be called before any signal handlers can fire (all profiling engines stopped).
  static void reset();

  static Element *root() { return &_root; }

  static std::vector<std::string> &strings() { return _strings; }
};

#endif // _JFRMETADATA_H
