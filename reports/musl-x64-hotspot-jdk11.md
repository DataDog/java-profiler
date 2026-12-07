---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 15:03:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 8 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 78-80 cores)</summary>

```
1796673541 78
1796673546 78
1796673551 78
1796673556 78
1796673561 78
1796673566 78
1796673571 78
1796673576 80
1796673581 80
1796673587 80
1796673592 80
1796673597 80
1796673602 80
1796673607 80
1796673612 80
1796673617 80
1796673622 80
1796673627 80
1796673632 80
1796673637 80
```
</details>

---

