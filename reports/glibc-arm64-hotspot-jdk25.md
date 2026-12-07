---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 11:25:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796660487 59
1796660492 59
1796660497 59
1796660502 59
1796660507 59
1796660512 59
1796660517 59
1796660522 59
1796660527 59
1796660532 59
1796660537 59
1796660542 64
1796660547 64
1796660552 64
1796660557 64
1796660562 64
1796660567 64
1796660572 64
1796660577 64
1796660582 64
```
</details>

---

