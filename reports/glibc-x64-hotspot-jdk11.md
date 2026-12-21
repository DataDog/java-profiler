---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-20 20:34:27 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 40-58 cores)</summary>

```
1797816562 40
1797816567 40
1797816572 49
1797816577 49
1797816582 49
1797816587 49
1797816592 49
1797816597 49
1797816602 49
1797816607 49
1797816612 49
1797816617 49
1797816622 49
1797816627 49
1797816632 49
1797816637 49
1797816642 49
1797816647 49
1797816652 49
1797816657 49
```
</details>

---

