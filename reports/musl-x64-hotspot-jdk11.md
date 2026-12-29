---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-29 05:53:00 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 42-53 cores)</summary>

```
1798541283 42
1798541288 42
1798541293 42
1798541298 52
1798541303 52
1798541308 52
1798541313 52
1798541318 50
1798541323 50
1798541328 50
1798541333 50
1798541338 50
1798541343 50
1798541348 50
1798541353 50
1798541358 50
1798541363 50
1798541368 50
1798541373 46
1798541378 46
```
</details>

---

