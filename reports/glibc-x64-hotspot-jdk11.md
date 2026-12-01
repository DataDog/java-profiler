---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-01 13:26:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 8 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 55-66 cores)</summary>

```
1796149324 55
1796149329 55
1796149334 55
1796149339 55
1796149344 55
1796149349 55
1796149354 55
1796149359 55
1796149364 55
1796149369 55
1796149374 55
1796149379 55
1796149384 55
1796149389 57
1796149394 57
1796149399 57
1796149404 57
1796149409 57
1796149414 57
1796149419 57
```
</details>

---

