---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 10:23:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 66-73 cores)</summary>

```
1796829486 69
1796829491 69
1796829496 69
1796829501 69
1796829506 69
1796829511 69
1796829516 70
1796829521 70
1796829526 70
1796829531 70
1796829536 70
1796829541 70
1796829546 73
1796829551 73
1796829556 73
1796829561 73
1796829566 73
1796829571 73
1796829576 73
1796829581 66
```
</details>

---

