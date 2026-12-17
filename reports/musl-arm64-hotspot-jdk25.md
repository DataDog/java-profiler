---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:02:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797479869 32
1797479874 32
1797479879 32
1797479884 32
1797479889 32
1797479894 32
1797479899 32
1797479904 32
1797479910 32
1797479915 32
1797479920 32
1797479925 32
1797479930 32
1797479935 32
1797479940 32
1797479945 32
1797479950 32
1797479955 32
1797479960 32
1797479965 32
```
</details>

---

