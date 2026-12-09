---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 07:17:42 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1203 |
| Sample Rate | 20.05/sec |
| Health Score | 1253% |
| Threads | 14 |
| Allocations | 735 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1542 |
| Sample Rate | 25.70/sec |
| Health Score | 1606% |
| Threads | 19 |
| Allocations | 884 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796818354 30
1796818359 30
1796818364 30
1796818369 30
1796818374 30
1796818379 30
1796818384 30
1796818389 25
1796818394 25
1796818399 25
1796818404 25
1796818409 25
1796818414 25
1796818419 25
1796818424 25
1796818429 25
1796818434 25
1796818439 25
1796818444 25
1796818449 25
```
</details>

---

