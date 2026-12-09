---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 24 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1111 |
| Sample Rate | 18.52/sec |
| Health Score | 1158% |
| Threads | 15 |
| Allocations | 807 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1368 |
| Sample Rate | 22.80/sec |
| Health Score | 1425% |
| Threads | 17 |
| Allocations | 724 |

<details>
<summary>CPU Timeline (4 unique values: 24-59 cores)</summary>

```
1796825446 24
1796825451 24
1796825456 24
1796825461 24
1796825466 24
1796825471 24
1796825476 24
1796825481 24
1796825486 24
1796825491 24
1796825496 24
1796825501 29
1796825506 29
1796825511 24
1796825516 24
1796825521 24
1796825526 24
1796825531 24
1796825536 24
1796825541 24
```
</details>

---

