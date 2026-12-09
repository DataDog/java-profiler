---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1263 |
| Sample Rate | 21.05/sec |
| Health Score | 1316% |
| Threads | 15 |
| Allocations | 856 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1518 |
| Sample Rate | 25.30/sec |
| Health Score | 1581% |
| Threads | 18 |
| Allocations | 941 |

<details>
<summary>CPU Timeline (2 unique values: 35-47 cores)</summary>

```
1796825406 47
1796825411 47
1796825416 47
1796825421 47
1796825426 47
1796825431 47
1796825436 47
1796825441 47
1796825446 47
1796825451 47
1796825456 35
1796825461 35
1796825466 35
1796825471 35
1796825476 35
1796825481 35
1796825486 35
1796825491 35
1796825496 35
1796825501 35
```
</details>

---

