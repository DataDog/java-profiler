---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 1378 |
| Sample Rate | 22.97/sec |
| Health Score | 1436% |
| Threads | 15 |
| Allocations | 825 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1735 |
| Sample Rate | 28.92/sec |
| Health Score | 1808% |
| Threads | 19 |
| Allocations | 996 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796755922 64
1796755927 64
1796755932 64
1796755937 64
1796755942 64
1796755947 64
1796755952 64
1796755957 64
1796755962 64
1796755967 64
1796755972 64
1796755977 64
1796755982 64
1796755987 64
1796755992 64
1796755997 64
1796756002 64
1796756007 64
1796756012 64
1796756017 64
```
</details>

---

