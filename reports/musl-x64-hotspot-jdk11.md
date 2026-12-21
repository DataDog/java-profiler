---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 05:36:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 12 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 47-58 cores)</summary>

```
1797849063 58
1797849068 58
1797849073 56
1797849078 56
1797849083 47
1797849088 47
1797849093 47
1797849098 47
1797849103 52
1797849108 52
1797849113 52
1797849118 52
1797849123 52
1797849128 52
1797849133 57
1797849138 57
1797849143 57
1797849148 57
1797849153 57
1797849158 57
```
</details>

---

