---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 14:21:03 EST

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
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1796843822 64
1796843827 64
1796843832 64
1796843837 64
1796843842 64
1796843847 64
1796843852 64
1796843857 64
1796843862 64
1796843867 64
1796843872 64
1796843877 64
1796843882 64
1796843887 64
1796843892 64
1796843897 64
1796843902 64
1796843908 64
1796843913 64
1796843918 64
```
</details>

---

