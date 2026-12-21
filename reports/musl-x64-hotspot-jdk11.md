---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 11:48:49 EST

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
| CPU Cores (start) | 29 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 8 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 29-48 cores)</summary>

```
1797871335 29
1797871340 29
1797871345 29
1797871350 29
1797871355 29
1797871360 29
1797871365 29
1797871370 29
1797871375 29
1797871380 29
1797871385 29
1797871390 29
1797871396 29
1797871401 29
1797871406 29
1797871411 29
1797871416 48
1797871421 48
1797871426 48
1797871431 48
```
</details>

---

