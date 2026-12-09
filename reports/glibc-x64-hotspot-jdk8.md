---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 11:45:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 153 |
| Sample Rate | 2.55/sec |
| Health Score | 159% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 15 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 68-80 cores)</summary>

```
1796834472 70
1796834477 70
1796834482 70
1796834487 68
1796834492 68
1796834497 74
1796834502 74
1796834507 72
1796834512 72
1796834517 72
1796834522 72
1796834527 72
1796834532 69
1796834537 69
1796834542 69
1796834547 69
1796834552 69
1796834557 78
1796834562 78
1796834567 78
```
</details>

---

