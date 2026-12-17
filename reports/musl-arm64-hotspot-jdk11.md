---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:27:54 EST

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
| CPU Cores (start) | 26 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 12 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 12 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 19-26 cores)</summary>

```
1797510284 26
1797510289 26
1797510294 26
1797510299 21
1797510304 21
1797510309 21
1797510314 21
1797510319 21
1797510324 21
1797510329 21
1797510334 21
1797510339 21
1797510344 21
1797510349 21
1797510354 21
1797510359 21
1797510364 21
1797510369 21
1797510374 21
1797510379 21
```
</details>

---

