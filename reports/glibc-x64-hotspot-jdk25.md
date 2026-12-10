---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 11:08:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 71-82 cores)</summary>

```
1796918592 73
1796918597 73
1796918602 73
1796918607 73
1796918612 73
1796918617 73
1796918622 73
1796918627 73
1796918632 73
1796918637 73
1796918642 73
1796918647 73
1796918652 73
1796918657 71
1796918662 71
1796918667 71
1796918672 71
1796918677 71
1796918682 71
1796918687 71
```
</details>

---

