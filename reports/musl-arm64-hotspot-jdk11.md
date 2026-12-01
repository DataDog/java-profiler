---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-01 13:26:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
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
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 13 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796149319 64
1796149324 64
1796149329 64
1796149334 64
1796149339 64
1796149344 64
1796149349 59
1796149354 59
1796149359 59
1796149364 59
1796149369 59
1796149374 59
1796149379 59
1796149384 59
1796149389 59
1796149394 59
1796149399 59
1796149404 59
1796149409 59
1796149414 59
```
</details>

---

