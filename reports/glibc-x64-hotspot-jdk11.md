---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 05:57:43 EST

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
| CPU Cores (start) | 22 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 145 |
| Sample Rate | 2.42/sec |
| Health Score | 151% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 22-50 cores)</summary>

```
1796986412 22
1796986417 22
1796986422 22
1796986427 22
1796986432 22
1796986437 50
1796986442 50
1796986447 26
1796986452 26
1796986457 26
1796986462 26
1796986467 26
1796986472 26
1796986477 26
1796986482 26
1796986487 26
1796986492 26
1796986497 26
1796986502 26
1796986507 26
```
</details>

---

