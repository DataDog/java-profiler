---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 12:13:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 54-58 cores)</summary>

```
1796663225 54
1796663230 54
1796663235 54
1796663240 54
1796663245 54
1796663250 54
1796663255 54
1796663260 54
1796663265 57
1796663270 57
1796663275 57
1796663280 57
1796663285 57
1796663290 57
1796663295 57
1796663300 57
1796663305 58
1796663310 58
1796663315 58
1796663320 58
```
</details>

---

