---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-11-30 11:51:34 EST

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
| CPU Cores (start) | 27 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 27-47 cores)</summary>

```
1796057243 27
1796057248 27
1796057253 27
1796057258 27
1796057263 27
1796057268 27
1796057273 27
1796057278 27
1796057283 27
1796057288 27
1796057293 27
1796057298 27
1796057303 47
1796057308 47
1796057313 47
1796057318 47
1796057323 47
1796057328 47
1796057333 47
1796057338 47
```
</details>

---

