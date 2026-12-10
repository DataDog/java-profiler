---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:31:01 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 12 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 80-85 cores)</summary>

```
1796916378 83
1796916383 83
1796916388 83
1796916393 83
1796916398 83
1796916403 83
1796916408 85
1796916413 85
1796916418 85
1796916423 82
1796916428 82
1796916433 80
1796916438 80
1796916443 80
1796916448 80
1796916453 80
1796916458 80
1796916463 80
1796916468 80
1796916473 80
```
</details>

---

