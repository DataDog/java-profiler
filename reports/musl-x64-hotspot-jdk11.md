---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 00:02:45 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 19-66 cores)</summary>

```
1797224284 66
1797224289 66
1797224294 66
1797224299 66
1797224304 66
1797224309 66
1797224314 66
1797224319 37
1797224324 37
1797224329 37
1797224334 37
1797224339 37
1797224344 37
1797224349 37
1797224354 37
1797224359 39
1797224364 39
1797224369 39
1797224374 39
1797224379 39
```
</details>

---

