---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 08:57:30 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 17 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 58 |
| Sample Rate | 0.97/sec |
| Health Score | 61% |
| Threads | 7 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 17-24 cores)</summary>

```
1796997222 23
1796997227 23
1796997232 23
1796997237 23
1796997242 23
1796997247 23
1796997252 24
1796997257 24
1796997262 24
1796997267 24
1796997272 23
1796997277 23
1796997282 23
1796997287 23
1796997292 18
1796997297 18
1796997302 18
1796997307 18
1796997312 20
1796997317 20
```
</details>

---

