---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 12:36:51 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796837532 30
1796837537 30
1796837542 30
1796837547 30
1796837552 30
1796837557 30
1796837562 30
1796837567 30
1796837572 30
1796837577 30
1796837582 30
1796837587 30
1796837592 30
1796837597 30
1796837602 30
1796837607 30
1796837612 30
1796837617 30
1796837622 30
1796837627 30
```
</details>

---

