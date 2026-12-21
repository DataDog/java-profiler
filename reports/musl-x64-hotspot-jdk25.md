---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 07:22:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 91 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 67 |
| Sample Rate | 1.12/sec |
| Health Score | 70% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 91-96 cores)</summary>

```
1797855411 91
1797855416 91
1797855421 91
1797855426 91
1797855431 91
1797855436 91
1797855441 91
1797855446 91
1797855451 91
1797855456 91
1797855461 91
1797855466 91
1797855471 91
1797855476 91
1797855481 91
1797855486 91
1797855491 96
1797855496 96
1797855501 96
1797855506 96
```
</details>

---

