---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 10:30:06 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1210 |
| Sample Rate | 20.17/sec |
| Health Score | 1261% |
| Threads | 15 |
| Allocations | 871 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1481 |
| Sample Rate | 24.68/sec |
| Health Score | 1542% |
| Threads | 18 |
| Allocations | 976 |

<details>
<summary>CPU Timeline (2 unique values: 52-64 cores)</summary>

```
1796743597 64
1796743602 64
1796743607 64
1796743612 64
1796743617 64
1796743622 64
1796743627 64
1796743632 64
1796743637 64
1796743642 64
1796743647 64
1796743652 52
1796743657 52
1796743662 52
1796743667 52
1796743672 52
1796743677 52
1796743682 52
1796743687 52
1796743692 52
```
</details>

---

