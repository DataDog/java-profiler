---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 11:16:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797955917 64
1797955922 64
1797955927 64
1797955932 64
1797955937 64
1797955942 64
1797955947 64
1797955952 64
1797955957 64
1797955962 64
1797955967 64
1797955972 64
1797955977 64
1797955982 64
1797955987 64
1797955992 64
1797955997 64
1797956002 64
1797956007 64
1797956012 64
```
</details>

---

