---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 93 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1536 |
| Sample Rate | 25.60/sec |
| Health Score | 1600% |
| Threads | 14 |
| Allocations | 703 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1593 |
| Sample Rate | 26.55/sec |
| Health Score | 1659% |
| Threads | 18 |
| Allocations | 738 |

<details>
<summary>CPU Timeline (3 unique values: 63-93 cores)</summary>

```
1796825424 63
1796825429 63
1796825434 63
1796825439 63
1796825444 63
1796825449 63
1796825455 63
1796825460 63
1796825465 63
1796825470 63
1796825475 63
1796825480 65
1796825485 65
1796825490 65
1796825495 65
1796825500 65
1796825505 65
1796825510 65
1796825515 65
1796825520 65
```
</details>

---

