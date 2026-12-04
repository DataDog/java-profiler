---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-04 05:47:56 EST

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
| CPU Cores (start) | 16 |
| CPU Cores (end) | 16 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 11-16 cores)</summary>

```
1796380955 16
1796380960 16
1796380965 16
1796380970 16
1796380975 16
1796380980 16
1796380985 16
1796380990 16
1796380995 16
1796381000 16
1796381005 16
1796381010 16
1796381015 16
1796381020 16
1796381025 11
1796381030 11
1796381035 11
1796381040 11
1796381045 11
1796381050 11
```
</details>

---

