---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:52:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796856418 64
1796856423 64
1796856428 64
1796856433 64
1796856438 64
1796856443 64
1796856448 64
1796856453 64
1796856458 64
1796856463 64
1796856468 64
1796856473 64
1796856478 64
1796856483 64
1796856488 64
1796856493 64
1796856498 64
1796856503 64
1796856508 64
1796856513 64
```
</details>

---

