---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 16:12:14 EST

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
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 11 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796936848 64
1796936853 64
1796936858 64
1796936863 64
1796936868 64
1796936873 64
1796936878 64
1796936883 64
1796936888 64
1796936893 64
1796936898 64
1796936903 64
1796936908 64
1796936913 64
1796936918 64
1796936923 64
1796936928 64
1796936933 64
1796936938 64
1796936943 59
```
</details>

---

