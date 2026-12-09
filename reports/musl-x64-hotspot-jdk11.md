---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:52:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 130 |
| Sample Rate | 2.17/sec |
| Health Score | 136% |
| Threads | 12 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 55-96 cores)</summary>

```
1796856379 55
1796856384 55
1796856389 55
1796856394 55
1796856399 55
1796856404 55
1796856409 76
1796856414 76
1796856419 76
1796856424 76
1796856429 76
1796856434 76
1796856439 76
1796856444 96
1796856449 96
1796856454 96
1796856459 96
1796856464 96
1796856469 96
1796856474 96
```
</details>

---

