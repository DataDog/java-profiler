---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 07:17:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 88 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1502 |
| Sample Rate | 25.03/sec |
| Health Score | 1564% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1621 |
| Sample Rate | 27.02/sec |
| Health Score | 1689% |
| Threads | 19 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 86-88 cores)</summary>

```
1796818368 88
1796818373 86
1796818378 86
1796818383 86
1796818388 86
1796818393 86
1796818398 86
1796818403 86
1796818408 86
1796818413 86
1796818418 86
1796818423 86
1796818428 86
1796818433 86
1796818438 86
1796818443 86
1796818448 86
1796818453 86
1796818458 86
1796818463 86
```
</details>

---

