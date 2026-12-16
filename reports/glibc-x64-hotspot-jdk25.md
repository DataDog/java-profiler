---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 00:03:20 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (6 unique values: 33-68 cores)</summary>

```
1797397175 33
1797397180 33
1797397185 35
1797397190 35
1797397195 37
1797397200 37
1797397205 35
1797397210 35
1797397215 35
1797397220 68
1797397225 68
1797397230 68
1797397235 68
1797397240 68
1797397245 68
1797397250 66
1797397255 66
1797397260 66
1797397265 66
1797397270 66
```
</details>

---

