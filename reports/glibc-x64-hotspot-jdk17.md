---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-02 00:03:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 40-55 cores)</summary>

```
1796187553 55
1796187558 55
1796187563 55
1796187568 55
1796187573 40
1796187578 40
1796187583 40
1796187588 40
1796187593 40
1796187598 40
1796187603 40
1796187608 40
1796187613 43
1796187618 43
1796187623 43
1796187628 43
1796187633 43
1796187638 43
1796187643 41
1796187648 41
```
</details>

---

