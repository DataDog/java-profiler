---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 09:32:09 EST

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
| CPU Cores (start) | 26 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (6 unique values: 22-27 cores)</summary>

```
1797604076 26
1797604081 26
1797604086 26
1797604091 26
1797604096 26
1797604101 26
1797604106 22
1797604111 22
1797604116 23
1797604121 23
1797604126 23
1797604131 23
1797604136 23
1797604141 23
1797604146 25
1797604151 25
1797604156 25
1797604161 25
1797604166 25
1797604171 27
```
</details>

---

