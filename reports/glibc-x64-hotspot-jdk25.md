---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-28 05:54:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 41 |
| Sample Rate | 0.68/sec |
| Health Score | 42% |
| Threads | 13 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 83-96 cores)</summary>

```
1798455089 83
1798455094 83
1798455099 83
1798455104 83
1798455110 83
1798455115 83
1798455120 85
1798455125 85
1798455130 85
1798455135 85
1798455140 85
1798455145 85
1798455150 85
1798455155 85
1798455160 85
1798455165 85
1798455170 85
1798455175 85
1798455180 85
1798455185 94
```
</details>

---

