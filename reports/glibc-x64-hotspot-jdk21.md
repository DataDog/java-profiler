---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-31 05:53:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 41-77 cores)</summary>

```
1798714150 41
1798714155 41
1798714160 41
1798714165 41
1798714170 41
1798714175 41
1798714180 41
1798714185 41
1798714190 41
1798714195 41
1798714200 41
1798714205 41
1798714210 50
1798714215 50
1798714220 50
1798714225 50
1798714230 50
1798714235 50
1798714240 59
1798714245 59
```
</details>

---

