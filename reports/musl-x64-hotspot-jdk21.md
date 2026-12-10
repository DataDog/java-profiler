---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 06:52:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 54-74 cores)</summary>

```
1796903324 54
1796903329 54
1796903334 54
1796903339 54
1796903344 54
1796903349 54
1796903354 54
1796903359 54
1796903364 54
1796903369 74
1796903374 74
1796903379 55
1796903384 55
1796903389 55
1796903394 55
1796903399 55
1796903404 55
1796903409 55
1796903414 55
1796903419 55
```
</details>

---

