---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-24 00:04:50 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 88 |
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
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (6 unique values: 33-88 cores)</summary>

```
1798088421 41
1798088426 41
1798088431 41
1798088436 41
1798088441 41
1798088446 41
1798088451 33
1798088456 33
1798088461 33
1798088466 33
1798088471 33
1798088476 33
1798088481 33
1798088486 42
1798088491 42
1798088496 42
1798088501 42
1798088506 42
1798088511 42
1798088516 70
```
</details>

---

